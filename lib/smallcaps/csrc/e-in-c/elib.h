/* Copyright 2003 Darius Bacon under the terms of the MIT X license
   found at http://www.opensource.org/licenses/mit-license.html */

#ifndef ELIB_H
#define ELIB_H

#include <gc.h>
#include <stdarg.h>
#include <stdio.h>
#include <setjmp.h>


/* Initialize the E system.  Must be called before any other e_foo()
   functions. */
void e_set_up (void);

/* Allocate space on the GC'd heap. */
void *e_malloc (size_t size);

/* Allocate space on the GC'd heap for an object that will have no
   pointers (useful for efficiency -- this tells the GC it won't have
   to trace it). */
void *e_malloc_atomic (size_t size);

/* Return a heap-allocated copy of a C string. */
const char *e_string_copy (const char *string);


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


typedef union e_Data e_Data;
typedef struct e_Method e_Method;
typedef struct e_Ref e_Ref;
typedef struct e_Script e_Script;
typedef struct e_Selector e_Selector;

/* The possible types of state held by a ref.  Each must fit in a single
   machine word -- if bigger than that, or shared, use a pointer. */
union e_Data {
  int fixnum;			/* small integer */
  unsigned char chr;		/* FIXME use unicode */
  const char *cstring;		/* null-terminated C string */
  FILE *file_ptr;
  double *float64;
  e_Ref *refs;			/* an array, size determined by the script */
  void *other;			/* anything else */
};

/* A ref is a reference to an E object, represented by a fat pointer:
   the first part, the script, determines the object's behavior, while
   the second part determines its state, as interpreted by the
   script. 

   In general, we may assume that everything a ref points to
   (transitively) has indefinite extent except where otherwise
   indicated.  Indefinite extent means it's stored statically or in
   the GCed heap, not on the stack. */
struct e_Ref {
  e_Script *script;
  e_Data data;
};

/* An exec func is the C code underlying a method.  'args' is an array
   of arguments of length equal to the method's arity.  The array may
   be allocated on the stack rather than the heap, so you must assume
   it may be of unchecked dynamic extent.  (But each individual arg is
   an ordinary garbage-collected ref.) */
typedef e_Ref e_Exec_Func (e_Ref self, e_Ref *args);

/* The C code handling a call. */
typedef e_Ref e_Call_Func (e_Ref self, e_Selector *selector, e_Ref *args);

/* The behavior of a ref. */
struct e_Script {
  int num_methods;
  e_Method *methods;		/* an array of length num_methods */
  e_Call_Func *opt_otherwise;
  /* TODO: add a send function, etc?  check the enative code */
};

/* A method bundles a mangled and interned verb with its behavior.
   Mangled: for example, "add/1" for a method called like foo.add(bar).  
   The "/1" part gives its arity (that is, the number of parameters).
   Interned: uniquified by e_intern(), and so may be compared with ==.

   For our purposes at the moment we don't care about the string
   encoding -- we just treat it as a byte array.  But we'll want to
   nail it down later to use UTF8 or something. 

   Note that we can't represent a verb with a null character inside it
   -- could that be a problem? */
struct e_Method {
  const char *verb;
  e_Exec_Func *exec_func;
};

/* A selector is the type of a message in a call or a send. */
struct e_Selector {
  const char *verb;
  int arity;			/* Redundantly held for convenience */
  /* TODO: enative has stuff here for call-site caching, etc. */
};


/* Initialize *script. 
   'methods' is a an array terminated by an entry with a verb of NULL.
   In initializing, we intern the verbs in place. */
void e_make_script (e_Script *script, 
		    e_Call_Func *opt_otherwise, 
		    e_Method *methods);

/* Return 'verb' as mangled and interned according to 'arity'. */
const char *e_mangle (const char *verb, int arity);

/* Return a new problem. */
e_Ref e_make_problem (const char *complaint, e_Ref irritant);

/* Throw a problem.  'complaint' must have indefinite extent. */
void e_throw_pair (const char *complaint, e_Ref irritant);

/* Throw 'cstring' as a problem, converting it into an E string. */
void e_throw_cstring (const char *cstring);

/* Throw an error according to the last C library error code in errno. */
void e_throw_errno (void);

/* Perform a call. */
e_Ref e_call (e_Ref receiver, e_Selector *selector, e_Ref *args);

/* Make a selector. */
void e_make_selector (e_Selector *selector, const char *verb, int arity);


/* Perform a call with no arguments. 
   Pre: selector has arity 0 */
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


/* Various types of objects.
   We'll need to revisit a lot of them -- we're kind of hacking them
   up just to get something working, not really making a serious ELib
   here. */

#define e_def_type_predicate(pred_name, script_name) \
  static INLINE int                      \
  pred_name (e_Ref ref)                  \
  {                                      \
    return &(script_name) == ref.script; \
  }

/* TODO: similar macro for constructors */
/* TODO: similar macro for immediate-value extractors (char_value etc.) */


/* The null object */

extern e_Script e__null_script;

extern e_Ref e_null;

e_def_type_predicate (e_is_null, e__null_script)


/* Booleans */

extern e_Script e__boolean_script;

extern e_Ref e_true, e_false;

e_def_type_predicate (e_is_boolean, e__boolean_script)

static INLINE e_Ref
e_make_boolean (int flag)
{
  return flag ? e_true : e_false;
}


/* Files */

extern e_Ref e_stdout;
extern e_Ref e_stderr;

extern e_Script e__writer_script;

static INLINE e_Ref
e_make_writer (FILE *fp)
{
  e_Ref ref;
  ref.script = &e__writer_script;
  ref.data.file_ptr = fp;
  return ref;
}


/* C strings */

extern e_Script e__cstring_script;

e_def_type_predicate (e_is_cstring, e__cstring_script)

/* Pre: 'cstring' is immutable and of indefinite extent. */
static INLINE e_Ref
e_make_cstring (const char *cstring)
{
  e_Ref ref;
  ref.script = &e__cstring_script;
  ref.data.cstring = cstring;
  return ref;
}


/* Characters */

extern e_Script e__char_script;

e_def_type_predicate (e_is_char, e__char_script)

static INLINE e_Ref
e_make_char (char chr)
{
  e_Ref ref;
  ref.script = &e__char_script;
  ref.data.chr = chr;
  return ref;
}


/* Small integers */

extern e_Script e__fixnum_script;

e_def_type_predicate (e_is_fixnum, e__fixnum_script)

static INLINE e_Ref 
e_make_fixnum (int fixnum)
{
  e_Ref ref;
  ref.script = &e__fixnum_script;
  ref.data.fixnum = fixnum;
  return ref;
}

static INLINE int
e_get_fixnum (int *value, e_Ref ref)
{
  if (&e__fixnum_script != ref.script)
    return 0;
  *value = ref.data.fixnum;
  return 1;
}


/* Float64 */

extern e_Script e__float64_script;

e_def_type_predicate (e_is_float64, e__float64_script)

static INLINE e_Ref 
e_make_float64 (double value)
{
  e_Ref ref;
  double *p = e_malloc_atomic (sizeof *p);
  *p = value;
  ref.script = &e__float64_script;
  ref.data.float64 = p;
  return ref;
}


/* Return a new array of 'size' elements, all initially null. */
e_Ref *e_make_array (int size);


/* Flexmaps */

e_Ref e_make_flexmap (int initial_size);

extern e_Script e__flexmap_script;

e_def_type_predicate (e_is_flexmap, e__flexmap_script)


/* Printing */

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


/* Interning uniquifies C strings. */
/* Return the string's unique representative.  'string' must be
   immutable and of indefinite extent, because it might end up as the
   representative.  Thus you must treat the return value the same
   way. */
const char *e_intern (const char *string);


/* TODO: this is way oversimplified */
static INLINE int
e_same (e_Ref ref1, e_Ref ref2)
{
  return ref1.script == ref2.script && 
    ref1.data.fixnum == ref2.data.fixnum;
}


/* Exception handling.
   Usage:
      e_TRY(frame) {
          stuff_to_try();
          e_POP_TRY(frame);
      } e_CATCH(frame) {
          somehow_handle(e_thrown_problem);
      }
   Note that the C standard requires you to declare local variables
   volatile if they're live across the TRY/CATCH boundary and you 
   want this guaranteed to actually work.  FIXME: I haven't been
   anal enough about that.
   TODO: make it easier to do try/finally as well.
*/
typedef struct e_Ctx e_Ctx;

struct e_Ctx {		      /* Chain of exception handlers */
  jmp_buf state;		/* longjmp() target to the handler */
  e_Ctx *next;			/* Enclosing handler frames */
};

extern e_Ctx *e_ctx;
extern e_Ref e_thrown_problem;

#define e_TRY(frame) \
      e_Ctx frame; \
      frame.next = e_ctx; \
      e_ctx = &frame; \
      if (0 == setjmp (frame.state))

#define e_CATCH(frame) \
      else

#define e_POP_TRY(frame) \
      e_ctx = (frame).next

/* Throw a problem. */
void e_throw (e_Ref problem);


#endif /* ELIB_H */
