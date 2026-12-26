/*************************************************
*      Perl-Compatible Regular Expressions       *
*************************************************/

/* PCRE is a library of functions to support regular expressions whose syntax
and semantics are as close as possible to those of the Perl 5 language.

                       Written by Philip Hazel
     Original API code Copyright (c) 1997-2012 University of Cambridge
          New API code Copyright (c) 2018-2021 University of Cambridge

-----------------------------------------------------------------------------
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
      this list of conditions and the following disclaimer.

    * Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.

    * Neither the name of the University of Cambridge nor the names of its
      contributors may be used to endorse or promote products derived from
      this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
-----------------------------------------------------------------------------
*/


/* This module contains internal functions for comparing and finding the length
of strings. These are used instead of strcmp() etc because the standard
functions work only on 8-bit data. */


#include "pcre2_internal.h"

#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
typedef PCRE2_SPTR PCRE2_LOCAL_SPTR_VIEW __bidi_indexable;
typedef PCRE2_UCHAR *PCRE2_LOCAL_UCHAR_VIEW __bidi_indexable;
typedef const char *PCRE2_LOCAL_C8_VIEW __bidi_indexable;
typedef PCRE2_SPTR PCRE2_LOCAL_TERM_PTR __single __terminated_by(0);
typedef const char *PCRE2_LOCAL_C8_TERM_PTR __single __terminated_by(0);
#  define PCRE2_LOCAL_UNSAFE __unsafe
#else
typedef PCRE2_SPTR PCRE2_LOCAL_SPTR_VIEW;
typedef PCRE2_UCHAR *PCRE2_LOCAL_UCHAR_VIEW;
typedef const char *PCRE2_LOCAL_C8_VIEW;
typedef PCRE2_SPTR PCRE2_LOCAL_TERM_PTR;
typedef const char *PCRE2_LOCAL_C8_TERM_PTR;
#  define PCRE2_LOCAL_UNSAFE
#endif

/* The legacy string interfaces do not carry lengths.  Give their cursors a
 * bounded view at the point where the terminating zero is known. */
PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_SPTR_VIEW
string_view(PCRE2_SPTR str)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_null_terminated_to_indexable(
      __unsafe_forge_single(PCRE2_LOCAL_TERM_PTR, str));
#else
  return str;
#endif
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_C8_VIEW
c8_string_view(const char *str)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_null_terminated_to_indexable(
      __unsafe_forge_single(PCRE2_LOCAL_C8_TERM_PTR, str));
#else
  return str;
#endif
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_SPTR_VIEW
string_length_view(PCRE2_SPTR str, size_t length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_SPTR, str, length * sizeof(*str));
#else
  (void)length;
  return str;
#endif
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_C8_VIEW
c8_length_view(const char *str, size_t length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(const char *, str, length * sizeof(*str));
#else
  (void)length;
  return str;
#endif
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_UCHAR_VIEW
string_destination_view(PCRE2_UCHAR *str, PCRE2_SIZE length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_UCHAR *, str,
                                       (length + 1) * sizeof(*str));
#else
  (void)length;
  return str;
#endif
}



/*************************************************
*    Compare two zero-terminated PCRE2 strings   *
*************************************************/

/*
Arguments:
  str1        first string
  str2        second string

Returns:      0, 1, or -1
*/

int
PRIV(strcmp)(PCRE2_SPTR str1, PCRE2_SPTR str2)
{
  PCRE2_LOCAL_SPTR_VIEW p1 = string_view(str1);
  PCRE2_LOCAL_SPTR_VIEW p2 = string_view(str2);
  PCRE2_UCHAR c1, c2;
  while (*p1 != '\0' || *p2 != '\0')
  {
    c1 = *p1++;
    c2 = *p2++;
    if (c1 != c2)
      return ((c1 > c2) << 1) - 1;
  }

  return 0;
}


/*************************************************
*  Compare zero-terminated PCRE2 & 8-bit strings *
*************************************************/

/* As the 8-bit string is almost always a literal, its type is specified as
const char *.

Arguments:
  str1        first string
  str2        second string

Returns:      0, 1, or -1
*/

int
PRIV(strcmp_c8)(PCRE2_SPTR str1, const char *str2)
{
  PCRE2_LOCAL_SPTR_VIEW p1 = string_view(str1);
  PCRE2_LOCAL_C8_VIEW p2 = c8_string_view(str2);
  PCRE2_UCHAR c1, c2;
  while (*p1 != '\0' || *p2 != '\0')
  {
    c1 = *p1++;
    c2 = *p2++;
    if (c1 != c2)
      return ((c1 > c2) << 1) - 1;
  }

  return 0;
}


/*************************************************
*    Compare two PCRE2 strings, given a length   *
*************************************************/

/*
Arguments:
  str1        first string
  str2        second string
  len         the length

Returns:      0, 1, or -1
*/

int
PRIV(strncmp)(PCRE2_SPTR str1, PCRE2_SPTR str2, size_t len)
{
  PCRE2_LOCAL_SPTR_VIEW p1 = string_length_view(str1, len);
  PCRE2_LOCAL_SPTR_VIEW p2 = string_length_view(str2, len);
  PCRE2_UCHAR c1, c2;
  for (; len > 0; len--)
  {
    c1 = *p1++;
    c2 = *p2++;
    if (c1 != c2)
      return ((c1 > c2) << 1) - 1;
  }

  return 0;
}


/*************************************************
* Compare PCRE2 string to 8-bit string by length *
*************************************************/

/* As the 8-bit string is almost always a literal, its type is specified as
const char *.

Arguments:
  str1        first string
  str2        second string
  len         the length

Returns:      0, 1, or -1
*/

int
PRIV(strncmp_c8)(PCRE2_SPTR str1, const char *str2, size_t len)
{
  PCRE2_LOCAL_SPTR_VIEW p1 = string_length_view(str1, len);
  PCRE2_LOCAL_C8_VIEW p2 = c8_length_view(str2, len);
  PCRE2_UCHAR c1, c2;
  for (; len > 0; len--)
  {
    c1 = *p1++;
    c2 = *p2++;
    if (c1 != c2)
      return ((c1 > c2) << 1) - 1;
  }

  return 0;
}


/*************************************************
*        Find the length of a PCRE2 string       *
*************************************************/

/*
Argument:    the string
Returns:     the length
*/

PCRE2_SIZE
PRIV(strlen)(PCRE2_SPTR str)
{
  PCRE2_LOCAL_SPTR_VIEW p = string_view(str);
  PCRE2_SIZE c = 0;
  while (*p++ != 0)
    c++;
  return c;
}


/*************************************************
* Copy 8-bit 0-terminated string to PCRE2 string *
*************************************************/

/* Arguments:
  str1     buffer to receive the string
  str2     8-bit string to be copied

Returns:   the number of code units used (excluding trailing zero)
*/

PCRE2_SIZE
PRIV(strcpy_c8)(PCRE2_UCHAR *str1, const char *str2)
{
  PCRE2_LOCAL_C8_VIEW s = c8_string_view(str2);
  PCRE2_SIZE length = 0;
  while (*s++ != 0)
    length++;

  PCRE2_LOCAL_UCHAR_VIEW base = string_destination_view(str1, length);
  PCRE2_LOCAL_UCHAR_VIEW t = base;
  s = c8_string_view(str2);
  while (*s != 0)
    *t++ = *s++;
  *t = 0;
  return t - base;
}

/* End of pcre2_string_utils.c */
