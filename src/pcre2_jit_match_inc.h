/*************************************************
*      Perl-Compatible Regular Expressions       *
*************************************************/

/* PCRE is a library of functions to support regular expressions whose syntax
and semantics are as close as possible to those of the Perl 5 language.

                       Written by Philip Hazel
     Original API code Copyright (c) 1997-2012 University of Cambridge
          New API code Copyright (c) 2016-2023 University of Cambridge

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

#ifndef INCLUDED_FROM_PCRE2_JIT_COMPILE
#error This file must be included from pcre2_jit_compile.c.
#endif

#if defined(__has_feature)
#if __has_feature(memory_sanitizer)
#include <sanitizer/msan_interface.h>
#endif /* __has_feature(memory_sanitizer) */
#endif /* defined(__has_feature) */

#ifdef SUPPORT_JIT

static jit_function
jit_function_from_void(void * JIT_NULLABLE p)
{
  jit_function f;
  void * JIT_OBJECT JIT_NULLABLE raw = p;
  JIT_UNSAFE { memcpy(&f, &raw, sizeof(raw)); }
  return f;
}

static SLJIT_NOINLINE int
jit_machine_stack_exec(jit_arguments *arguments, jit_function executable_func)
{
  sljit_u8 local_space[MACHINE_STACK_SIZE];
  struct sljit_stack local_stack;

  local_stack.min_start = SLJIT_FORGE_SINGLE(sljit_u8 *, local_space);
  local_stack.start = SLJIT_FORGE_SINGLE(sljit_u8 *, local_space);
  local_stack.end = SLJIT_FORGE_SINGLE(sljit_u8 *, (sljit_up)local_space + MACHINE_STACK_SIZE);
  local_stack.top = SLJIT_FORGE_SINGLE(sljit_u8 *, (sljit_up)local_space + MACHINE_STACK_SIZE);
  JIT_UNSAFE { arguments->stack = &local_stack; }
  return executable_func(arguments);
}

#endif


/*************************************************
*              Do a JIT pattern match            *
*************************************************/

/* This function runs a JIT pattern match.

Arguments:
  code            points to the compiled expression
  subject         points to the subject string
  length          length of subject string (may contain binary zeros)
  start_offset    where to start in the subject string
  options         option bits
  match_data      points to a match_data block
  mcontext        points to a match context

Returns:          > 0 => success; value is the number of ovector pairs filled
                  = 0 => success, but ovector is not big enough
                   -1 => failed to match (PCRE2_ERROR_NOMATCH)
                 < -1 => some kind of unexpected problem
*/

/* JIT is a public entry point too, so handle the same zero-terminated
contract as the interpreter.  The scan is deliberately a tiny unsafe adapter;
the JIT itself receives a bounded view only after the length is resolved. */
static PCRE2_SIZE
jit_strlen(const PCRE2_UCHAR * PCRE2_UNSAFE_INDEXABLE str)
{
#if defined(__SAFE_C__) && !defined(__INTELLISENSE__)
  const PCRE2_UCHAR * PCRE2_UNSAFE_INDEXABLE p;
  const PCRE2_UCHAR * PCRE2_UNSAFE_INDEXABLE start;
  JIT_UNSAFE {
    p = str;
    start = p;
    while (*p != 0)
      p++;
    return (PCRE2_SIZE)(p - start);
  }
#else
  return PRIV(strlen)(str);
#endif
}

PCRE2_EXP_DEFN int PCRE2_CALL_CONVENTION
pcre2_jit_match(const pcre2_code *code, const PCRE2_UCHAR * PCRE2_UNSAFE_INDEXABLE subject,
                PCRE2_SIZE length,
                PCRE2_SIZE start_offset, uint32_t options, pcre2_match_data *match_data,
                pcre2_match_context *mcontext)
{
#ifndef SUPPORT_JIT

  (void)code;
  (void)subject;
  (void)length;
  (void)start_offset;
  (void)options;
  (void)mcontext;
  return match_data->rc = PCRE2_ERROR_JIT_BADOPTION;

#else /* SUPPORT_JIT */

  const pcre2_real_code *re = JIT_FORGE_SINGLE(const pcre2_real_code *, code);
  PCRE2_UCHAR null_str[1] = { 0xcd };
  const PCRE2_UCHAR * JIT_OBJECT JIT_NULLABLE original_subject =
      JIT_FORGE_SINGLE(const PCRE2_UCHAR *, subject);

  /* Preserve the caller's pointer for match results, but use a real empty
  string for the bounded view when NULL with zero length is permitted. */
  if (subject == NULL && length == 0)
    subject = null_str;
  if (length == PCRE2_ZERO_TERMINATED)
    length = jit_strlen(subject);

  /* Preconditions on argument values. Callers of the fast path must ensure that they are met. */

  PCRE2_ASSERT(code != NULL);
  PCRE2_ASSERT(match_data != NULL);
  PCRE2_ASSERT(subject != NULL || length == 0);
  PCRE2_ASSERT(start_offset <= length);
  PCRE2_ASSERT((options & ~PUBLIC_JIT_MATCH_OPTIONS) == 0);

  /* Preconditions on argument state */

  PCRE2_ASSERT(re->magic_number == MAGIC_NUMBER);
  PCRE2_ASSERT((re->flags & PCRE2_MODE_MASK) == PCRE2_CODE_UNIT_WIDTH / 8);
  PCRE2_ASSERT(mcontext == NULL || mcontext->offset_limit == PCRE2_UNSET ||
               mcontext->offset_limit <= length);
  PCRE2_ASSERT(mcontext == NULL || mcontext->offset_limit == PCRE2_UNSET ||
               (re->overall_options & PCRE2_USE_OFFSET_LIMIT) != 0);

  executable_functions *functions = JIT_FORGE_SINGLE(executable_functions *, re->executable_jit);
  PCRE2_SPTR subject_view = JIT_FORGE_VIEW(PCRE2_SPTR, subject,
                                            length * sizeof(*subject));
  pcre2_jit_stack *jit_stack;
  uint32_t oveccount = match_data->oveccount;
  uint32_t max_oveccount;
  jit_function call_executable_func;
  jit_arguments arguments;
  int rc;
  int index = 0;

  /* The same check is performed by jit_check_exec(). */
  if ((options & PCRE2_PARTIAL_HARD) != 0)
    index = 2;
  else if ((options & PCRE2_PARTIAL_SOFT) != 0)
    index = 1;

  if (functions == NULL || functions->executable_funcs[index] == NULL)
    return match_data->rc = PCRE2_ERROR_JIT_BADOPTION;

  /* If the match data block was previously used with PCRE2_COPY_MATCHED_SUBJECT,
  free the memory that was obtained. */

  if ((match_data->flags & PCRE2_MD_COPIED_SUBJECT) != 0)
  {
    match_data->memctl.free(JIT_FORGE_SINGLE(void *, match_data->subject), match_data->memctl.memory_data);
    match_data->flags &= ~PCRE2_MD_COPIED_SUBJECT;
    match_data->subject = NULL;
    match_data->subject_length = 0;
  }

  /* Sanity checks should be handled by pcre2_match. */
  arguments.str = JIT_FORGE_SINGLE(JIT_SPTR_RAW, subject_view + start_offset);
  arguments.begin = JIT_FORGE_SINGLE(JIT_SPTR_RAW, subject_view);
  arguments.end = JIT_FORGE_SINGLE(JIT_SPTR_RAW, subject_view + length);
  arguments.match_data = match_data;
  arguments.startchar_ptr = JIT_FORGE_SINGLE(JIT_SPTR_RAW, subject_view);
  arguments.original_subject = original_subject;
  arguments.subject_length = length;
  arguments.mark_ptr = NULL;
  arguments.options = options;

  if (mcontext != NULL)
  {
    arguments.callout = mcontext->callout;
    arguments.callout_data = mcontext->callout_data;
    arguments.offset_limit = mcontext->offset_limit;
    arguments.limit_match =
        (mcontext->match_limit < re->limit_match) ? mcontext->match_limit : re->limit_match;
    if (mcontext->jit_callback != NULL)
      jit_stack = mcontext->jit_callback(mcontext->jit_callback_data);
    else
      jit_stack = JIT_FORGE_SINGLE_NULL(pcre2_jit_stack *, mcontext->jit_callback_data);
  }
  else
  {
    arguments.callout = NULL;
    arguments.callout_data = NULL;
    arguments.offset_limit = PCRE2_UNSET;
    arguments.limit_match = (MATCH_LIMIT < re->limit_match) ? MATCH_LIMIT : re->limit_match;
    jit_stack = NULL;
  }


  max_oveccount = functions->top_bracket;
  if (oveccount > max_oveccount)
    oveccount = max_oveccount;
  arguments.oveccount = oveccount << 1;


  call_executable_func = jit_function_from_void(functions->executable_funcs[index]);
  if (jit_stack != NULL)
  {
    arguments.stack = JIT_FORGE_SINGLE(struct sljit_stack *, jit_stack->stack);
    rc = call_executable_func(&arguments);
  }
  else
  {
    rc = jit_machine_stack_exec(&arguments, call_executable_func);
  }

  if (rc > (int)oveccount)
    rc = 0;
  match_data->code = re;
  if (rc >= 0 || rc == PCRE2_ERROR_NOMATCH || rc == PCRE2_ERROR_PARTIAL)
  {
    match_data->subject = original_subject;
    match_data->subject_length = length;
  }
  else
  {
    match_data->subject = NULL;
    match_data->subject_length = 0;
  }
  match_data->start_offset = start_offset;
  match_data->rc = rc;
  match_data->startchar = jit_raw_offset(arguments.begin, arguments.startchar_ptr);
  match_data->leftchar = 0;
  match_data->rightchar = 0;
  match_data->mark = arguments.mark_ptr;
  match_data->matchedby = PCRE2_MATCHEDBY_JIT;
  match_data->options = options;

#if defined(__has_feature)
#if __has_feature(memory_sanitizer)
  if (rc > 0)
    __msan_unpoison(match_data->ovector, 2 * rc * sizeof(match_data->ovector[0]));
#endif /* __has_feature(memory_sanitizer) */
#endif /* defined(__has_feature) */

  return match_data->rc;

#endif /* SUPPORT_JIT */
}

/* End of pcre2_jit_match_inc.h */
