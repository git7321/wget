/* Dirty system-dependent hacks.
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

#ifndef SYSDEP_H
#define SYSDEP_H

#include <sys/types.h>
#include <sys/stat.h>
#include <limits.h>
#include <malloc.h>
#include <time.h>
#include <stdbool.h>
#include "mswindows.h"

#ifndef alloca
# define alloca _alloca
#endif

/* Needed for compilation under OS/2 and MSDOS */
#if defined(__EMX__) || defined(MSDOS)
# ifndef S_ISLNK
#  define S_ISLNK(m) 0
# endif
# ifndef lstat
#  define lstat _stat
# endif
#endif /* __EMX__ || MSDOS */

#ifndef S_ISLNK
# define S_ISLNK(m) (((m) & (_S_IFMT)) == (_S_IFLNK)
#endif
#ifndef S_ISDIR
# define S_ISDIR(m) (((m) & (_S_IFMT)) == (_S_IFDIR))
#endif
#ifndef S_ISREG
# define S_ISREG(m) (((m) & (_S_IFMT)) == (_S_IFREG))
#endif

#ifndef struct_stat
# define struct_stat struct _stati64
#endif
#ifndef struct_fstat
# define struct_fstat struct _stati64
#endif

/* From gnulib, simplified to assume a signed type. */
#define TYPE_MAXIMUM(t) ((t) (~ (~ (t) 0 << (sizeof (t) * CHAR_BIT - 1))))

char *strptime ();
__time64_t timegm (struct tm *);
void *memrchr (const void *, int, size_t);

# undef FNM_PATHNAME
# undef FNM_NOESCAPE
# undef FNM_PERIOD
# undef FNM_NOMATCH

# define FNM_PATHNAME (1 << 0) /* No wildcard can ever match `/'.  */
# define FNM_NOESCAPE (1 << 1) /* Backslashes don't quote special chars.  */
# define FNM_PERIOD	  (1 << 2) /* Leading `.' is matched only explicitly.  */
# define FNM_NOMATCH  1

int fnmatch (const char *, const char *, int);

#endif /* SYSDEP_H */
