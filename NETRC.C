/* Read and parse the .netrc file to get hosts, accounts, and passwords.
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
#include <errno.h>

#include "wget.h"
#include "utils.h"
#include "netrc.h"
#include "init.h"

#define NETRC_FILE_NAME ".netrc"

acc_t *netrc_list;

static acc_t *parse_netrc (const char *);

void
search_netrc (const char *host, const char **acc, const char **passwd,
              int slack_default)
{
  acc_t *l;
  static int processed_netrc;

  if (!opt.netrc)
    return;
  if (!processed_netrc)
    {
      char *home = home_dir ();

      netrc_list = NULL;
      processed_netrc = 1;
      if (home)
        {
          int err;
          struct_stat buf;
          char *path = (char *)alloca (strlen (home) + 1
                                       + strlen (NETRC_FILE_NAME) + 1);
          sprintf (path, "%s/%s", home, NETRC_FILE_NAME);
          xfree (home);
          err = _stati64 (path, &buf);
          if (err == 0)
            netrc_list = parse_netrc (path);
        }
    }
  if (!netrc_list)
    return;
  if (*acc && *passwd)
    return;
  for (l = netrc_list; l; l = l->next)
    {
      if (!l->host)
        continue;
      else if (!strcasecmp (l->host, host))
        break;
    }
  if (l)
    {
      if (*acc)
        {
          if (!strcmp (l->acc, *acc))
            *passwd = l->passwd;
          else
            *passwd = NULL;
        }
      else
        {
          *acc = l->acc;
          if (l->passwd)
            *passwd = l->passwd;
        }
      return;
    }
  else
    {
      if (!slack_default)
        return;
      if (*acc)
        return;
      for (l = netrc_list; l; l = l->next)
        if (!l->host)
          break;
      if (!l)
        return;
      *acc = l->acc;
      if (!*passwd)
        *passwd = l->passwd;
      return;
    }
}

static void
maybe_add_to_list (acc_t **newentry, acc_t **list)
{
  acc_t *a, *l;
  a = *newentry;
  l = *list;

  if (a && ! a->acc)
    {
      xfree (a->host);
      xfree (a->acc);
      xfree (a->passwd);
    }
  else
    {
      if (a)
        {
          a->next = l;
          l = a;
        }

      a = xmalloc (sizeof (acc_t));
    }

  memset (a, 0, sizeof(*a));

  *newentry = a;
  *list = l;
  return;
}

static void
shift_left(char *string)
{
  char *p;
  
  for (p=string; *p; ++p)
    *p = *(p+1);
}

static acc_t *
parse_netrc (const char *path)
{
  FILE *fp;
  char *line, *p, *tok;
  const char *premature_token;
  acc_t *current, *retval;
  int ln, quote;

  enum
  {
    tok_nothing, tok_account, tok_login, tok_macdef, tok_machine, tok_password
  } last_token = tok_nothing;

  current = retval = NULL;

  fp = fopen (path, "r");
  if (!fp)
    {
      fprintf (stderr, _("%s: Cannot read %s (%s).\n"), exec_name,
               path, strerror (errno));
      return retval;
    }

  ln = 0;
  premature_token = NULL;

  while ((line = read_whole_line (fp)) != NULL)
    {
      ln ++;

      p = line;
      quote = 0;

      while (*p && ISSPACE (*p))
        p ++;

      if (last_token == tok_macdef && !*p)
        last_token = tok_nothing;

      while (*p && last_token != tok_macdef)
        {
          while (*p && ISSPACE (*p))
            p ++;

          if (*p == '#' || !*p)
            break;

          if (*p == '"'){
            quote = 1;
            shift_left (p);
          }

          tok = p;

          while (*p && (quote ? *p != '"' : !ISSPACE (*p))){
            if (*p == '\\')
              shift_left (p);
            p ++;
          }

          if (quote)
            {
              shift_left (p);
              quote = 0;
            }

          if (*p)
            *p ++ = '\0';

          switch (last_token)
            {
            case tok_login:
              if (current)
                current->acc = xstrdup (tok);
              else
                premature_token = "login";
              break;

            case tok_machine:
              maybe_add_to_list (&current, &retval);
              current->host = xstrdup (tok);
              break;

            case tok_password:
              if (current)
                current->passwd = xstrdup (tok);
              else
                premature_token = "password";
              break;

            case tok_macdef:
              if (!current)
                premature_token = "macdef";
              break;

            case tok_account:
              if (!current)
                premature_token = "account";
              break;

            case tok_nothing:
              break;
            }

          if (premature_token)
            {
              fprintf (stderr, _("\
%s: %s:%d: warning: \"%s\" token appears before any machine name\n"),
                       exec_name, path, ln, premature_token);
              premature_token = NULL;
            }

          if (last_token != tok_nothing)
            last_token = tok_nothing;
          else
            {
              if (!strcmp (tok, "account"))
                last_token = tok_account;
              else if (!strcmp (tok, "default"))
                {
                  maybe_add_to_list (&current, &retval);
                }
              else if (!strcmp (tok, "login"))
                last_token = tok_login;

              else if (!strcmp (tok, "macdef"))
                last_token = tok_macdef;

              else if (!strcmp (tok, "machine"))
                last_token = tok_machine;

              else if (!strcmp (tok, "password"))
                last_token = tok_password;

              else
                fprintf (stderr, _("%s: %s:%d: unknown token \"%s\"\n"),
                         exec_name, path, ln, tok);
            }
        }

      xfree (line);
    }

  fclose (fp);

  maybe_add_to_list (&current, &retval);
  xfree (current);

  current = retval;
  retval = NULL;
  while (current)
    {
      acc_t *saved_reference;

      saved_reference = current->next;
      current->next = retval;

      retval = current;
      current = saved_reference;
    }

  return retval;
}

void
free_netrc(acc_t *l)
{
  acc_t *t;

  while (l)
    {
      t = l->next;
      xfree (l->acc);
      xfree (l->passwd);
      xfree (l->host);
      xfree (l);
      l = t;
    }
}
