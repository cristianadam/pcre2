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


#include "pcre2_compile.h"

#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
typedef PCRE2_UCHAR *CG_LOCAL_U8_VIEW __bidi_indexable;
typedef uint8_t *CG_LOCAL_BYTE_VIEW __bidi_indexable;
typedef uint16_t *CG_LOCAL_U16_VIEW __bidi_indexable;
typedef uint32_t *CG_LOCAL_U32_VIEW __bidi_indexable;
typedef PCRE2_SPTR CG_LOCAL_SPTR_VIEW __bidi_indexable;
typedef named_group *CG_LOCAL_NAMED_VIEW __bidi_indexable;
typedef named_group *CG_LOCAL_UNSAFE_NAMED __unsafe_indexable;
typedef recurse_arguments *CG_LOCAL_RECURSE_SINGLE __single;
typedef void *CG_LOCAL_VOID_SINGLE __single;
typedef uint32_t *CG_LOCAL_UNSAFE_U32 __unsafe_indexable;
typedef char *CG_LOCAL_UNSAFE_CHAR __unsafe_indexable;
#  define CG_LOCAL_UNSAFE __unsafe
#  define CG_LOCAL_NULLABLE _Nullable
#else
typedef PCRE2_UCHAR *CG_LOCAL_U8_VIEW;
typedef uint8_t *CG_LOCAL_BYTE_VIEW;
typedef uint16_t *CG_LOCAL_U16_VIEW;
typedef uint32_t *CG_LOCAL_U32_VIEW;
typedef PCRE2_SPTR CG_LOCAL_SPTR_VIEW;
typedef named_group *CG_LOCAL_NAMED_VIEW;
typedef named_group *CG_LOCAL_UNSAFE_NAMED;
typedef recurse_arguments *CG_LOCAL_RECURSE_SINGLE;
typedef void *CG_LOCAL_VOID_SINGLE;
typedef uint32_t *CG_LOCAL_UNSAFE_U32;
typedef char *CG_LOCAL_UNSAFE_CHAR;
#  define CG_LOCAL_UNSAFE
#  define CG_LOCAL_NULLABLE
#endif

CG_LOCAL_UNSAFE static CG_LOCAL_U8_VIEW
cg_u8_view(PCRE2_UCHAR *CG_LOCAL_NULLABLE p, size_t length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_UCHAR *, p, length * sizeof(*p));
#else
  (void)length;
  return p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_U16_VIEW
cg_u16_view(uint16_t *p, size_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(uint16_t *, p, count * sizeof(*p));
#else
  (void)count;
  return p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_U32_VIEW
cg_u32_view(uint32_t *p, size_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(uint32_t *, p, count * sizeof(*p));
#else
  (void)count;
  return p;
#endif
}

CG_LOCAL_UNSAFE static uint32_t *
cg_u32_single(CG_LOCAL_U32_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(uint32_t *, p);
#else
  return p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_SPTR_VIEW
cg_sptr_view(PCRE2_SPTR p, PCRE2_SIZE length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(PCRE2_SPTR, p, length * sizeof(*p));
#else
  (void)length;
  return p;
#endif
}

CG_LOCAL_UNSAFE static PCRE2_SPTR
cg_sptr_single(CG_LOCAL_SPTR_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(PCRE2_SPTR, p);
#else
  return p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_NAMED_VIEW
cg_named_view(named_group *p, size_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(named_group *, p, count * sizeof(*p));
#else
  (void)count;
  return p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_NAMED_VIEW
cg_named_at(const compile_block *cb, named_group *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  CG_LOCAL_UNSAFE_NAMED base = (CG_LOCAL_UNSAFE_NAMED)cb->named_groups;
  CG_LOCAL_UNSAFE_NAMED q = (CG_LOCAL_UNSAFE_NAMED)p;
  size_t count = cb->names_found - (size_t)(q - base);
  return __unsafe_forge_bidi_indexable(named_group *, q, count * sizeof(*q));
#else
  (void)cb;
  return p;
#endif
}

CG_LOCAL_UNSAFE static named_group *
cg_named_single(CG_LOCAL_NAMED_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(named_group *, p);
#else
  return p;
#endif
}

CG_LOCAL_UNSAFE static named_group *
cg_null_named(void)
{
  return NULL;
}

CG_LOCAL_UNSAFE static PCRE2_UCHAR *
cg_null_u8(void)
{
  return NULL;
}

CG_LOCAL_UNSAFE static uint32_t *
cg_null_u32(void)
{
  return NULL;
}

CG_LOCAL_UNSAFE static CG_LOCAL_SPTR_VIEW
cg_pattern_view(const compile_block *cb)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  CG_LOCAL_UNSAFE_CHAR p = (CG_LOCAL_UNSAFE_CHAR)cb->start_pattern;
  CG_LOCAL_UNSAFE_CHAR end = (CG_LOCAL_UNSAFE_CHAR)cb->end_pattern;
  return __unsafe_forge_bidi_indexable(PCRE2_SPTR, p, (PCRE2_SIZE)(end - p));
#else
  return cb->start_pattern;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_U32_VIEW
cg_parsed_view(uint32_t *p, const compile_block *cb)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  CG_LOCAL_UNSAFE_U32 q = (CG_LOCAL_UNSAFE_U32)p;
  CG_LOCAL_UNSAFE_U32 end = (CG_LOCAL_UNSAFE_U32)cb->parsed_pattern_end;
  return __unsafe_forge_bidi_indexable(uint32_t *, q, (size_t)(end - q) * sizeof(*q));
#else
  (void)cb;
  return p;
#endif
}

CG_LOCAL_UNSAFE static PCRE2_SIZE
cg_pattern_offset(const compile_block *cb, PCRE2_SPTR p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  CG_LOCAL_UNSAFE_CHAR base = (CG_LOCAL_UNSAFE_CHAR)cb->start_pattern;
  CG_LOCAL_UNSAFE_CHAR q = (CG_LOCAL_UNSAFE_CHAR)p;
  return (PCRE2_SIZE)(q - base) / sizeof(PCRE2_UCHAR);
#else
  return p - cb->start_pattern;
#endif
}

CG_LOCAL_UNSAFE static PCRE2_SPTR
cg_u8_sptr_single(CG_LOCAL_U8_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(PCRE2_SPTR, p);
#else
  return p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_VOID_SINGLE
cg_allocation(void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(void *, p);
#else
  return p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_BYTE_VIEW
cg_allocation_u8(CG_LOCAL_VOID_SINGLE p, size_t length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(uint8_t *, p, length);
#else
  (void)length;
  return p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_RECURSE_SINGLE
cg_recurse_allocation(void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(recurse_arguments *, p);
#else
  return (CG_LOCAL_RECURSE_SINGLE)p;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_BYTE_VIEW
cg_recurse_bytes(CG_LOCAL_RECURSE_SINGLE args, size_t length)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(uint8_t *, args, length);
#else
  (void)length;
  return (uint8_t *)args;
#endif
}

CG_LOCAL_UNSAFE static CG_LOCAL_U16_VIEW
cg_u16_at(CG_LOCAL_BYTE_VIEW bytes, size_t offset, size_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(uint16_t *, bytes + offset, count * sizeof(uint16_t));
#else
  (void)count;
  return (CG_LOCAL_U16_VIEW)(bytes + offset);
#endif
}

CG_LOCAL_UNSAFE static void *
cg_free_ptr(const void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(void *, p);
#else
  return (void *)p;
#endif
}

/*************************************************
*   Compute the hash code from a capture name    *
*************************************************/

/* This function returns with a simple hash code
computed from the name of a capture group.

Arguments:
  name         name of the capture group
  length       the length of the name

Returns:       hash code
*/

uint16_t
PRIV(compile_get_hash_from_name)(PCRE2_SPTR name, uint32_t length)
{
  CG_LOCAL_SPTR_VIEW name_view = cg_sptr_view(name, length);
  uint16_t hash;

  PCRE2_ASSERT(length > 0);

  hash = (uint16_t)((name_view[0] & 0x7f) | ((name_view[length - 1] & 0xff) << 7));
  PCRE2_ASSERT(hash <= NAMED_GROUP_HASH_MASK);
  return hash;
}


/*************************************************
*   Get the descriptor of a known named capture  *
*************************************************/

/* This function returns the descriptor in the
named group list of a known capture group.

Arguments:
  name         name of the capture group
  length       the length of the name

Returns:       pointer to the descriptor when found,
               NULL otherwise
 */

named_group *
PRIV(compile_find_named_group)(PCRE2_SPTR name, uint32_t length, compile_block *cb)
{
  uint16_t hash = PRIV(compile_get_hash_from_name)(name, length);
  CG_LOCAL_NAMED_VIEW groups = cg_named_view(cb->named_groups, cb->names_found);
  CG_LOCAL_NAMED_VIEW ng = groups;
  CG_LOCAL_NAMED_VIEW end = groups + cb->names_found;

  for (ng = groups; ng < end; ng++)
    if (length == ng->length && hash == NAMED_GROUP_GET_HASH(ng) &&
        PRIV(strncmp)(name, cg_sptr_single(cg_sptr_view(ng->name, ng->length)), length) == 0)
      return cg_named_single(ng);

  return cg_null_named();
}


/*************************************************
*     Add an entry to the name/number table      *
*************************************************/

/* This function is called between compiling passes to add an entry to the
name/number table, maintaining alphabetical order. Checking for permitted
and forbidden duplicates has already been done.

Arguments:
  cb           the compile data block
  nb           named group entry
  tablecount   the count of names in the table so far

Returns:       new tablecount
*/

uint32_t
PRIV(compile_add_name_to_table)(compile_block *cb, named_group *ng_single, uint32_t tablecount)
{
  uint32_t i;
  CG_LOCAL_NAMED_VIEW groups = cg_named_view(cb->named_groups, cb->names_found);
  CG_LOCAL_NAMED_VIEW ng = cg_named_at(cb, ng_single);
  CG_LOCAL_SPTR_VIEW name = cg_sptr_view(ng->name, ng->length);
  int length = ng->length;
  uint32_t duplicate_count = 1;

  CG_LOCAL_U8_VIEW slot = cg_u8_view(cb->name_table,
                                     (size_t)cb->names_found * cb->name_entry_size);

  PCRE2_ASSERT(length > 0);

  if ((ng->hash_dup & NAMED_GROUP_IS_DUPNAME) != 0)
  {
    CG_LOCAL_NAMED_VIEW ng_it = ng + 1;
    CG_LOCAL_NAMED_VIEW end = groups + cb->names_found;

    for (; ng_it < end; ng_it++)
      if (ng_it->name == cg_sptr_single(name))
        duplicate_count++;
  }

  for (i = 0; i < tablecount; i++)
  {
    int crc = memcmp(name, slot + IMM2_SIZE, CU2BYTES(length));
    if (crc == 0 && slot[IMM2_SIZE + length] != 0)
      crc = -1; // Current name is a substring

    /* Make space in the table and break the loop for an earlier name. For a
    duplicate or later name, carry on. We do this for duplicates so that in the
    simple case (when ?(| is not used) they are in order of their numbers. In all
    cases they are in the order in which they appear in the pattern. */

    if (crc < 0)
    {
      (void)memmove(slot + cb->name_entry_size * duplicate_count, slot,
                    CU2BYTES((tablecount - i) * cb->name_entry_size));
      break;
    }

    /* Continue the loop for a later or duplicate name */

    slot += cb->name_entry_size;
  }

  tablecount += duplicate_count;

  while (TRUE)
  {
    PUT2(slot, 0, ng->number);
    memcpy(slot + IMM2_SIZE, name, CU2BYTES(length));

    /* Add a terminating zero and fill the rest of the slot with zeroes so that
    the memory is all initialized. Otherwise valgrind moans about uninitialized
    memory when saving serialized compiled patterns. */

    memset(slot + IMM2_SIZE + length, 0, CU2BYTES(cb->name_entry_size - length - IMM2_SIZE));

    if (--duplicate_count == 0)
      break;

    while (TRUE)
    {
      ++ng;
      if (ng->name == cg_sptr_single(name))
        break;
    }

    slot += cb->name_entry_size;
  }

  return tablecount;
}


/*************************************************
*    Find details of duplicate group names       *
*************************************************/

/* This is called from compile_branch() when it needs to know the index and
count of duplicates in the names table when processing named backreferences,
either directly, or as conditions.

Arguments:
  name          points to the name
  length        the length of the name
  indexptr      where to put the index
  countptr      where to put the count of duplicates
  errorcodeptr  where to put an error code
  cb            the compile block

Returns:        TRUE if OK, FALSE if not, error code set
*/

BOOL
PRIV(compile_find_dupname_details)(PCRE2_SPTR name, uint32_t length, int *indexptr, int *countptr,
                                   int *errorcodeptr, compile_block *cb)
{
  uint32_t i, groupnumber;
  int count;
  CG_LOCAL_U8_VIEW slot = cg_u8_view(cb->name_table,
                                     (size_t)cb->names_found * cb->name_entry_size);
  CG_LOCAL_SPTR_VIEW name_view = cg_sptr_view(name, length);

  /* Find the first entry in the table */

  for (i = 0; i < cb->names_found; i++)
  {
    if (PRIV(strncmp)(cg_sptr_single(name_view), cg_u8_sptr_single(slot + IMM2_SIZE), length) == 0 && slot[IMM2_SIZE + length] == 0)
      break;
    slot += cb->name_entry_size;
  }

  /* This should not occur, because this function is called only when we know we
  have duplicate names. Give an internal error. */

  /* LCOV_EXCL_START */
  if (i >= cb->names_found)
  {
    PCRE2_DEBUG_UNREACHABLE();
    *errorcodeptr = ERR53;
    cb->erroroffset = cg_pattern_offset(cb, name);
    return FALSE;
  }
  /* LCOV_EXCL_STOP */

  /* Record the index and then see how many duplicates there are, updating the
  backref map and maximum back reference as we do. */

  *indexptr = i;
  count = 0;

  for (;;)
  {
    count++;
    groupnumber = GET2(slot, 0);
    cb->backref_map |= (groupnumber < 32) ? (1u << groupnumber) : 1;
    if (groupnumber > cb->top_backref)
      cb->top_backref = groupnumber;
    if (++i >= cb->names_found)
      break;
    slot += cb->name_entry_size;
    if (PRIV(strncmp)(cg_sptr_single(name_view), cg_u8_sptr_single(slot + IMM2_SIZE), length) != 0 || (slot + IMM2_SIZE)[length] != 0)
      break;
  }

  *countptr = count;
  return TRUE;
}


/* Process the capture list of scan substring and recurse operations. Return the
expanded entry count, or 0 on error after setting the error code and offset (at
least one argument must be present, so 0 cannot be a valid count). */

static size_t
PRIV(compile_process_capture_list)(uint32_t *pptr_single, PCRE2_SIZE offset, int *errorcodeptr,
                                   compile_block *cb)
{
  CG_LOCAL_U32_VIEW pptr = cg_parsed_view(pptr_single, cb);
  CG_LOCAL_NAMED_VIEW groups = cg_named_view(cb->named_groups, cb->names_found);
  CG_LOCAL_SPTR_VIEW pattern = cg_pattern_view(cb);
  size_t i, size = 0;
  CG_LOCAL_NAMED_VIEW ng;
  CG_LOCAL_SPTR_VIEW name;
  uint32_t length;
  CG_LOCAL_NAMED_VIEW end = groups + cb->names_found;

  while (TRUE)
  {
    size_t count = 1;

    ++pptr;

    switch (META_CODE(*pptr))
    {
    case META_OFFSET:
      GETPLUSOFFSET(offset, pptr);
      continue;

    case META_CAPTURE_NAME:
      offset += META_DATA(*pptr);
      length = *(++pptr);
      name = pattern + offset;

      named_group *found = PRIV(compile_find_named_group)(cg_sptr_single(name), length, cb);
      if (found == NULL)
      {
        *errorcodeptr = ERR15;
        cb->erroroffset = offset;
        return 0;
      }
      ng = cg_named_at(cb, found);

      if ((ng->hash_dup & NAMED_GROUP_IS_DUPNAME) == 0)
      {
        pptr[-1] = META_CAPTURE_NUMBER;
        pptr[0] = ng->number;
        break;
      }

      /* Remains only for duplicated names. */
      pptr[-1] = META_CAPTURE_NAME;
      pptr[0] = (uint32_t)(ng - groups);
      name = cg_sptr_view(ng->name, ng->length);

      while (++ng < end)
        if (ng->name == cg_sptr_single(name))
          count++;
      break;

    case META_CAPTURE_NUMBER:
      offset += META_DATA(*pptr);

      i = *(++pptr);
      if (i > cb->bracount)
      {
        *errorcodeptr = ERR15;
        cb->erroroffset = offset;
        return 0;
      }

      if (i > cb->top_backref)
        cb->top_backref = (uint16_t)i;
      break;

    default:
      PCRE2_ASSERT(size > 0);
      return size;
    }

    if (count > PCRE2_SIZE_MAX - size)
    {
      *errorcodeptr = ERR20;
      cb->erroroffset = 0;
      return 0;
    }

    size += count;
  }
}


/*******************************************************
*   Parse the arguments of scan substring operations   *
********************************************************/

/* This function parses the arguments of scan substring operations.

Arguments:
  pptr_start    points to the current parsed pattern pointer
  offset        argument starting offset in the pattern
  errorcodeptr  where to put an error code
  cb            the compile block
  lengthptr     NULL during the real compile phase
                points to length accumulator during pre-compile phase

Returns:        TRUE if OK, FALSE if not, error code set
*/

uint32_t *
PRIV(compile_parse_scan_substr_args)(uint32_t *pptr_single, int *errorcodeptr, compile_block *cb,
                                     PCRE2_SIZE *lengthptr)
{
  CG_LOCAL_U32_VIEW pptr = cg_parsed_view(pptr_single, cb);
  CG_LOCAL_NAMED_VIEW groups = cg_named_view(cb->named_groups, cb->names_found);
  CG_LOCAL_NAMED_VIEW end = groups + cb->names_found;
  CG_LOCAL_BYTE_VIEW captures;
  CG_LOCAL_BYTE_VIEW capture_ptr;
  CG_LOCAL_SPTR_VIEW name;
  CG_LOCAL_NAMED_VIEW ng;
  CG_LOCAL_VOID_SINGLE allocation;
  uint8_t bit;
  BOOL all_found;
  size_t size;

  PCRE2_ASSERT(*pptr == META_OFFSET);
  if (PRIV(compile_process_capture_list)(cg_u32_single(pptr - 1), 0, errorcodeptr, cb) == 0)
    return cg_null_u32();

  /* Align to bytes. Since the highest capture can
  be equal to bracount, +1 is added before the aligning. */
  size = (cb->bracount + 1 + 7) >> 3;
  allocation = cg_allocation(cb->cx->memctl.malloc(size, cb->cx->memctl.memory_data));
  if (allocation == NULL)
  {
    *errorcodeptr = ERR21;
    cb->erroroffset = 0;
    return cg_null_u32();
  }
  captures = cg_allocation_u8(allocation, size);

  memset(captures, 0, size);

  while (TRUE)
  {
    switch (META_CODE(*pptr))
    {
    case META_OFFSET:
      pptr++;
      SKIPOFFSET(pptr);
      continue;

    case META_CAPTURE_NAME:
      ng = groups + pptr[1];
      PCRE2_ASSERT((ng->hash_dup & NAMED_GROUP_IS_DUPNAME) != 0);
      pptr += 2;
      name = cg_sptr_view(ng->name, ng->length);

      all_found = TRUE;
      do
      {
        if (ng->name != cg_sptr_single(name))
          continue;

        capture_ptr = captures + (ng->number >> 3);
        PCRE2_ASSERT(capture_ptr < captures + size);
        bit = (uint8_t)(1 << (ng->number & 0x7));

        if ((*capture_ptr & bit) == 0)
        {
          *capture_ptr |= bit;
          all_found = FALSE;
        }
      } while (++ng < end);

      if (!all_found)
      {
        *lengthptr += 1 + 2 * IMM2_SIZE;
        continue;
      }

      pptr[-2] = META_CAPTURE_NUMBER;
      pptr[-1] = 0;
      continue;

    case META_CAPTURE_NUMBER:
      pptr += 2;

      capture_ptr = captures + (pptr[-1] >> 3);
      PCRE2_ASSERT(capture_ptr < captures + size);
      bit = (uint8_t)(1 << (pptr[-1] & 0x7));

      if ((*capture_ptr & bit) != 0)
      {
        pptr[-1] = 0;
        continue;
      }

      *capture_ptr |= bit;
      *lengthptr += 1 + IMM2_SIZE;
      continue;

    default:
      break;
    }

    break;
  }

  cb->cx->memctl.free(cg_free_ptr(allocation), cb->cx->memctl.memory_data);
  return cg_u32_single(pptr - 1);
}


/* Implement heapsort heapify algorithm. */

static void
do_heapify_u16(CG_LOCAL_U16_VIEW captures, size_t size, size_t i)
{
  size_t max;
  size_t left;
  size_t right;
  uint16_t tmp;

  while (TRUE)
  {
    max = i;
    left = (i << 1) + 1;
    right = left + 1;

    if (left < size && captures[left] > captures[max])
      max = left;
    if (right < size && captures[right] > captures[max])
      max = right;
    if (i == max)
      return;

    tmp = captures[i];
    captures[i] = captures[max];
    captures[max] = tmp;
    i = max;
  }
}


/*************************************************
*   Parse the arguments of recurse operations    *
*************************************************/

/* This function parses the arguments of recurse operations.

Arguments:
  pptr_start    the current parsed pattern pointer
  offset        argument starting offset in the pattern
  errorcodeptr  where to put an error code
  cb            the compile block
  lengthptr     NULL during the real compile phase
                points to length accumulator during pre-compile phase

Returns:        TRUE if OK, FALSE if not, error code set
*/

BOOL
PRIV(compile_parse_recurse_args)(uint32_t *pptr_start_single, PCRE2_SIZE offset, int *errorcodeptr,
                                 compile_block *cb)
{
  CG_LOCAL_U32_VIEW pptr_start = cg_parsed_view(pptr_start_single, cb);
  CG_LOCAL_U32_VIEW pptr = pptr_start;
  CG_LOCAL_NAMED_VIEW groups = cg_named_view(cb->named_groups, cb->names_found);
  CG_LOCAL_NAMED_VIEW end = groups + cb->names_found;
  CG_LOCAL_SPTR_VIEW name;
  CG_LOCAL_NAMED_VIEW ng;
  CG_LOCAL_RECURSE_SINGLE args;
  CG_LOCAL_BYTE_VIEW args_bytes;
  CG_LOCAL_U16_VIEW captures;
  CG_LOCAL_U16_VIEW captures_base;
  CG_LOCAL_U16_VIEW current;
  CG_LOCAL_U16_VIEW captures_end;
  size_t i, size;
  uint16_t tmp;

  /* Process all arguments, compute the required size. */

  size = PRIV(compile_process_capture_list)(cg_u32_single(pptr), offset, errorcodeptr, cb);
  if (size == 0)
    return FALSE;

  if (size > (PCRE2_SIZE_MAX - sizeof(recurse_arguments)) / sizeof(uint16_t))
  {
    *errorcodeptr = ERR20;
    cb->erroroffset = 0;
    return FALSE;
  }

  args = cg_recurse_allocation(cb->cx->memctl.malloc(sizeof(recurse_arguments) + size * sizeof(uint16_t),
                               cb->cx->memctl.memory_data));

  if (args == NULL)
  {
    *errorcodeptr = ERR21;
    cb->erroroffset = 0;
    return FALSE;
  }

  memset(&args->header.next, 0, sizeof(args->header.next));
#ifdef PCRE2_DEBUG
  args->header.type = CDATA_RECURSE_ARGS;
#endif
  args->size = size;

  /* Caching the pre-processed capture list. */
  if (cb->last_data != NULL)
    cb->last_data->next = &args->header;
  else
    cb->first_data = &args->header;

  cb->last_data = &args->header;

  /* Create the capture list size. */

  args_bytes = cg_recurse_bytes(args, sizeof(recurse_arguments) + size * sizeof(uint16_t));
  captures_base = cg_u16_at(args_bytes, sizeof(recurse_arguments), size);
  captures = captures_base;

  while (TRUE)
  {
    ++pptr;

    switch (META_CODE(*pptr))
    {
    case META_OFFSET:
      SKIPOFFSET(pptr);
      continue;

    case META_CAPTURE_NAME:
      ++pptr;
      ng = groups + *pptr;
      PCRE2_ASSERT((ng->hash_dup & NAMED_GROUP_IS_DUPNAME) != 0);
      *captures++ = (uint16_t)(ng->number);

      name = cg_sptr_view(ng->name, ng->length);

      while (++ng < end)
        if (ng->name == cg_sptr_single(name))
          *captures++ = (uint16_t)(ng->number);
      continue;

    case META_CAPTURE_NUMBER:
      *captures++ = *(++pptr);
      continue;

    default:
      break;
    }

    break;
  }

  PCRE2_ASSERT(size == (size_t)(captures - captures_base));
  args->skip_size = (size_t)(pptr - pptr_start) - 1;

  if (size == 1)
    return TRUE;

  /* Sort captures. */

  captures = captures_base;
  i = (size >> 1) - 1;
  while (TRUE)
  {
    do_heapify_u16(captures, size, i);
    if (i == 0)
      break;
    i--;
  }

  for (i = size - 1; i > 0; i--)
  {
    tmp = captures[0];
    captures[0] = captures[i];
    captures[i] = tmp;

    do_heapify_u16(captures, i, 0);
  }

  /* Remove duplicates. */

  captures_end = captures + size;
  tmp = *captures++;
  current = captures;

  while (current < captures_end)
  {
    if (*current != tmp)
    {
      tmp = *current;
      *captures++ = tmp;
    }

    current++;
  }

  args->size = (size_t)(captures - captures_base);
  return TRUE;
}

/* End of pcre2_compile_cgroup.c */
