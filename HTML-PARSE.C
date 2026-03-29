/* HTML parser for Wget.
   Copyright (C) Free Software Foundation, Inc.

This file is part of GNU Wget.

GNU Wget is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3 of the License, or
(at your option) any later version.

GNU Wget is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Wget.  If not, see <http://www.gnu.org/licenses/>.  */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "wget.h"
#include "html-parse.h"
#include "hash.h"

struct pool {
  char *contents;
  int size;
  int tail;
  bool resized;

  char *orig_contents;
  int orig_size;
};

#define POOL_INIT(p, initial_storage, initial_size) do {        \
  struct pool *P = (p);                                         \
  P->contents = (initial_storage);                              \
  P->size = (initial_size);                                     \
  P->tail = 0;                                                  \
  P->resized = false;                                           \
  P->orig_contents = P->contents;                               \
  P->orig_size = P->size;                                       \
} while (0)

#define POOL_GROW(p, increase)                                  \
  GROW_ARRAY ((p)->contents, (p)->size, (p)->tail + (increase), \
              (p)->resized, char)

#define POOL_APPEND(p, beg, end) do {                   \
  const char *PA_beg = (beg);                           \
  int PA_size = (end) - PA_beg;                         \
  POOL_GROW (p, PA_size);                               \
  memcpy ((p)->contents + (p)->tail, PA_beg, PA_size);  \
  (p)->tail += PA_size;                                 \
} while (0)

#define POOL_APPEND_CHR(p, ch) do {       \
  char PAC_char = (ch);                   \
  POOL_GROW (p, 1);                       \
  (p)->contents[(p)->tail++] = PAC_char;  \
} while (0)

#define POOL_REWIND(p) (p)->tail = 0

#define POOL_FREE(p) do {                 \
  struct pool *P = p;                     \
  if (P->resized)                         \
    xfree (P->contents);                  \
  P->contents = P->orig_contents;         \
  P->size = P->orig_size;                 \
  P->tail = 0;                            \
  P->resized = false;                     \
} while (0)

#define GROW_ARRAY(basevar, sizevar, needed_size, resized, type) do {  \
  long ga_needed_size = (needed_size);                                 \
  long ga_newsize = (sizevar);                                         \
  while (ga_newsize < ga_needed_size)                                  \
    ga_newsize <<= 1;                                                  \
  if (ga_newsize != (sizevar))                                         \
    {                                                                  \
      if (resized)                                                     \
        basevar = xrealloc (basevar, ga_newsize * sizeof (type));      \
      else                                                             \
        {                                                              \
          void *ga_new = xmalloc (ga_newsize * sizeof (type));         \
          memcpy (ga_new, basevar, (sizevar) * sizeof (type));         \
          (basevar) = ga_new;                                          \
          resized = true;                                              \
        }                                                              \
      (sizevar) = ga_newsize;                                          \
    }                                                                  \
} while (0)

#define FITS(p, n) (p + n == end || (p + n < end && !ISALNUM (p[n])))

#define ENT1(p, c0) (FITS (p, 1) && p[0] == c0)
#define ENT2(p, c0, c1) (FITS (p, 2) && p[0] == c0 && p[1] == c1)
#define ENT3(p, c0, c1, c2) (FITS (p, 3) && p[0]==c0 && p[1]==c1 && p[2]==c2)

#define SKIP_SEMI(p, inc) (p += inc, p < end && *p == ';' ? ++p : p)

static int
decode_entity (const char **ptr, const char *end)
{
  const char *p = *ptr;
  int value = -1;

  if (++p == end)
    return -1;

  switch (*p++)
    {
    case '#':
      {
        int digits = 0;
        value = 0;
        if (*p == 'x')
          for (++p; value < 256 && p < end && ISXDIGIT (*p); p++, digits++)
            value = (value << 4) + XDIGIT_TO_NUM (*p);
        else
          for (; value < 256 && p < end && ISDIGIT (*p); p++, digits++)
            value = (value * 10) + (*p - '0');
        if (!digits)
          return -1;
        if (!value || (value & ~0x7f))
          return -1;
        *ptr = SKIP_SEMI (p, 0);
        return value;
      }
    case 'g':
      if (ENT1 (p, 't'))
        value = '>', *ptr = SKIP_SEMI (p, 1);
      break;
    case 'l':
      if (ENT1 (p, 't'))
        value = '<', *ptr = SKIP_SEMI (p, 1);
      break;
    case 'a':
      if (ENT2 (p, 'm', 'p'))
        value = '&', *ptr = SKIP_SEMI (p, 2);
      else if (ENT3 (p, 'p', 'o', 's'))
        value = '\'', *ptr = SKIP_SEMI (p, 3);
      break;
    case 'q':
      if (ENT3 (p, 'u', 'o', 't'))
        value = '\"', *ptr = SKIP_SEMI (p, 3);
      break;
    }
  return value;
}
#undef ENT1
#undef ENT2
#undef ENT3
#undef FITS
#undef SKIP_SEMI

enum {
  AP_DOWNCASE         = 1,
  AP_DECODE_ENTITIES  = 2,
  AP_TRIM_BLANKS      = 4
};

static void
convert_and_copy (struct pool *pool, const char *beg, const char *end, int flags)
{
  int old_tail = pool->tail;
  if (flags & AP_TRIM_BLANKS)
    {
      while (beg < end && ISSPACE (*beg))
        ++beg;
      while (end > beg && ISSPACE (end[-1]))
        --end;
    }

  if (flags & AP_DECODE_ENTITIES)
    {
      const char *from = beg;
      char *to;
      bool squash_newlines = !!(flags & AP_TRIM_BLANKS);

      POOL_GROW (pool, end - beg);
      to = pool->contents + pool->tail;

      while (from < end)
        {
          if (*from == '&')
            {
              int entity = decode_entity (&from, end);
              if (entity != -1)
                *to++ = (char)entity;
              else
                *to++ = *from++;
            }
          else if ((*from == '\n' || *from == '\r') && squash_newlines)
            ++from;
          else
            *to++ = *from++;
        }
      assert (to - (pool->contents + pool->tail) <= end - beg);

      pool->tail = to - pool->contents;
      POOL_APPEND_CHR (pool, '\0');
    }
  else
    {
      POOL_APPEND (pool, beg, end);
      POOL_APPEND_CHR (pool, '\0');
    }

  if (flags & AP_DOWNCASE)
    {
      char *p = pool->contents + old_tail;
      for (; *p; p++)
        *p = TOLOWER (*p);
    }
}

#define NAME_CHAR_P(x) ((x) > 32 && (x) < 127                     \
                        && (x) != '=' && (x) != '<' && (x) != '>' \
                        && (x) != '/')

static const char *
advance_declaration (const char *beg, const char *end)
{
  const char *p = beg;
  char quote_char = '\0';
  char ch;

  enum {
    AC_S_DONE,
    AC_S_BACKOUT,
    AC_S_BANG,
    AC_S_DEFAULT,
    AC_S_DCLNAME,
    AC_S_DASH1,
    AC_S_DASH2,
    AC_S_COMMENT,
    AC_S_DASH3,
    AC_S_DASH4,
    AC_S_QUOTE1,
    AC_S_IN_QUOTE,
    AC_S_QUOTE2
  } state = AC_S_BANG;

  if (beg == end)
    return beg;
  ch = *p++;

  while (state != AC_S_DONE && state != AC_S_BACKOUT)
    {
      if (p == end)
        state = AC_S_BACKOUT;
      switch (state)
        {
        case AC_S_DONE:
        case AC_S_BACKOUT:
          break;
        case AC_S_BANG:
          if (ch == '!')
            {
              ch = *p++;
              state = AC_S_DEFAULT;
            }
          else
            state = AC_S_BACKOUT;
          break;
        case AC_S_DEFAULT:
          switch (ch)
            {
            case '-':
              state = AC_S_DASH1;
              break;
            case ' ':
            case '\t':
            case '\r':
            case '\n':
              ch = *p++;
              break;
            case '<':
            case '>':
              state = AC_S_DONE;
              break;
            case '\'':
            case '\"':
              state = AC_S_QUOTE1;
              break;
            default:
              if (NAME_CHAR_P (ch))
                state = AC_S_DCLNAME;
              else
                state = AC_S_BACKOUT;
              break;
            }
          break;
        case AC_S_DCLNAME:
          if (ch == '-')
            state = AC_S_DASH1;
          else if (NAME_CHAR_P (ch))
            ch = *p++;
          else
            state = AC_S_DEFAULT;
          break;
        case AC_S_QUOTE1:
          assert (ch == '\'' || ch == 0x22);
          quote_char = ch;
          ch = *p++;
          state = AC_S_IN_QUOTE;
          break;
        case AC_S_IN_QUOTE:
          if (ch == quote_char)
            state = AC_S_QUOTE2;
          else
            ch = *p++;
          break;
        case AC_S_QUOTE2:
          assert (ch == quote_char);
          ch = *p++;
          state = AC_S_DEFAULT;
          break;
        case AC_S_DASH1:
          assert (ch == '-');
          ch = *p++;
          state = AC_S_DASH2;
          break;
        case AC_S_DASH2:
          switch (ch)
            {
            case '-':
              ch = *p++;
              state = AC_S_COMMENT;
              break;
            default:
              state = AC_S_BACKOUT;
            }
          break;
        case AC_S_COMMENT:
          switch (ch)
            {
            case '-':
              state = AC_S_DASH3;
              break;
            default:
              ch = *p++;
              break;
            }
          break;
        case AC_S_DASH3:
          assert (ch == '-');
          ch = *p++;
          state = AC_S_DASH4;
          break;
        case AC_S_DASH4:
          switch (ch)
            {
            case '-':
              ch = *p++;
              state = AC_S_DEFAULT;
              break;
            default:
              state = AC_S_COMMENT;
              break;
            }
          break;
        }
    }

  if (state == AC_S_BACKOUT)
    {
      return beg + 1;
    }
  return p;
}

static const char *
find_comment_end (const char *beg, const char *end)
{
  const char *p = beg - 1;

  while ((p += 3) < end)
    switch (p[0])
      {
      case '>':
        if (p[-1] == '-' && p[-2] == '-')
          return p + 1;
        break;
      case '-':
      at_dash:
        if (p[-1] == '-')
          {
          at_dash_dash:
            if (++p == end) return NULL;
            switch (p[0])
              {
              case '>': return p + 1;
              case '-': goto at_dash_dash;
              }
          }
        else
          {
            if ((p += 2) >= end) return NULL;
            switch (p[0])
              {
              case '>':
                if (p[-1] == '-')
                  return p + 1;
                break;
              case '-':
                goto at_dash;
              }
          }
      }
  return NULL;
}

static bool
name_allowed (const struct hash_table *ht, const char *b, const char *e)
{
  char *copy;
  if (!ht)
    return true;
  BOUNDED_TO_ALLOCA (b, e, copy);
  return hash_table_get (ht, copy) != NULL;
}

#define ADVANCE(p) do {        \
  ++p;                         \
  if (p >= end)                \
    goto finish;               \
} while (0)

#define SKIP_WS(p) do {        \
  while (ISSPACE (*p)) {       \
    ADVANCE (p);               \
  }                            \
} while (0)

#define SKIP_NON_WS(p) do {    \
  while (!ISSPACE (*p)) {      \
    ADVANCE (p);               \
  }                            \
} while (0)

void
map_html_tags (const char *text, int size,
               void (*mapfun) (struct taginfo *, void *), void *maparg,
               int flags,
               const struct hash_table *allowed_tags,
               const struct hash_table *allowed_attributes)
{
  char pool_initial_storage[256];
  struct pool pool;

  const char *p = text;
  const char *end = text + size;

  struct attr_pair attr_pair_initial_storage[8];
  int attr_pair_size = countof (attr_pair_initial_storage);
  bool attr_pair_resized = false;
  struct attr_pair *pairs = attr_pair_initial_storage;

  if (!size)
    return;

  POOL_INIT (&pool, pool_initial_storage, countof (pool_initial_storage));

  {
    int nattrs, end_tag;
    const char *tag_name_begin, *tag_name_end;
    const char *tag_start_position;
    bool uninteresting_tag;

  look_for_tag:
    POOL_REWIND (&pool);

    nattrs = 0;
    end_tag = 0;

    p = memchr (p, '<', end - p);
    if (!p)
      goto finish;

    tag_start_position = p;
    ADVANCE (p);

    if (*p == '!')
      {
        if (!(flags & MHT_STRICT_COMMENTS)
            && p + 3 < end && p[1] == '-' && p[2] == '-')
          {
            const char *comment_end = find_comment_end (p + 3, end);
            if (comment_end)
              p = comment_end;
          }
        else
          {
            p = advance_declaration (p, end);
          }
        if (p == end)
          goto finish;
        goto look_for_tag;
      }
    else if (*p == '/')
      {
        end_tag = 1;
        ADVANCE (p);
      }
    tag_name_begin = p;
    while (NAME_CHAR_P (*p))
      ADVANCE (p);
    if (p == tag_name_begin)
      goto look_for_tag;
    tag_name_end = p;
    SKIP_WS (p);
    if (end_tag && *p != '>' && *p != '<')
      goto backout_tag;

    if (!name_allowed (allowed_tags, tag_name_begin, tag_name_end))
      uninteresting_tag = true;
    else
      {
        uninteresting_tag = false;
        convert_and_copy (&pool, tag_name_begin, tag_name_end, AP_DOWNCASE);
      }

    while (1)
      {
        const char *attr_name_begin, *attr_name_end;
        const char *attr_value_begin, *attr_value_end;
        const char *attr_raw_value_begin, *attr_raw_value_end;
        int operation = AP_DOWNCASE;

        SKIP_WS (p);

        if (*p == '/')
          {
            ADVANCE (p);
            SKIP_WS (p);
            if (*p != '<' && *p != '>')
              goto backout_tag;
          }

        if (*p == '<' || *p == '>')
          break;

        attr_name_begin = p;
        while (NAME_CHAR_P (*p))
          ADVANCE (p);
        attr_name_end = p;
        if (attr_name_begin == attr_name_end)
          goto backout_tag;

        SKIP_WS (p);
        if (NAME_CHAR_P (*p) || *p == '/' || *p == '<' || *p == '>')
          {
            attr_raw_value_begin = attr_value_begin = attr_name_begin;
            attr_raw_value_end = attr_value_end = attr_name_end;
          }
        else if (*p == '=')
          {
            ADVANCE (p);
            SKIP_WS (p);
            if (*p == '\"' || *p == '\'')
              {
                bool newline_seen = false;
                char quote_char = *p;
                attr_raw_value_begin = p;
                ADVANCE (p);
                attr_value_begin = p;
                while (*p != quote_char)
                  {
                    if (!newline_seen && *p == '\n')
                      {
                        p = attr_value_begin;
                        newline_seen = true;
                        continue;
                      }
                    else if (newline_seen && (*p == '<' || *p == '>'))
                      break;
                    ADVANCE (p);
                  }
                attr_value_end = p;
                if (*p == quote_char)
                  ADVANCE (p);
                else
                  goto look_for_tag;
                attr_raw_value_end = p;
                operation = AP_DECODE_ENTITIES;
                if (flags & MHT_TRIM_VALUES)
                  operation |= AP_TRIM_BLANKS;
              }
            else
              {
                attr_value_begin = p;
                while (!ISSPACE (*p) && *p != '<' && *p != '>')
                  ADVANCE (p);
                attr_value_end = p;
                if (attr_value_begin == attr_value_end)
                  goto backout_tag;
                attr_raw_value_begin = attr_value_begin;
                attr_raw_value_end = attr_value_end;
                operation = AP_DECODE_ENTITIES;
              }
          }
        else
          {
            goto backout_tag;
          }

        if (uninteresting_tag)
          continue;

        if (!name_allowed (allowed_attributes, attr_name_begin, attr_name_end))
          continue;

        GROW_ARRAY (pairs, attr_pair_size, nattrs + 1, attr_pair_resized,
                    struct attr_pair);

        pairs[nattrs].name_pool_index = pool.tail;
        convert_and_copy (&pool, attr_name_begin, attr_name_end, AP_DOWNCASE);

        pairs[nattrs].value_pool_index = pool.tail;
        convert_and_copy (&pool, attr_value_begin, attr_value_end, operation);
        pairs[nattrs].value_raw_beginning = attr_raw_value_begin;
        pairs[nattrs].value_raw_size = (attr_raw_value_end
                                        - attr_raw_value_begin);
        ++nattrs;
      }

    if (uninteresting_tag)
      {
        ADVANCE (p);
        goto look_for_tag;
      }

    {
      int i;
      struct taginfo taginfo;

      taginfo.name      = pool.contents;
      taginfo.end_tag_p = end_tag;
      taginfo.nattrs    = nattrs;
      for (i = 0; i < nattrs; i++)
        {
          pairs[i].name = pool.contents + pairs[i].name_pool_index;
          pairs[i].value = pool.contents + pairs[i].value_pool_index;
        }
      taginfo.attrs = pairs;
      taginfo.start_position = tag_start_position;
      taginfo.end_position   = p + 1;
      mapfun (&taginfo, maparg);
      if (*p != '<')
      ADVANCE (p);
    }
    goto look_for_tag;

  backout_tag:
    p = tag_start_position + 1;
    goto look_for_tag;
  }

 finish:
  POOL_FREE (&pool);
  if (attr_pair_resized)
    xfree (pairs);
}

#undef ADVANCE
#undef SKIP_WS
#undef SKIP_NON_WS
