/* Copyright 2003 Darius Bacon under the terms of the MIT X license
   found at http://www.opensource.org/licenses/mit-license.html */

#ifndef ELIB_H
#define ELIB_H

#include <gc.h>
#include <stdarg.h>
#include <stdio.h>
#include <setjmp.h>

/* The `inline' keyword varies across compilers. */
#if defined(__GNUC__)
# define INLINE __inline__
#elif defined(_MSC_VER)
# define INLINE __inline
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
# define INLINE inline
#else
# define INLINE
#endif

typedef struct e_Ref e_Ref;
typedef struct e_Script e_Script;
typedef union e_Data e_Data;

typedef struct e_Selector e_Selector;

union e_Data {
  int fixnum;
  char chr;			/* FIXME unicode */
  const char *cstring;
  FILE *file_ptr;
  e_Ref *refs;
  void *other;
};

struct e_Ref {
  e_Script *script;
  e_Data data;
};

struct e_Selector {
  const char *verb;		/* mangled and interned */
  int arity;
};

typedef e_Ref e_Exec_Func (e_Ref self, e_Ref *args);

typedef struct e_Method e_Method;
struct e_Method {
  const char *verb;		/* mangled and interned */
  e_Exec_Func *exec_func;
};

typedef e_Ref e_Call_Func (e_Ref self, e_Selector *selector, e_Ref *args);

struct e_Script {
  int num_methods;
  e_Method *methods;
  e_Call_Func *opt_otherwise;
};


const char *
e_string_copy (const char *string);

void
e_raise (const char *complaint, e_Ref irritant);

void
e_raise_cstring (const char *cstring);

void
e_raise_errno (void);

e_Ref
e_call (e_Ref receiver, e_Selector *selector, e_Ref *args);

void
e_make_selector (e_Selector *selector, const char *verb, int arity);


/* Pre: selector has arity 0 */
static INLINE e_Ref
e_call_0 (e_Ref receiver, e_Selector *selector)
{
  return e_call (receiver, selector, NULL);
}

/* Pre: selector has arity 1 */
static INLINE e_Ref
e_call_1 (e_Ref receiver, e_Selector *selector, e_Ref arg1)
{
  e_Ref args[] = { arg1 };
  return e_call (receiver, selector, args);
}

/* Pre: selector has arity 2 */
static INLINE e_Ref
e_call_2 (e_Ref receiver, e_Selector *selector, e_Ref arg1, e_Ref arg2)
{
  e_Ref args[] = { arg1, arg2 };
  return e_call (receiver, selector, args);
}


extern e_Ref e_null;

extern e_Script e_null_script;

static INLINE int
is_null (e_Ref ref)
{
  return &e_null_script == ref.script;
}


extern e_Script e_boolean_script;

extern e_Ref e_true, e_false;


extern e_Ref e_stdout;
extern e_Ref e_stderr;

extern e_Script e_writer_script;

static INLINE e_Ref
e_make_writer (FILE *fp)
{
  e_Ref ref;
  ref.script = &e_writer_script;
  ref.data.file_ptr = fp;
  return ref;
}

extern e_Script e_cstring_script;

static INLINE e_Ref
e_make_cstring (const char *cstring)
{
  e_Ref ref;
  ref.script = &e_cstring_script;
  ref.data.cstring = cstring;
  return ref;
}

extern e_Script e_char_script;

static INLINE e_Ref
e_make_char (char chr)
{
  e_Ref ref;
  ref.script = &e_char_script;
  ref.data.chr = chr;
  return ref;
}

extern e_Script e_fixnum_script;

static INLINE e_Ref 
e_make_fixnum (int fixnum)
{
  e_Ref ref;
  ref.script = &e_fixnum_script;
  ref.data.fixnum = fixnum;
  return ref;
}

static INLINE int
e_get_fixnum (int *value, e_Ref ref)
{
  if (&e_fixnum_script != ref.script)
    return 0;
  *value = ref.data.fixnum;
  return 1;
}

extern e_Selector e_do_print_on;
extern e_Selector e_do_print;
extern e_Selector e_do_println;

static INLINE e_Ref
e_print (e_Ref out, e_Ref ref)
{
  return e_call_1 (out, &e_do_print, ref);
}

static INLINE e_Ref
e_println (e_Ref out, e_Ref ref)
{
  return e_call_1 (out, &e_do_println, ref);
}

static INLINE e_Ref
e_print_on (e_Ref ref, e_Ref out)
{
  return e_call_1 (ref, &e_do_print_on, out);
}

void e_make_script (e_Script *script, 
		    e_Call_Func *opt_otherwise, 
		    e_Method *methods);

void e_set_up_interner (void);
const char *e_intern (const char *string);

void *e_malloc (size_t size);
void *e_malloc_atomic (size_t size);

void e_set_up (void);


const char *
e_mangle (const char *verb, int arity);

e_Ref
e_make_problem (const char *complaint, e_Ref irritant);


e_Ref
e_make_flexmap (int initial_size);

#define e_def_type_predicate(pred_name, script_name) \
  static INLINE int                      \
  pred_name (e_Ref ref)                  \
  {                                      \
    return &(script_name) == ref.script; \
  }

extern e_Script e_flexmap_script;

e_def_type_predicate (is_flexmap, e_flexmap_script)

static INLINE int
e_same (e_Ref ref1, e_Ref ref2)
{
  return ref1.script == ref2.script && 
    ref1.data.fixnum == ref2.data.fixnum;
}

e_Ref *
e_make_vector (int size);



/* Exception handling macros. */

typedef struct e_Ctx e_Ctx;

struct e_Ctx {		      /* Chain of exception handlers */
  jmp_buf state;		/* longjmp() target to the handler */
  e_Ctx *next;			/* Enclosing handler frames */
};

extern e_Ctx *e_ctx;
extern e_Ref e_raised_problem;

#define e_TRY(frame) \
      e_Ctx frame; \
      frame.next = e_ctx; \
      e_ctx = &frame; \
      if (0 == setjmp (frame.state))

#define e_EXCEPT(frame) \
      else

#define e_POP_TRY(frame) \
      e_ctx = (frame).next


#endif /* ELIB_H */
