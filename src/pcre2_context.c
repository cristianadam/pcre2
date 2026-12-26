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

/* Complete the array declaration locally so its address is a constant
 * initializer without changing the shared internal header. */
extern const uint8_t PRIV(default_tables)[TABLES_LENGTH];

#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
typedef void *PCRE2_LOCAL_VOID_SINGLE __single;
typedef pcre2_memctl *PCRE2_LOCAL_MEMCTL_SINGLE __single;
typedef pcre2_general_context *PCRE2_LOCAL_GENERAL_SINGLE __single;
typedef pcre2_compile_context *PCRE2_LOCAL_COMPILE_SINGLE __single;
typedef pcre2_match_context *PCRE2_LOCAL_MATCH_SINGLE __single;
typedef pcre2_convert_context *PCRE2_LOCAL_CONVERT_SINGLE __single;
#define PCRE2_LOCAL_UNSAFE __unsafe
#else
typedef void *PCRE2_LOCAL_VOID_SINGLE;
typedef pcre2_memctl *PCRE2_LOCAL_MEMCTL_SINGLE;
typedef pcre2_general_context *PCRE2_LOCAL_GENERAL_SINGLE;
typedef pcre2_compile_context *PCRE2_LOCAL_COMPILE_SINGLE;
typedef pcre2_match_context *PCRE2_LOCAL_MATCH_SINGLE;
typedef pcre2_convert_context *PCRE2_LOCAL_CONVERT_SINGLE;
#define PCRE2_LOCAL_UNSAFE
#endif

/* The public context declarations predate nullable annotations.  These tiny
 * adapters keep the allocator ABI intact without annotating whole functions. */
PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_VOID_SINGLE
context_null_void(void)
{
  return NULL;
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_GENERAL_SINGLE
context_null_general(void)
{
  return NULL;
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_COMPILE_SINGLE
context_null_compile(void)
{
  return NULL;
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_MATCH_SINGLE
context_null_match(void)
{
  return NULL;
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_CONVERT_SINGLE
context_null_convert(void)
{
  return NULL;
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_MEMCTL_SINGLE
forge_memctl_pointer(const void *PCRE2_NULLABLE p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_memctl *, p);
#else
  return (PCRE2_LOCAL_MEMCTL_SINGLE)p;
#endif
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_GENERAL_SINGLE
forge_general_allocation(void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_general_context *, p);
#else
  return (PCRE2_LOCAL_GENERAL_SINGLE)p;
#endif
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_COMPILE_SINGLE
forge_compile_allocation(void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_compile_context *, p);
#else
  return (PCRE2_LOCAL_COMPILE_SINGLE)p;
#endif
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_MATCH_SINGLE
forge_match_allocation(void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_match_context *, p);
#else
  return (PCRE2_LOCAL_MATCH_SINGLE)p;
#endif
}

PCRE2_LOCAL_UNSAFE static PCRE2_LOCAL_CONVERT_SINGLE
forge_convert_allocation(void *p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(pcre2_convert_context *, p);
#else
  return (PCRE2_LOCAL_CONVERT_SINGLE)p;
#endif
}

PCRE2_LOCAL_UNSAFE static void *
forge_free_pointer(const void *PCRE2_NULLABLE p)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  return __unsafe_forge_single(void *, p);
#else
  return (void *)p;
#endif
}



/*************************************************
*          Default malloc/free functions         *
*************************************************/

/* Ignore the "user data" argument in each case. */

static void *
default_malloc(size_t size, void *PCRE2_NULLABLE data)
{
  (void)data;
  PCRE2_LOCAL_VOID_SINGLE yield = malloc(size);
  if (yield == NULL)
    return context_null_void();
  return yield;
}


static void
default_free(void *block, void *PCRE2_NULLABLE data)
{
  (void)data;
  free(block);
}



/*************************************************
*        Get a block and save memory control     *
*************************************************/

/* This internal function is called to get a block of memory in which the
memory control data is to be stored at the start for future use.

Arguments:
  size        amount of memory required
  memctl      pointer to a memctl block or NULL

Returns:      pointer to memory or NULL on failure
*/

extern void *
PRIV(memctl_malloc)(size_t size, pcre2_memctl *memctl)
{
  PCRE2_LOCAL_VOID_SINGLE yield =
      (memctl == NULL) ? malloc(size) : memctl->malloc(size, memctl->memory_data);
  if (yield == NULL)
    return context_null_void();

  PCRE2_LOCAL_MEMCTL_SINGLE newmemctl = forge_memctl_pointer(yield);
  if (memctl == NULL)
  {
    newmemctl->malloc = default_malloc;
    newmemctl->free = default_free;
    memset(&newmemctl->memory_data, 0, sizeof(newmemctl->memory_data));
  }
  else
  {
    *newmemctl = *memctl;
  }

  return yield;
}



/*************************************************
*          Create and initialize contexts        *
*************************************************/

/* Specialized contexts copy static default templates, replacing the memory
management functions when a general context is supplied. */

PCRE2_EXP_DEFN pcre2_general_context *PCRE2_CALL_CONVENTION
pcre2_general_context_create(void *(*PCRE2_NULLABLE private_malloc)(size_t size, void *PCRE2_NULLABLE memory_data),
                             void (*PCRE2_NULLABLE private_free)(void *ptr, void *PCRE2_NULLABLE memory_data), void *PCRE2_NULLABLE memory_data)
{
  void *(*malloc_fn)(size_t, void *PCRE2_NULLABLE);
  void (*free_fn)(void *, void *PCRE2_NULLABLE);

  if (private_malloc == NULL)
    malloc_fn = default_malloc;
  else
    malloc_fn = private_malloc;
  if (private_free == NULL)
    free_fn = default_free;
  else
    free_fn = private_free;

  PCRE2_LOCAL_VOID_SINGLE allocation =
      malloc_fn(sizeof(pcre2_real_general_context), memory_data);
  if (allocation == NULL)
    return context_null_general();

  PCRE2_LOCAL_GENERAL_SINGLE gcontext = forge_general_allocation(allocation);

  gcontext->memctl.malloc = malloc_fn;
  gcontext->memctl.free = free_fn;
  gcontext->memctl.memory_data = memory_data;
  return gcontext;
}


/* A default compile context is set up to save having to initialize at run time
when no context is supplied to the compile function. */

pcre2_compile_context PRIV(default_compile_context) = {
  .memctl = { default_malloc, default_free }, // Default memory handling
  .tables = PRIV(default_tables),             // Character tables
  .max_pattern_length = PCRE2_UNSET,          // Max pattern length
  .max_pattern_compiled_length = PCRE2_UNSET, // Max pattern compiled length
  .bsr_convention = BSR_DEFAULT,              // Backslash R default
  .newline_convention = NEWLINE_DEFAULT,      // Newline convention
  .parens_nest_limit = PARENS_NEST_LIMIT,     // As it says
  .extra_options = 0,                         // Extra options
  .max_varlookbehind = MAX_VARLOOKBEHIND,     // As it says
  .optimization_flags = PCRE2_OPTIMIZATION_ALL, // All optimizations enabled
};

/* The create function copies the default into the new memory, but must
override the default memory handling functions if a gcontext was provided. */

PCRE2_EXP_DEFN pcre2_compile_context *PCRE2_CALL_CONVENTION
pcre2_compile_context_create(pcre2_general_context *gcontext)
{
  PCRE2_LOCAL_VOID_SINGLE allocation =
      PRIV(memctl_malloc)(sizeof(pcre2_real_compile_context), forge_memctl_pointer(gcontext));
  if (allocation == NULL)
    return context_null_compile();

  PCRE2_LOCAL_COMPILE_SINGLE ccontext = forge_compile_allocation(allocation);

  *ccontext = PRIV(default_compile_context);
  if (gcontext != NULL)
    ccontext->memctl = gcontext->memctl;
  return ccontext;
}


/* A default match context is set up to save having to initialize at run time
when no context is supplied to a match function. */

pcre2_match_context PRIV(default_match_context) = {
  .memctl = { default_malloc, default_free },
  .offset_limit = PCRE2_UNSET,
  .heap_limit = HEAP_LIMIT,
  .match_limit = MATCH_LIMIT,
  .depth_limit = MATCH_LIMIT_DEPTH,
};

/* The create function copies the default into the new memory, but must
override the default memory handling functions if a gcontext was provided. */

PCRE2_EXP_DEFN pcre2_match_context *PCRE2_CALL_CONVENTION
pcre2_match_context_create(pcre2_general_context *gcontext)
{
  PCRE2_LOCAL_VOID_SINGLE allocation =
      PRIV(memctl_malloc)(sizeof(pcre2_real_match_context), forge_memctl_pointer(gcontext));
  if (allocation == NULL)
    return context_null_match();

  PCRE2_LOCAL_MATCH_SINGLE mcontext = forge_match_allocation(allocation);

  *mcontext = PRIV(default_match_context);
  if (gcontext != NULL)
    mcontext->memctl = gcontext->memctl;
  return mcontext;
}


/* A default convert context is set up to save having to initialize at run time
when no context is supplied to the convert function. */

pcre2_convert_context PRIV(default_convert_context) = {
  .memctl = { default_malloc, default_free }, // Default memory handling
#ifdef _WIN32
  .glob_separator = CHAR_BACKSLASH,    // Default path separator
  .glob_escape = CHAR_GRAVE_ACCENT, // Default escape character
#else                /* Not Windows */
  .glob_separator = CHAR_SLASH,     // Default path separator
  .glob_escape = CHAR_BACKSLASH, // Default escape character
#endif
};

/* The create function copies the default into the new memory, but must
override the default memory handling functions if a gcontext was provided. */

PCRE2_EXP_DEFN pcre2_convert_context *PCRE2_CALL_CONVENTION
pcre2_convert_context_create(pcre2_general_context *gcontext)
{
  PCRE2_LOCAL_VOID_SINGLE allocation =
      PRIV(memctl_malloc)(sizeof(pcre2_real_convert_context), forge_memctl_pointer(gcontext));
  if (allocation == NULL)
    return context_null_convert();

  PCRE2_LOCAL_CONVERT_SINGLE ccontext = forge_convert_allocation(allocation);

  *ccontext = PRIV(default_convert_context);
  if (gcontext != NULL)
    ccontext->memctl = gcontext->memctl;
  return ccontext;
}


/*************************************************
*              Context copy functions            *
*************************************************/

PCRE2_EXP_DEFN pcre2_general_context *PCRE2_CALL_CONVENTION
pcre2_general_context_copy(pcre2_general_context *gcontext)
{
  if (gcontext == NULL)
    return context_null_general();

  PCRE2_LOCAL_VOID_SINGLE allocation =
      gcontext->memctl.malloc(sizeof(pcre2_real_general_context), gcontext->memctl.memory_data);
  if (allocation == NULL)
    return context_null_general();

  PCRE2_LOCAL_GENERAL_SINGLE newcontext = forge_general_allocation(allocation);

  memcpy(newcontext, gcontext, sizeof(pcre2_real_general_context));
  return newcontext;
}


PCRE2_EXP_DEFN pcre2_compile_context *PCRE2_CALL_CONVENTION
pcre2_compile_context_copy(pcre2_compile_context *ccontext)
{
  if (ccontext == NULL)
    return context_null_compile();

  PCRE2_LOCAL_VOID_SINGLE allocation =
      ccontext->memctl.malloc(sizeof(pcre2_real_compile_context), ccontext->memctl.memory_data);
  if (allocation == NULL)
    return context_null_compile();

  PCRE2_LOCAL_COMPILE_SINGLE newcontext = forge_compile_allocation(allocation);

  memcpy(newcontext, ccontext, sizeof(pcre2_real_compile_context));
  return newcontext;
}


PCRE2_EXP_DEFN pcre2_match_context *PCRE2_CALL_CONVENTION
pcre2_match_context_copy(pcre2_match_context *mcontext)
{
  if (mcontext == NULL)
    return context_null_match();

  PCRE2_LOCAL_VOID_SINGLE allocation =
      mcontext->memctl.malloc(sizeof(pcre2_real_match_context), mcontext->memctl.memory_data);
  if (allocation == NULL)
    return context_null_match();

  PCRE2_LOCAL_MATCH_SINGLE newcontext = forge_match_allocation(allocation);

  memcpy(newcontext, mcontext, sizeof(pcre2_real_match_context));
  return newcontext;
}


PCRE2_EXP_DEFN pcre2_convert_context *PCRE2_CALL_CONVENTION
pcre2_convert_context_copy(pcre2_convert_context *ccontext)
{
  if (ccontext == NULL)
    return context_null_convert();

  PCRE2_LOCAL_VOID_SINGLE allocation =
      ccontext->memctl.malloc(sizeof(pcre2_real_convert_context), ccontext->memctl.memory_data);
  if (allocation == NULL)
    return context_null_convert();

  PCRE2_LOCAL_CONVERT_SINGLE newcontext = forge_convert_allocation(allocation);

  memcpy(newcontext, ccontext, sizeof(pcre2_real_convert_context));
  return newcontext;
}


/*************************************************
*              Context free functions            *
*************************************************/

PCRE2_EXP_DEFN void PCRE2_CALL_CONVENTION
pcre2_general_context_free(pcre2_general_context *gcontext)
{
  if (gcontext != NULL)
    gcontext->memctl.free(forge_free_pointer(gcontext), gcontext->memctl.memory_data);
}


PCRE2_EXP_DEFN void PCRE2_CALL_CONVENTION
pcre2_compile_context_free(pcre2_compile_context *ccontext)
{
  if (ccontext != NULL)
    ccontext->memctl.free(forge_free_pointer(ccontext), ccontext->memctl.memory_data);
}


PCRE2_EXP_DEFN void PCRE2_CALL_CONVENTION
pcre2_match_context_free(pcre2_match_context *mcontext)
{
  if (mcontext != NULL)
    mcontext->memctl.free(forge_free_pointer(mcontext), mcontext->memctl.memory_data);
}


PCRE2_EXP_DEFN void PCRE2_CALL_CONVENTION
pcre2_convert_context_free(pcre2_convert_context *ccontext)
{
  if (ccontext != NULL)
    ccontext->memctl.free(forge_free_pointer(ccontext), ccontext->memctl.memory_data);
}


/*************************************************
*             Set values in contexts             *
*************************************************/

/* Setters and getters require a non-NULL context and return 0 for success.
Functions that validate their data return PCRE2_ERROR_BADDATA, or
PCRE2_ERROR_BADOPTION in the case of pcre2_set_optimize(). Only some of the
functions are able to test the validity of the data. */


/* ------------ Compile context ------------ */

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_character_tables(pcre2_compile_context *ccontext, const uint8_t *tables)
{
  PCRE2_ASSERT(ccontext != NULL);
  ccontext->tables = tables;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_bsr(pcre2_compile_context *ccontext, uint32_t value)
{
  PCRE2_ASSERT(ccontext != NULL);
  switch (value)
  {
  case PCRE2_BSR_ANYCRLF:
  case PCRE2_BSR_UNICODE:
    ccontext->bsr_convention = value;
    return 0;

  default:
    return PCRE2_ERROR_BADDATA;
  }
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_get_bsr(pcre2_compile_context *ccontext, uint32_t *value)
{
  PCRE2_ASSERT(ccontext != NULL);
  PCRE2_ASSERT(value != NULL);
  *value = ccontext->bsr_convention;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_get_max_pattern_length(pcre2_compile_context *ccontext, PCRE2_SIZE *length)
{
  PCRE2_ASSERT(ccontext != NULL);
  PCRE2_ASSERT(length != NULL);
  *length = ccontext->max_pattern_length;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_max_pattern_length(pcre2_compile_context *ccontext, PCRE2_SIZE length)
{
  PCRE2_ASSERT(ccontext != NULL);
  ccontext->max_pattern_length = length;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_max_pattern_compiled_length(pcre2_compile_context *ccontext, PCRE2_SIZE length)
{
  PCRE2_ASSERT(ccontext != NULL);
  ccontext->max_pattern_compiled_length = length;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_newline(pcre2_compile_context *ccontext, uint32_t newline)
{
  PCRE2_ASSERT(ccontext != NULL);
  switch (newline)
  {
  case PCRE2_NEWLINE_CR:
  case PCRE2_NEWLINE_LF:
  case PCRE2_NEWLINE_CRLF:
  case PCRE2_NEWLINE_ANY:
  case PCRE2_NEWLINE_ANYCRLF:
  case PCRE2_NEWLINE_NUL:
    ccontext->newline_convention = newline;
    return 0;

  default:
    return PCRE2_ERROR_BADDATA;
  }
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_get_newline(pcre2_compile_context *ccontext, uint32_t *newline)
{
  PCRE2_ASSERT(ccontext != NULL);
  PCRE2_ASSERT(newline != NULL);
  *newline = ccontext->newline_convention;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_max_varlookbehind(pcre2_compile_context *ccontext, uint32_t limit)
{
  PCRE2_ASSERT(ccontext != NULL);
  ccontext->max_varlookbehind = limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_get_parens_nest_limit(pcre2_compile_context *ccontext, uint32_t *limit)
{
  PCRE2_ASSERT(ccontext != NULL);
  PCRE2_ASSERT(limit != NULL);
  *limit = ccontext->parens_nest_limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_parens_nest_limit(pcre2_compile_context *ccontext, uint32_t limit)
{
  PCRE2_ASSERT(ccontext != NULL);
  ccontext->parens_nest_limit = limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_compile_extra_options(pcre2_compile_context *ccontext, uint32_t options)
{
  PCRE2_ASSERT(ccontext != NULL);
  ccontext->extra_options = options;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_compile_recursion_guard(pcre2_compile_context *ccontext,
                                  int (*PCRE2_NULLABLE guard)(uint32_t depth, void *PCRE2_NULLABLE user_data), void *PCRE2_NULLABLE user_data)
{
  PCRE2_ASSERT(ccontext != NULL);
  ccontext->stack_guard = guard;
  ccontext->stack_guard_data = user_data;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_optimize(pcre2_compile_context *ccontext, uint32_t directive)
{
  PCRE2_ASSERT(ccontext != NULL);

  switch (directive)
  {
  case PCRE2_OPTIMIZATION_NONE:
    ccontext->optimization_flags = 0;
    break;

  case PCRE2_OPTIMIZATION_FULL:
    ccontext->optimization_flags = PCRE2_OPTIMIZATION_ALL;
    break;

  default:
    if (directive >= PCRE2_AUTO_POSSESS && directive <= PCRE2_START_OPTIMIZE_OFF)
    {
      /* Even directive numbers starting from 64 switch a bit on;
       * Odd directive numbers starting from 65 switch a bit off */
      if ((directive & 1) != 0)
        ccontext->optimization_flags &= ~(1u << ((directive >> 1) - 32));
      else
        ccontext->optimization_flags |= 1u << ((directive >> 1) - 32);
      return 0;
    }

    return PCRE2_ERROR_BADOPTION;
  }

  return 0;
}

/* ------------ Match context ------------ */

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_callout(pcre2_match_context *mcontext,
                  int (*PCRE2_NULLABLE callout)(pcre2_callout_block *callout_block,
                                                void *PCRE2_NULLABLE callout_data),
                  void *PCRE2_NULLABLE callout_data)
{
  PCRE2_ASSERT(mcontext != NULL);
  mcontext->callout = callout;
  mcontext->callout_data = callout_data;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_substitute_callout(
    pcre2_match_context *mcontext,
    int (*PCRE2_NULLABLE substitute_callout)(pcre2_substitute_callout_block *callout_block,
                              void *PCRE2_NULLABLE substitute_callout_data),
    void *PCRE2_NULLABLE substitute_callout_data)
{
  PCRE2_ASSERT(mcontext != NULL);
  mcontext->substitute_callout = substitute_callout;
  mcontext->substitute_callout_data = substitute_callout_data;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_substitute_case_callout(
    pcre2_match_context *mcontext,
    PCRE2_SIZE (*PCRE2_NULLABLE substitute_case_callout)(PCRE2_SPTR input, PCRE2_SIZE input_length,
                                          PCRE2_UCHAR *output, PCRE2_SIZE output_capacity,
                                          int case_operation, void *PCRE2_NULLABLE substitute_case_callout_data),
    void *PCRE2_NULLABLE substitute_case_callout_data)
{
  PCRE2_ASSERT(mcontext != NULL);
  mcontext->substitute_case_callout = substitute_case_callout;
  mcontext->substitute_case_callout_data = substitute_case_callout_data;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_heap_limit(pcre2_match_context *mcontext, uint32_t limit)
{
  PCRE2_ASSERT(mcontext != NULL);
  mcontext->heap_limit = limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_match_limit(pcre2_match_context *mcontext, uint32_t limit)
{
  PCRE2_ASSERT(mcontext != NULL);
  mcontext->match_limit = limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_depth_limit(pcre2_match_context *mcontext, uint32_t limit)
{
  PCRE2_ASSERT(mcontext != NULL);
  mcontext->depth_limit = limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_offset_limit(pcre2_match_context *mcontext, PCRE2_SIZE limit)
{
  PCRE2_ASSERT(mcontext != NULL);
  mcontext->offset_limit = limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_get_heap_limit(pcre2_match_context *mcontext, uint32_t *limit)
{
  PCRE2_ASSERT(mcontext != NULL);
  PCRE2_ASSERT(limit != NULL);
  *limit = mcontext->heap_limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_get_match_limit(pcre2_match_context *mcontext, uint32_t *limit)
{
  PCRE2_ASSERT(mcontext != NULL);
  PCRE2_ASSERT(limit != NULL);
  *limit = mcontext->match_limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_get_depth_limit(pcre2_match_context *mcontext, uint32_t *limit)
{
  PCRE2_ASSERT(mcontext != NULL);
  PCRE2_ASSERT(limit != NULL);
  *limit = mcontext->depth_limit;
  return 0;
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_get_offset_limit(pcre2_match_context *mcontext, PCRE2_SIZE *limit)
{
  PCRE2_ASSERT(mcontext != NULL);
  PCRE2_ASSERT(limit != NULL);
  *limit = mcontext->offset_limit;
  return 0;
}

/* These functions became obsolete at release 10.30. The first is kept as a
synonym for backwards compatibility. The second now does nothing. */

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_recursion_limit(pcre2_match_context *mcontext, uint32_t limit)
{
  return pcre2_set_depth_limit(mcontext, limit);
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_recursion_memory_management(pcre2_match_context *mcontext,
                                      void *(*mymalloc)(size_t size, void *mydata),
                                      void (*myfree)(void *ptr, void *mydata), void *mydata)
{
  (void)mcontext;
  (void)mymalloc;
  (void)myfree;
  (void)mydata;
  return 0;
}


/* ------------ Convert context ------------ */

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_glob_separator(pcre2_convert_context *ccontext, uint32_t separator_char)
{
  PCRE2_ASSERT(ccontext != NULL);
  if (separator_char != CHAR_SLASH && separator_char != CHAR_BACKSLASH &&
      separator_char != CHAR_DOT)
    return PCRE2_ERROR_BADDATA;

  ccontext->glob_separator = separator_char;
  return 0;
}

/* Glob syntax characters cannot also be escape characters. */
static const char globpunct[] = STR_QUOTATION_MARK STR_NUMBER_SIGN STR_DOLLAR_SIGN STR_PERCENT_SIGN
    STR_AMPERSAND STR_APOSTROPHE STR_LEFT_PARENTHESIS STR_RIGHT_PARENTHESIS STR_PLUS STR_COMMA
        STR_DOT STR_SLASH STR_SEMICOLON STR_LESS_THAN_SIGN STR_EQUALS_SIGN STR_GREATER_THAN_SIGN
            STR_COMMERCIAL_AT STR_BACKSLASH STR_UNDERSCORE STR_GRAVE_ACCENT STR_LEFT_CURLY_BRACKET
                STR_VERTICAL_LINE STR_RIGHT_CURLY_BRACKET STR_TILDE;

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_set_glob_escape(pcre2_convert_context *ccontext, uint32_t escape_char)
{
  PCRE2_ASSERT(ccontext != NULL);
  if (escape_char > 255 || (escape_char != 0 && strchr(globpunct, escape_char) == NULL))
    return PCRE2_ERROR_BADDATA;

  ccontext->glob_escape = escape_char;
  return 0;
}

/* End of pcre2_context.c */
