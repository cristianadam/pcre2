/*************************************************
*      Perl-Compatible Regular Expressions       *
*************************************************/

/* PCRE is a library of functions to support regular expressions whose syntax
and semantics are as close as possible to those of the Perl 5 language.

                       Written by Philip Hazel
     Original API code Copyright (c) 1997-2012 University of Cambridge
          New API code Copyright (c) 2016-2024 University of Cambridge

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


#include "pcre2_internal.h"

#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
typedef PCRE2_UCHAR *SUB_LOCAL_U8_SINGLE __single;
typedef PCRE2_UCHAR *SUB_LOCAL_U8_VIEW __bidi_indexable;
typedef const uint8_t *SUB_LOCAL_BYTE_VIEW __bidi_indexable;
typedef PCRE2_SPTR SUB_LOCAL_SPTR_SINGLE __single;
typedef PCRE2_SPTR SUB_LOCAL_SPTR_VIEW __bidi_indexable;
typedef PCRE2_UCHAR **SUB_LOCAL_LIST_VIEW __bidi_indexable;
typedef PCRE2_SIZE *SUB_LOCAL_SIZE_VIEW __bidi_indexable;
typedef pcre2_memctl *SUB_LOCAL_MEMCTL_SINGLE __single;
typedef void *SUB_LOCAL_VOID_SINGLE __single;
typedef char *SUB_LOCAL_UNSAFE_CHAR __unsafe_indexable;
#  define SUB_LOCAL_UNSAFE __unsafe
#  define SUB_LOCAL_NULLABLE _Nullable
#else
typedef PCRE2_UCHAR *SUB_LOCAL_U8_SINGLE;
typedef PCRE2_UCHAR *SUB_LOCAL_U8_VIEW;
typedef const uint8_t *SUB_LOCAL_BYTE_VIEW;
typedef PCRE2_SPTR SUB_LOCAL_SPTR_SINGLE;
typedef PCRE2_SPTR SUB_LOCAL_SPTR_VIEW;
typedef PCRE2_UCHAR **SUB_LOCAL_LIST_VIEW;
typedef PCRE2_SIZE *SUB_LOCAL_SIZE_VIEW;
typedef pcre2_memctl *SUB_LOCAL_MEMCTL_SINGLE;
typedef void *SUB_LOCAL_VOID_SINGLE;
typedef char *SUB_LOCAL_UNSAFE_CHAR;
#  define SUB_LOCAL_UNSAFE
#  define SUB_LOCAL_NULLABLE
#endif

SUB_LOCAL_UNSAFE static SUB_LOCAL_U8_VIEW
sub_u8_view(PCRE2_UCHAR *SUB_LOCAL_NULLABLE p, PCRE2_SIZE length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_UCHAR *, p, length * sizeof(*p));
#else
  (void)length;
  return p;
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_BYTE_VIEW
sub_byte_view(const void *SUB_LOCAL_NULLABLE p, size_t length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(const uint8_t *, p, length);
#else
  (void)length;
  return p;
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_SPTR_VIEW
sub_subject_view(const pcre2_match_data *match_data)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_SPTR, match_data->subject,
                                       match_data->subject_length * sizeof(PCRE2_UCHAR));
#else
  return match_data->subject;
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_SPTR_VIEW
sub_name_table_view(const pcre2_code *code)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  SUB_LOCAL_BYTE_VIEW bytes = sub_byte_view(code, code->blocksize);
  PCRE2_SIZE length = BYTES2CU(code->blocksize - sizeof(pcre2_real_code));
  return __unsafe_forge_bidi_indexable(PCRE2_SPTR, bytes + sizeof(pcre2_real_code),
                                       length * sizeof(PCRE2_UCHAR));
#else
  return (PCRE2_SPTR)((const char *)code + sizeof(pcre2_real_code));
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_SPTR_VIEW
sub_entry_view(SUB_LOCAL_SPTR_SINGLE first, SUB_LOCAL_SPTR_SINGLE last, int entrysize)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  PCRE2_SIZE length = (PCRE2_SIZE)(last - first + entrysize);
  return __unsafe_forge_bidi_indexable(PCRE2_SPTR, first, length * sizeof(*first));
#else
  (void)last;
  (void)entrysize;
  return first;
#endif
}

SUB_LOCAL_UNSAFE static int
sub_entry_count(SUB_LOCAL_SPTR_SINGLE first, SUB_LOCAL_SPTR_SINGLE last, int entrysize)
{
  return (int)((last - first) / entrysize) + 1;
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_LIST_VIEW
sub_list_view(SUB_LOCAL_BYTE_VIEW bytes, size_t offset, int count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_UCHAR **, bytes + offset,
                                       (size_t)(count + 1) * sizeof(PCRE2_UCHAR *));
#else
  (void)count;
  return (SUB_LOCAL_LIST_VIEW)(bytes + offset);
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_SIZE_VIEW
sub_size_view(SUB_LOCAL_BYTE_VIEW bytes, size_t offset, int count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_SIZE *, bytes + offset,
                                       (size_t)count * sizeof(PCRE2_SIZE));
#else
  (void)count;
  return (SUB_LOCAL_SIZE_VIEW)(bytes + offset);
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_U8_VIEW
sub_u8_at(SUB_LOCAL_BYTE_VIEW bytes, size_t offset, size_t length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_UCHAR *, bytes + offset, length);
#else
  (void)length;
  return (SUB_LOCAL_U8_VIEW)(bytes + offset);
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_VOID_SINGLE
sub_allocation(void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(void *, p);
#else
  return p;
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_MEMCTL_SINGLE
sub_memctl_from_match(const pcre2_match_data *match_data)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_memctl *, match_data);
#else
  return (pcre2_memctl *)match_data;
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_MEMCTL_SINGLE
sub_memctl_from_allocation(SUB_LOCAL_VOID_SINGLE p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_memctl *, p);
#else
  return (pcre2_memctl *)p;
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_U8_VIEW
sub_allocation_data(SUB_LOCAL_VOID_SINGLE allocation, size_t length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  SUB_LOCAL_UNSAFE_CHAR p = (SUB_LOCAL_UNSAFE_CHAR)allocation;
  p += sizeof(pcre2_memctl);
  return __unsafe_forge_bidi_indexable(PCRE2_UCHAR *, p,
                                       length - sizeof(pcre2_memctl));
#else
  (void)length;
  return (PCRE2_UCHAR *)((char *)allocation + sizeof(pcre2_memctl));
#endif
}

SUB_LOCAL_UNSAFE static PCRE2_UCHAR *
sub_u8_result(SUB_LOCAL_U8_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(PCRE2_UCHAR *, p);
#else
  return p;
#endif
}

SUB_LOCAL_UNSAFE static PCRE2_SPTR
sub_sptr_result(SUB_LOCAL_SPTR_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(PCRE2_SPTR, p);
#else
  return p;
#endif
}

SUB_LOCAL_UNSAFE static PCRE2_UCHAR **
sub_list_result(SUB_LOCAL_LIST_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(PCRE2_UCHAR **, p);
#else
  return p;
#endif
}

SUB_LOCAL_UNSAFE static PCRE2_SIZE *
sub_size_result(SUB_LOCAL_SIZE_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(PCRE2_SIZE *, p);
#else
  return p;
#endif
}

SUB_LOCAL_UNSAFE static void *
sub_memctl_void(SUB_LOCAL_MEMCTL_SINGLE p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(void *, p);
#else
  return p;
#endif
}

SUB_LOCAL_UNSAFE static SUB_LOCAL_MEMCTL_SINGLE
sub_memctl_before(const void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  SUB_LOCAL_UNSAFE_CHAR q = (SUB_LOCAL_UNSAFE_CHAR)p;
  q -= sizeof(pcre2_memctl);
  return __unsafe_forge_single(pcre2_memctl *, q);
#else
  return (pcre2_memctl *)((char *)p - sizeof(pcre2_memctl));
#endif
}

SUB_LOCAL_UNSAFE static PCRE2_SPTR *
sub_null_sptr_ptr(void)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(PCRE2_SPTR *, NULL);
#else
  return NULL;
#endif
}



/*************************************************
*   Copy named captured string to given buffer   *
*************************************************/

/* This function copies a single captured substring into a given buffer,
identifying it by name. If the regex permits duplicate names, the first
substring that is set is chosen.

Arguments:
  match_data     points to the match data
  stringname     the name of the required substring
  buffer         where to put the substring
  sizeptr        the size of the buffer, updated to the size of the substring

Returns:         if successful: zero
                 if not successful, a negative error code:
                   (1) an error from nametable_scan()
                   (2) an error from copy_bynumber()
                   (3) PCRE2_ERROR_UNAVAILABLE: no group is in ovector
                   (4) PCRE2_ERROR_UNSET: all named groups in ovector are unset
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_copy_byname(pcre2_match_data *match_data, PCRE2_SPTR stringname,
                            PCRE2_UCHAR *buffer, PCRE2_SIZE *sizeptr)
{
  /* Preconditions on argument values */

  PCRE2_ASSERT(match_data != NULL);
  PCRE2_ASSERT(stringname != NULL);
  PCRE2_ASSERT(sizeptr != NULL);
  PCRE2_ASSERT(*sizeptr == 0 || buffer != NULL);

  /* Preconditions on argument state */

  PCRE2_ASSERT(match_data->rc < 0 || match_data->code != NULL);

  if (match_data->matchedby == PCRE2_MATCHEDBY_DFA_INTERPRETER)
    return PCRE2_ERROR_DFA_UFUNC;

  if (match_data->rc < 0)
    return match_data->rc;

  SUB_LOCAL_SPTR_SINGLE first, last;
  int entrysize = pcre2_substring_nametable_scan(match_data->code, stringname, &first, &last);
  if (entrysize < 0)
    return entrysize;

  int failrc = PCRE2_ERROR_UNAVAILABLE;
  int entry_count = sub_entry_count(first, last, entrysize);
  SUB_LOCAL_SPTR_VIEW entry = sub_entry_view(first, last, entrysize);
  for (int entry_index = 0; entry_index < entry_count; entry_index++, entry += entrysize)
  {
    uint32_t n = GET2(entry, 0);
    if (n < match_data->oveccount)
    {
      if (match_data->ovector[n * 2] != PCRE2_UNSET)
        return pcre2_substring_copy_bynumber(match_data, n, buffer, sizeptr);
      failrc = PCRE2_ERROR_UNSET;
    }
  }

  return failrc;
}



/*************************************************
*  Copy numbered captured string to given buffer *
*************************************************/

/* This function copies a single captured substring into a given buffer,
identifying it by number.

Arguments:
  match_data     points to the match data
  stringnumber   the number of the required substring
  buffer         where to put the substring
  sizeptr        the size of the buffer, updated to the size of the substring

Returns:         if successful: 0
                 if not successful, a negative error code:
                   PCRE2_ERROR_NOMEMORY: buffer too small
                   PCRE2_ERROR_NOSUBSTRING: no such substring
                   PCRE2_ERROR_UNAVAILABLE: ovector too small
                   PCRE2_ERROR_UNSET: substring is not set
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_copy_bynumber(pcre2_match_data *match_data, uint32_t stringnumber,
                              PCRE2_UCHAR *buffer, PCRE2_SIZE *sizeptr)
{
  /* Preconditions on argument values */

  PCRE2_ASSERT(match_data != NULL);
  PCRE2_ASSERT(sizeptr != NULL);
  PCRE2_ASSERT(*sizeptr == 0 || buffer != NULL);

  PCRE2_SIZE size;
  int rc = pcre2_substring_length_bynumber(match_data, stringnumber, &size);
  if (rc < 0)
    return rc;

  if (size + 1 > *sizeptr)
    return PCRE2_ERROR_NOMEMORY;

  SUB_LOCAL_U8_VIEW out = sub_u8_view(buffer, *sizeptr);
  SUB_LOCAL_SPTR_VIEW subject = sub_subject_view(match_data);
  if (size != 0)
    memcpy(out, subject + match_data->ovector[stringnumber * 2], CU2BYTES(size));
  out[size] = 0;
  *sizeptr = size;
  return 0;
}



/*************************************************
*          Extract named captured string         *
*************************************************/

/* This function copies a single captured substring, identified by name, into
new memory. If the regex permits duplicate names, the first substring that is
set is chosen.

Arguments:
  match_data     pointer to match_data
  stringname     the name of the required substring
  stringptr      where to put the pointer to the new memory
  sizeptr        where to put the length of the substring

Returns:         if successful: zero
                 if not successful, a negative value:
                   (1) an error from nametable_scan()
                   (2) an error from get_bynumber()
                   (3) PCRE2_ERROR_UNAVAILABLE: no group is in ovector
                   (4) PCRE2_ERROR_UNSET: all named groups in ovector are unset
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_get_byname(pcre2_match_data *match_data, PCRE2_SPTR stringname,
                           PCRE2_UCHAR **stringptr, PCRE2_SIZE *sizeptr)
{
  /* Preconditions on argument values */

  PCRE2_ASSERT(match_data != NULL);
  PCRE2_ASSERT(stringname != NULL);
  PCRE2_ASSERT(stringptr != NULL);
  PCRE2_ASSERT(sizeptr != NULL);

  /* Preconditions on argument state */

  PCRE2_ASSERT(match_data->rc < 0 || match_data->code != NULL);

  if (match_data->matchedby == PCRE2_MATCHEDBY_DFA_INTERPRETER)
    return PCRE2_ERROR_DFA_UFUNC;

  if (match_data->rc < 0)
    return match_data->rc;

  SUB_LOCAL_SPTR_SINGLE first, last;
  int entrysize = pcre2_substring_nametable_scan(match_data->code, stringname, &first, &last);
  if (entrysize < 0)
    return entrysize;

  int failrc = PCRE2_ERROR_UNAVAILABLE;
  int entry_count = sub_entry_count(first, last, entrysize);
  SUB_LOCAL_SPTR_VIEW entry = sub_entry_view(first, last, entrysize);
  for (int entry_index = 0; entry_index < entry_count; entry_index++, entry += entrysize)
  {
    uint32_t n = GET2(entry, 0);
    if (n < match_data->oveccount)
    {
      if (match_data->ovector[n * 2] != PCRE2_UNSET)
        return pcre2_substring_get_bynumber(match_data, n, stringptr, sizeptr);
      failrc = PCRE2_ERROR_UNSET;
    }
  }

  return failrc;
}



/*************************************************
*      Extract captured string to new memory     *
*************************************************/

/* This function copies a single captured substring into a piece of new
memory.

Arguments:
  match_data     points to match data
  stringnumber   the number of the required substring
  stringptr      where to put a pointer to the new memory
  sizeptr        where to put the size of the substring

Returns:         if successful: 0
                 if not successful, a negative error code:
                   PCRE2_ERROR_NOMEMORY: failed to get memory
                   PCRE2_ERROR_NOSUBSTRING: no such substring
                   PCRE2_ERROR_UNAVAILABLE: ovector too small
                   PCRE2_ERROR_UNSET: substring is not set
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_get_bynumber(pcre2_match_data *match_data, uint32_t stringnumber,
                             PCRE2_UCHAR **stringptr, PCRE2_SIZE *sizeptr)
{
  /* Preconditions on argument values */

  PCRE2_ASSERT(match_data != NULL);
  PCRE2_ASSERT(stringptr != NULL);
  PCRE2_ASSERT(sizeptr != NULL);

  PCRE2_SIZE size;
  int rc = pcre2_substring_length_bynumber(match_data, stringnumber, &size);
  if (rc < 0)
    return rc;

  /* LCOV_EXCL_START - it should be unreachable for any substring's size in
  bytes to overflow size_t */
  if (size > ((PCRE2_SIZE_MAX - sizeof(pcre2_memctl)) / CU2BYTES(1)) - 1)
  {
    PCRE2_DEBUG_UNREACHABLE();
    return PCRE2_ERROR_NOMEMORY;
  }
  /* LCOV_EXCL_STOP */

  size_t allocation_size = sizeof(pcre2_memctl) + CU2BYTES(size + 1);
  SUB_LOCAL_VOID_SINGLE allocation = sub_allocation(
      PRIV(memctl_malloc)(allocation_size, sub_memctl_from_match(match_data)));
  if (allocation == NULL)
    return PCRE2_ERROR_NOMEMORY;

  SUB_LOCAL_U8_VIEW storage = sub_allocation_data(allocation, allocation_size);
  SUB_LOCAL_U8_VIEW yield = storage;
  SUB_LOCAL_SPTR_VIEW subject = sub_subject_view(match_data);
  if (size != 0)
    memcpy(yield, subject + match_data->ovector[stringnumber * 2], CU2BYTES(size));
  yield[size] = 0;
  *stringptr = sub_u8_result(yield);
  *sizeptr = size;
  return 0;
}



/*************************************************
*       Free memory obtained by get_substring    *
*************************************************/

/*
Argument:     the result of a previous pcre2_substring_get_byxxx()
Returns:      nothing
*/

PCRE2_EXP_DEFN void PCRE2_CALL_CONVENTION
pcre2_substring_free(PCRE2_UCHAR *string)
{
  if (string != NULL)
  {
    SUB_LOCAL_MEMCTL_SINGLE memctl = sub_memctl_before(string);
    memctl->free(sub_memctl_void(memctl), memctl->memory_data);
  }
}



/*************************************************
*         Get length of a named substring        *
*************************************************/

/* This function returns the length of a named captured substring. If the regex
permits duplicate names, the first substring that is set is chosen.

Arguments:
  match_data      pointer to match data
  stringname      the name of the required substring
  sizeptr         where to put the length, if not NULL

Returns:          0 if successful, else a negative error number
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_length_byname(pcre2_match_data *match_data, PCRE2_SPTR stringname,
                              PCRE2_SIZE *sizeptr)
{
  /* Preconditions on argument values */

  PCRE2_ASSERT(match_data != NULL);
  PCRE2_ASSERT(stringname != NULL);

  /* Preconditions on argument state */

  PCRE2_ASSERT(match_data->rc < 0 || match_data->code != NULL);

  if (match_data->matchedby == PCRE2_MATCHEDBY_DFA_INTERPRETER)
    return PCRE2_ERROR_DFA_UFUNC;

  if (match_data->rc < 0)
    return match_data->rc;

  SUB_LOCAL_SPTR_SINGLE first, last;
  int entrysize = pcre2_substring_nametable_scan(match_data->code, stringname, &first, &last);
  if (entrysize < 0)
    return entrysize;

  int failrc = PCRE2_ERROR_UNAVAILABLE;
  int entry_count = sub_entry_count(first, last, entrysize);
  SUB_LOCAL_SPTR_VIEW entry = sub_entry_view(first, last, entrysize);
  for (int entry_index = 0; entry_index < entry_count; entry_index++, entry += entrysize)
  {
    uint32_t n = GET2(entry, 0);
    if (n < match_data->oveccount)
    {
      if (match_data->ovector[n * 2] != PCRE2_UNSET)
        return pcre2_substring_length_bynumber(match_data, n, sizeptr);
      failrc = PCRE2_ERROR_UNSET;
    }
  }

  return failrc;
}



/*************************************************
*        Get length of a numbered substring      *
*************************************************/

/* This function returns the length of a captured substring. If the start is
beyond the end (which can happen when \K is used in an assertion), it sets the
length to zero.

Arguments:
  match_data      pointer to match data
  stringnumber    the number of the required substring
  sizeptr         where to put the length, if not NULL

Returns:         if successful: 0
                 if not successful, a negative error code:
                   PCRE2_ERROR_NOSUBSTRING: no such substring
                   PCRE2_ERROR_UNAVAILABLE: ovector is too small
                   PCRE2_ERROR_UNSET: substring is not set
                   PCRE2_ERROR_INVALIDOFFSET: internal error, should not occur
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_length_bynumber(pcre2_match_data *match_data, uint32_t stringnumber,
                                PCRE2_SIZE *sizeptr)
{
  /* Preconditions on argument values */

  PCRE2_ASSERT(match_data != NULL);

  int count = match_data->rc;
  if (count == PCRE2_ERROR_PARTIAL)
  {
    if (stringnumber > 0)
      return PCRE2_ERROR_PARTIAL;
    count = 0;
  }
  else if (count < 0)
  {
    return count; // Match failed
  }

  if (match_data->matchedby != PCRE2_MATCHEDBY_DFA_INTERPRETER)
  {
    if (stringnumber > match_data->code->top_bracket)
      return PCRE2_ERROR_NOSUBSTRING;
    if (stringnumber >= match_data->oveccount)
      return PCRE2_ERROR_UNAVAILABLE;
    if (match_data->ovector[stringnumber * 2] == PCRE2_UNSET)
      return PCRE2_ERROR_UNSET;
  }
  else // Matched using pcre2_dfa_match()
  {
    if (stringnumber >= match_data->oveccount)
      return PCRE2_ERROR_UNAVAILABLE;
    if (count != 0 && stringnumber >= (uint32_t)count)
      return PCRE2_ERROR_UNSET;
  }

  PCRE2_SIZE left = match_data->ovector[stringnumber * 2];
  PCRE2_SIZE right = match_data->ovector[stringnumber * 2 + 1];

  /* LCOV_EXCL_START - this appears to be unreachable, as the ovector and
  subject_length should always be set consistently, no matter what misbehaviour
  the caller has committed. */
  if (left > match_data->subject_length || right > match_data->subject_length)
  {
    PCRE2_DEBUG_UNREACHABLE();
    return PCRE2_ERROR_INVALIDOFFSET;
  }
  /* LCOV_EXCL_STOP */

  if (sizeptr != NULL)
    *sizeptr = (left > right) ? 0 : right - left;
  return 0;
}



/*************************************************
*    Extract all captured strings to new memory  *
*************************************************/

/* This function gets one chunk of memory and builds a list of pointers and all
the captured substrings in it. A NULL pointer is put on the end of the list.
The substrings are zero-terminated, but also, if the final argument is
non-NULL, a list of lengths is also returned. This allows binary data to be
handled.

Arguments:
  match_data     points to the match data
  listptr        set to point to the list of pointers
  lengthsptr     set to point to the list of lengths (may be NULL)

Returns:         if successful: 0
                 if not successful, a negative error code:
                   PCRE2_ERROR_NOMEMORY: failed to get memory,
                   or a match failure code
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_list_get(pcre2_match_data *match_data, PCRE2_UCHAR ***listptr,
                         PCRE2_SIZE **lengthsptr)
{
  /* Preconditions on argument values */

  PCRE2_ASSERT(match_data != NULL);
  PCRE2_ASSERT(listptr != NULL);

  int count = match_data->rc;
  if (count < 0)
    return count; // Match failed
  if (count == 0)
    count = match_data->oveccount; // ovector too small

  int count2 = 2 * count;
  PCRE2_SIZE *ovector = match_data->ovector;

  /* The size of the header and lengths cannot overflow as the count is read
  from a uint16_t. */

  PCRE2_SIZE size = sizeof(pcre2_memctl) + sizeof(PCRE2_UCHAR *); // For final NULL
  if (lengthsptr != NULL)
    size += sizeof(PCRE2_SIZE) * count; // For lengths

  /* The substrings may overlap (for example, nested captures, captures in
  lookarounds, or multiple DFA matches), so their total length is not bounded by
  the subject length, and can overflow PCRE2_SIZE. */

  for (int i = 0; i < count2; i += 2)
  {
    if (size > PCRE2_SIZE_MAX - (sizeof(PCRE2_UCHAR *) + CU2BYTES(1)))
      return PCRE2_ERROR_NOMEMORY;
    size += sizeof(PCRE2_UCHAR *) + CU2BYTES(1);

    if (ovector[i + 1] > ovector[i])
    {
      PCRE2_SIZE length = ovector[i + 1] - ovector[i];
      if (length > (PCRE2_SIZE_MAX - size) / CU2BYTES(1))
        return PCRE2_ERROR_NOMEMORY;
      size += CU2BYTES(length);
    }
  }

  size_t allocation_size = size;
  size_t list_offset = sizeof(pcre2_memctl);
  size_t lens_offset = list_offset + sizeof(PCRE2_UCHAR *) * (count + 1);
  size_t sp_offset = lens_offset + (lengthsptr != NULL ? sizeof(PCRE2_SIZE) * count : 0);
  SUB_LOCAL_VOID_SINGLE allocation = sub_allocation(
      PRIV(memctl_malloc)(allocation_size, sub_memctl_from_match(match_data)));
  if (allocation == NULL)
    return PCRE2_ERROR_NOMEMORY;

  SUB_LOCAL_BYTE_VIEW bytes = sub_byte_view(allocation, allocation_size);
  SUB_LOCAL_LIST_VIEW listp = sub_list_view(bytes, list_offset, count);
  SUB_LOCAL_SIZE_VIEW lensp = sub_size_view(bytes, lens_offset, count);
  SUB_LOCAL_U8_VIEW sp = sub_u8_at(bytes, sp_offset, allocation_size - sp_offset);
  *listptr = sub_list_result(listp);
  if (lengthsptr != NULL)
    *lengthsptr = sub_size_result(lensp);

  SUB_LOCAL_SPTR_VIEW subject = sub_subject_view(match_data);
  for (int i = 0; i < count2; i += 2)
  {
    size = (ovector[i + 1] > ovector[i]) ? (ovector[i + 1] - ovector[i]) : 0;

    /* Size == 0 includes the case when the capture is unset. Avoid adding
    PCRE2_UNSET to match_data->subject because it overflows, even though with
    zero size calling memcpy() is harmless. */

    if (size != 0)
      memcpy(sp, subject + ovector[i], CU2BYTES(size));
    *listp++ = sub_u8_result(sp);
    if (lengthsptr != NULL)
      *lensp++ = size;
    sp += size;
    *sp++ = 0;
  }

  memset(listp, 0, sizeof(*listp));
  return 0;
}



/*************************************************
*   Free memory obtained by substring_list_get   *
*************************************************/

/*
Argument:     the result of a previous pcre2_substring_list_get()
Returns:      nothing
*/

PCRE2_EXP_DEFN void PCRE2_CALL_CONVENTION
pcre2_substring_list_free(PCRE2_UCHAR **list)
{
  if (list != NULL)
  {
    SUB_LOCAL_MEMCTL_SINGLE memctl = sub_memctl_before(list);
    memctl->free(sub_memctl_void(memctl), memctl->memory_data);
  }
}



/*************************************************
*     Find (multiple) entries for named string   *
*************************************************/

/* This function scans the nametable for a given name, using binary chop. It
returns either two pointers to the entries in the table, or, if no pointers are
given, the number of a unique group with the given name. If duplicate names are
permitted, and the name is not unique, an error is generated.

Arguments:
  code        the compiled regex
  stringname  the name whose entries required
  firstptr    where to put the pointer to the first entry
  lastptr     where to put the pointer to the last entry

Returns:      PCRE2_ERROR_NOSUBSTRING if the name is not found
              otherwise, if firstptr and lastptr are NULL:
                a group number for a unique substring
                else PCRE2_ERROR_NOUNIQUESUBSTRING
              otherwise:
                the length of each entry, having set firstptr and lastptr
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_nametable_scan(const pcre2_code *code, PCRE2_SPTR stringname, PCRE2_SPTR *firstptr,
                               PCRE2_SPTR *lastptr)
{
  /* Preconditions on argument values */

  PCRE2_ASSERT(code != NULL);
  PCRE2_ASSERT(stringname != NULL);
  PCRE2_ASSERT(firstptr == NULL || lastptr != NULL);

  uint16_t entrysize = code->name_entry_size;
  SUB_LOCAL_SPTR_VIEW nametable = sub_name_table_view(code);

  uint16_t top = code->name_count;
  uint16_t bot = 0;
  while (top > bot)
  {
    uint16_t mid = (top + bot) / 2;
    SUB_LOCAL_SPTR_VIEW entry = nametable + entrysize * mid;
    int c = PRIV(strcmp)(stringname, sub_sptr_result(entry + IMM2_SIZE));
    if (c == 0)
    {
      SUB_LOCAL_SPTR_VIEW lastentry = nametable + entrysize * (code->name_count - 1);
      SUB_LOCAL_SPTR_VIEW first = entry;
      SUB_LOCAL_SPTR_VIEW last = entry;
      while (first > nametable)
      {
        if (PRIV(strcmp)(stringname, sub_sptr_result(first - entrysize + IMM2_SIZE)) != 0)
          break;
        first -= entrysize;
      }

      while (last < lastentry)
      {
        if (PRIV(strcmp)(stringname, sub_sptr_result(last + entrysize + IMM2_SIZE)) != 0)
          break;
        last += entrysize;
      }

      if (firstptr == NULL)
        return (first == last) ? (int)GET2(entry, 0) : PCRE2_ERROR_NOUNIQUESUBSTRING;
      *firstptr = sub_sptr_result(first);
      *lastptr = sub_sptr_result(last);
      return entrysize;
    }

    if (c > 0)
      bot = mid + 1;
    else
      top = mid;
  }

  return PCRE2_ERROR_NOSUBSTRING;
}


/*************************************************
*           Find number for named string         *
*************************************************/

/* This function is a convenience wrapper for pcre2_substring_nametable_scan()
when it is known that names are unique. If there are duplicate names, it is not
defined which number is returned.

Arguments:
  code        the compiled regex
  stringname  the name whose number is required

Returns:      the number of the named parenthesis, or a negative number
                PCRE2_ERROR_NOSUBSTRING if not found
                PCRE2_ERROR_NOUNIQUESUBSTRING if not unique
*/

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_substring_number_from_name(const pcre2_code *code, PCRE2_SPTR stringname)
{
  return pcre2_substring_nametable_scan(code, stringname, sub_null_sptr_ptr(), sub_null_sptr_ptr());
}

/* End of pcre2_substring.c */
