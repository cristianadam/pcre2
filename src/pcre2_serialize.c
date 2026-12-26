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


/* This module contains functions for serializing and deserializing
a sequence of compiled codes. */


#include "pcre2_internal.h"

/* Serialized streams are byte arrays whose allocation extent is known at the
allocation/copy boundary.  Keep the raw cursors in small conversion helpers;
the rest of this file uses checked, bounded views. */
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
#  define SERIALIZE_NULLABLE _Nullable
typedef const pcre2_code * SERIALIZE_NULLABLE *SERIALIZE_CODE_ARRAY_VIEW __bidi_indexable;
typedef pcre2_code * SERIALIZE_NULLABLE *SERIALIZE_CODE_MUTABLE_ARRAY_VIEW __bidi_indexable;
typedef uint8_t *SERIALIZE_U8_VIEW __bidi_indexable;
typedef const uint8_t *SERIALIZE_CONST_U8_VIEW __bidi_indexable;
typedef const uint8_t * SERIALIZE_NULLABLE SERIALIZE_CONST_U8_NULL_VIEW __bidi_indexable;
typedef uint8_t *SERIALIZE_U8_RAW __unsafe_indexable;
typedef const uint8_t *SERIALIZE_CONST_U8_RAW __unsafe_indexable;
typedef void *SERIALIZE_VOID_SINGLE __single;
typedef pcre2_memctl *SERIALIZE_MEMCTL_SINGLE __single;
#  define SERIALIZE_UNSAFE __unsafe
#else
#  define SERIALIZE_NULLABLE
typedef const pcre2_code **SERIALIZE_CODE_ARRAY_VIEW;
typedef pcre2_code **SERIALIZE_CODE_MUTABLE_ARRAY_VIEW;
typedef uint8_t *SERIALIZE_U8_VIEW;
typedef const uint8_t *SERIALIZE_CONST_U8_VIEW;
typedef const uint8_t *SERIALIZE_CONST_U8_NULL_VIEW;
typedef uint8_t *SERIALIZE_U8_RAW;
typedef const uint8_t *SERIALIZE_CONST_U8_RAW;
typedef void *SERIALIZE_VOID_SINGLE;
typedef pcre2_memctl *SERIALIZE_MEMCTL_SINGLE;
#  define SERIALIZE_UNSAFE
#  define SERIALIZE_NULLABLE
#endif

SERIALIZE_UNSAFE static SERIALIZE_CODE_ARRAY_VIEW
serialize_code_array_view(const pcre2_code **codes, int32_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(const pcre2_code **, codes,
                                       (size_t)count * sizeof(*codes));
#else
  (void)count;
  return codes;
#endif
}

SERIALIZE_UNSAFE static SERIALIZE_CODE_MUTABLE_ARRAY_VIEW
serialize_code_mutable_array_view(pcre2_code **codes, int32_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(pcre2_code **, codes,
                                       (size_t)count * sizeof(*codes));
#else
  (void)count;
  return codes;
#endif
}

SERIALIZE_UNSAFE static SERIALIZE_U8_VIEW
serialize_u8_view(SERIALIZE_VOID_SINGLE p, size_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_bidi_indexable(uint8_t *, p, count);
#else
  (void)count;
  return p;
#endif
}

SERIALIZE_UNSAFE static SERIALIZE_CONST_U8_VIEW
serialize_const_u8_view_at(const uint8_t *p, size_t offset, size_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  SERIALIZE_CONST_U8_RAW q = (SERIALIZE_CONST_U8_RAW)p;
  q += offset;
  return __unsafe_forge_bidi_indexable(const uint8_t *, q, count);
#else
  (void)count;
  return p + offset;
#endif
}

SERIALIZE_UNSAFE static SERIALIZE_CONST_U8_VIEW
serialize_code_bytes_view(const pcre2_code *code, size_t offset, size_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  SERIALIZE_CONST_U8_RAW q = (SERIALIZE_CONST_U8_RAW)code;
  q += offset;
  return __unsafe_forge_bidi_indexable(const uint8_t *, q, count);
#else
  (void)count;
  return (const uint8_t *)code + offset;
#endif
}

SERIALIZE_UNSAFE static SERIALIZE_U8_VIEW
serialize_code_bytes_view_mutable(pcre2_code *code, size_t offset, size_t count)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  SERIALIZE_U8_RAW q = (SERIALIZE_U8_RAW)code;
  q += offset;
  return __unsafe_forge_bidi_indexable(uint8_t *, q, count);
#else
  (void)count;
  return (uint8_t *)code + offset;
#endif
}

SERIALIZE_UNSAFE static uint8_t *
serialize_u8_single(SERIALIZE_U8_VIEW p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(uint8_t *, p);
#else
  return p;
#endif
}

SERIALIZE_UNSAFE static pcre2_real_code *
serialize_code_from_void(void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_real_code *, p);
#else
  return p;
#endif
}

SERIALIZE_UNSAFE static SERIALIZE_MEMCTL_SINGLE
serialize_memctl_from_context(const pcre2_general_context *context)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_memctl *, context);
#else
  return (pcre2_memctl *)context;
#endif
}

SERIALIZE_UNSAFE static void
serialize_set_bytes(uint8_t **output, uint8_t * SERIALIZE_NULLABLE p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  *output = p;
#else
  *output = p;
#endif
}

SERIALIZE_UNSAFE static void
serialize_clear_executable_jit(pcre2_real_code *code)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  code->executable_jit = NULL;
#else
  code->executable_jit = NULL;
#endif
}

SERIALIZE_UNSAFE static void
serialize_free_before(const uint8_t *bytes)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  SERIALIZE_CONST_U8_RAW q = (SERIALIZE_CONST_U8_RAW)bytes;
  pcre2_memctl *memctl = __unsafe_forge_single(pcre2_memctl *, q - sizeof(pcre2_memctl));
  memctl->free(memctl, memctl->memory_data);
#else
  pcre2_memctl *memctl = (pcre2_memctl *)(bytes - sizeof(pcre2_memctl));
  memctl->free(memctl, memctl->memory_data);
#endif
}

SERIALIZE_UNSAFE static void *
serialize_code_void(const pcre2_code * SERIALIZE_NULLABLE code)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(void *, code);
#else
  return (void *)code;
#endif
}



/* Magic number to provide a small check against being handed junk. */

#define SERIALIZED_DATA_MAGIC 0x50523253u

/* Deserialization is limited to the current PCRE version and
character width. */

#define SERIALIZED_DATA_VERSION ((PCRE2_MAJOR) | ((PCRE2_MINOR) << 16))

#define SERIALIZED_DATA_CONFIG \
  (sizeof(PCRE2_UCHAR) | ((sizeof(void *)) << 8) | ((sizeof(PCRE2_SIZE)) << 16))



/*************************************************
*           Serialize compiled patterns          *
*************************************************/

PCRE2_EXP_DEFN int32_t PCRE2_CALL_CONVENTION
pcre2_serialize_encode(const pcre2_code **codes, int32_t number_of_codes,
                       uint8_t **serialized_bytes, PCRE2_SIZE *serialized_size,
                       pcre2_general_context *gcontext)
{
  const pcre2_memctl *memctl =
      (gcontext != NULL) ? &gcontext->memctl : &PRIV(default_compile_context).memctl;

  if (serialized_bytes != NULL)
    serialize_set_bytes(serialized_bytes, NULL);

  if (serialized_size != NULL)
    *serialized_size = 0;

  if (codes == NULL || serialized_bytes == NULL || serialized_size == NULL)
    return PCRE2_ERROR_NULL;

  if (number_of_codes <= 0)
    return PCRE2_ERROR_BADDATA;

  SERIALIZE_CODE_ARRAY_VIEW code_array = serialize_code_array_view(codes, number_of_codes);

  /* Compute total size. */
  PCRE2_SIZE total_size = sizeof(pcre2_serialized_data) + TABLES_LENGTH;
  SERIALIZE_CONST_U8_NULL_VIEW tables = NULL;

  for (int32_t i = 0; i < number_of_codes; i++)
  {
    if (code_array[i] == NULL)
      return PCRE2_ERROR_NULL;
    const pcre2_code *re = code_array[i];
    if (re == NULL)
      return PCRE2_ERROR_NULL;
    if (re->magic_number != MAGIC_NUMBER)
      return PCRE2_ERROR_BADMAGIC;
    if (tables == NULL)
      tables = serialize_const_u8_view_at(re->tables, 0, TABLES_LENGTH);
    else if (tables != re->tables)
      return PCRE2_ERROR_MIXEDTABLES;
    if (PCRE2_SIZE_MAX - re->blocksize < total_size)
      return PCRE2_ERROR_NOMEMORY;
    total_size += re->blocksize;
  }

  /* Initialize the byte stream. */
  if (PCRE2_SIZE_MAX - sizeof(pcre2_memctl) < total_size)
    return PCRE2_ERROR_NOMEMORY;

  SERIALIZE_VOID_SINGLE allocation =
      memctl->malloc(total_size + sizeof(pcre2_memctl), memctl->memory_data);
  if (allocation == NULL)
    return PCRE2_ERROR_NOMEMORY;

  SERIALIZE_U8_VIEW allocation_bytes =
      serialize_u8_view(allocation, total_size + sizeof(pcre2_memctl));
  SERIALIZE_U8_VIEW bytes = allocation_bytes;

  /* The controller is stored as a hidden parameter. */
  memcpy(bytes, memctl, sizeof(pcre2_memctl));
  bytes += sizeof(pcre2_memctl);

  pcre2_serialized_data data;
  data.magic = SERIALIZED_DATA_MAGIC;
  data.version = SERIALIZED_DATA_VERSION;
  data.config = SERIALIZED_DATA_CONFIG;
  data.number_of_codes = number_of_codes;
  memcpy(bytes, &data, sizeof(data));

  /* Copy all compiled code data. */
  SERIALIZE_U8_VIEW dst_bytes = bytes + sizeof(data);
  if (tables == NULL)
    return PCRE2_ERROR_NULL;
  memcpy(dst_bytes, tables, TABLES_LENGTH);
  dst_bytes += TABLES_LENGTH;

  for (int32_t i = 0; i < number_of_codes; i++)
  {
    const pcre2_code *re = code_array[i];
    if (re == NULL)
      return PCRE2_ERROR_NULL;
    SERIALIZE_CONST_U8_VIEW re_bytes =
        serialize_code_bytes_view(re, 0, re->blocksize);
    (void)memcpy(dst_bytes, re_bytes, re->blocksize);

    /* Certain fields in the compiled code block are re-set during
    deserialization. In order to ensure that the serialized data stream is always
    the same for the same pattern, set them to zero here. We can't assume the
    copy of the pattern is correctly aligned for accessing the fields as part of
    a structure. Note the use of sizeof(void *) in the second of these, to
    specify the size of a pointer. If sizeof(uint8_t *) is used (tables is a
    pointer to uint8_t), gcc gives a warning because the first argument is also a
    pointer to uint8_t. Casting the first argument to (void *) can stop this, but
    it didn't stop Coverity giving the same complaint. */

    (void)memset(dst_bytes + offsetof(pcre2_real_code, memctl), 0, sizeof(pcre2_memctl));
    (void)memset(dst_bytes + offsetof(pcre2_real_code, tables), 0, sizeof(void *));
    (void)memset(dst_bytes + offsetof(pcre2_real_code, executable_jit), 0, sizeof(void *));

    dst_bytes += re->blocksize;
  }

  serialize_set_bytes(serialized_bytes, serialize_u8_single(bytes));
  *serialized_size = total_size;
  return number_of_codes;
}


/*************************************************
*          Deserialize compiled patterns         *
*************************************************/

PCRE2_EXP_DEFN int32_t PCRE2_CALL_CONVENTION
pcre2_serialize_decode(pcre2_code **codes, int32_t number_of_codes, const uint8_t *bytes,
                       pcre2_general_context *gcontext)
{
  const pcre2_memctl *memctl =
      (gcontext != NULL) ? &gcontext->memctl : &PRIV(default_compile_context).memctl;

  /* Sanity checks. */

  if (bytes == NULL || codes == NULL)
    return PCRE2_ERROR_NULL;
  if (number_of_codes <= 0)
    return PCRE2_ERROR_BADDATA;
  SERIALIZE_CODE_MUTABLE_ARRAY_VIEW code_array =
      serialize_code_mutable_array_view(codes, number_of_codes);
  pcre2_serialized_data data;
  SERIALIZE_CONST_U8_VIEW header = serialize_const_u8_view_at(bytes, 0, sizeof(data));
  memcpy(&data, header, sizeof(data));
  if (data.number_of_codes <= 0)
    return PCRE2_ERROR_BADSERIALIZEDDATA;
  if (data.magic != SERIALIZED_DATA_MAGIC)
    return PCRE2_ERROR_BADMAGIC;
  if (data.version != SERIALIZED_DATA_VERSION)
    return PCRE2_ERROR_BADMODE;
  if (data.config != SERIALIZED_DATA_CONFIG)
    return PCRE2_ERROR_BADMODE;

  if (number_of_codes > data.number_of_codes)
    number_of_codes = data.number_of_codes;

  size_t src_offset = sizeof(pcre2_serialized_data);

  /* Decode tables. The reference count for the tables is stored immediately
  following them. */

  SERIALIZE_VOID_SINGLE tables_allocation =
      memctl->malloc(TABLES_LENGTH + sizeof(PCRE2_SIZE), memctl->memory_data);
  if (tables_allocation == NULL)
    return PCRE2_ERROR_NOMEMORY;

  SERIALIZE_U8_VIEW tables =
      serialize_u8_view(tables_allocation, TABLES_LENGTH + sizeof(PCRE2_SIZE));
  SERIALIZE_CONST_U8_VIEW src_tables =
      serialize_const_u8_view_at(bytes, src_offset, TABLES_LENGTH);
  memcpy(tables, src_tables, TABLES_LENGTH);
  PCRE2_SIZE table_refcount = number_of_codes;
  memcpy(tables + TABLES_LENGTH, &table_refcount, sizeof(table_refcount));
  src_offset += TABLES_LENGTH;

  /* Decode the byte stream. We must not try to read the size from the compiled
  code block in the stream, because it might be unaligned, which causes errors on
  hardware such as Sparc-64 that doesn't like unaligned memory accesses. The type
  of the blocksize field is given its own name to ensure that it is the same here
  as in the block. */

  pcre2_real_code *dst_re = NULL;
  int32_t i;
  int32_t error;
  for (i = 0; i < number_of_codes; i++)
  {
    CODE_BLOCKSIZE_TYPE blocksize;
    SERIALIZE_CONST_U8_VIEW blocksize_bytes = serialize_const_u8_view_at(
        bytes, src_offset + offsetof(pcre2_real_code, blocksize), sizeof(blocksize));
    memcpy(&blocksize, blocksize_bytes, sizeof(blocksize));
    if (blocksize <= sizeof(pcre2_real_code))
    {
      error = PCRE2_ERROR_BADSERIALIZEDDATA;
      goto cleanup;
    }

    /* The allocator provided by gcontext replaces the original one. */

    SERIALIZE_VOID_SINGLE code_allocation =
        PRIV(memctl_malloc)(blocksize, serialize_memctl_from_context(gcontext));
    dst_re = serialize_code_from_void(code_allocation);
    if (dst_re == NULL)
    {
      error = PCRE2_ERROR_NOMEMORY;
      goto cleanup;
    }

    /* The new allocator must be preserved. */

    SERIALIZE_U8_VIEW dst_bytes = serialize_code_bytes_view_mutable(
        dst_re, sizeof(pcre2_memctl), blocksize - sizeof(pcre2_memctl));
    SERIALIZE_CONST_U8_VIEW src_bytes = serialize_const_u8_view_at(
        bytes, src_offset + sizeof(pcre2_memctl), blocksize - sizeof(pcre2_memctl));
    memcpy(dst_bytes, src_bytes, blocksize - sizeof(pcre2_memctl));
    if (dst_re->magic_number != MAGIC_NUMBER ||
        dst_re->name_entry_size > MAX_NAME_SIZE + IMM2_SIZE + 1 ||
        dst_re->name_count > MAX_NAME_COUNT)
    {
      error = PCRE2_ERROR_BADSERIALIZEDDATA;
      goto cleanup;
    }

    /* At the moment only one table is supported. */

    dst_re->tables = serialize_u8_single(tables);
    serialize_clear_executable_jit(dst_re);
    dst_re->flags |= PCRE2_DEREF_TABLES;

    code_array[i] = dst_re;
    dst_re = NULL;
    src_offset += blocksize;
  }

  return number_of_codes;

cleanup:
  if (dst_re != NULL)
    memctl->free(serialize_code_void(dst_re), memctl->memory_data);
  memctl->free(serialize_u8_single(tables), memctl->memory_data);
  for (int32_t j = 0; j < i; j++)
  {
    if (code_array[j] != NULL)
      memctl->free(serialize_code_void(code_array[j]), memctl->memory_data);
    code_array[j] = NULL;
  }

  return error;
}


/*************************************************
*    Get the number of serialized patterns       *
*************************************************/

PCRE2_EXP_DEFN int32_t PCRE2_CALL_CONVENTION
pcre2_serialize_get_number_of_codes(const uint8_t *bytes)
{
  if (bytes == NULL)
    return PCRE2_ERROR_NULL;
  pcre2_serialized_data data;
  SERIALIZE_CONST_U8_VIEW header = serialize_const_u8_view_at(bytes, 0, sizeof(data));
  memcpy(&data, header, sizeof(data));
  if (data.number_of_codes <= 0)
    return PCRE2_ERROR_BADSERIALIZEDDATA;
  if (data.magic != SERIALIZED_DATA_MAGIC)
    return PCRE2_ERROR_BADMAGIC;
  if (data.version != SERIALIZED_DATA_VERSION)
    return PCRE2_ERROR_BADMODE;
  if (data.config != SERIALIZED_DATA_CONFIG)
    return PCRE2_ERROR_BADMODE;

  return data.number_of_codes;
}


/*************************************************
*            Free the allocated stream           *
*************************************************/

PCRE2_EXP_DEFN void PCRE2_CALL_CONVENTION
pcre2_serialize_free(uint8_t *bytes)
{
  if (bytes != NULL)
    serialize_free_before(bytes);
}

/* End of pcre2_serialize.c */
