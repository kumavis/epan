/* Copyright 2003 Darius Bacon under the terms of the MIT X license
   found at http://www.opensource.org/licenses/mit-license.html */

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "elib.h"

e_Ctx *e_ctx;
e_Ref e_raised_problem;

/* Complain and exit. */
static void
die (e_Ref problem)
{
  e_print (e_stderr, e_make_cstring ("Unhandled exception: "));
  e_print_on (problem, e_stderr);
  e_print (e_stderr, e_make_cstring ("\n"));
  exit (1);
}

/* Throw a problem. */
static void
really_raise (e_Ref problem)
{
  e_Ctx *ctx = e_ctx;
  if (NULL == ctx)
    die (problem);
  e_raised_problem = problem;
  e_ctx = ctx->next;
  longjmp (ctx->state, 1);
}

void
e_raise (const char *complaint, e_Ref irritant)
{
  really_raise (e_make_problem (complaint, irritant));
}

void
e_raise_cstring (const char *cstring)
{
  really_raise (e_make_cstring (cstring));
}

const char *
e_string_copy (const char *string)
{
  char *result = e_malloc_atomic (strlen (string) + 1);
  strcpy (result, string);
  return result;
}

void
e_raise_errno (void)
{
  e_raise_cstring (e_string_copy (strerror (errno)));
}

void *
e_malloc_atomic (size_t size)
{
  void *p = GC_MALLOC_ATOMIC (size);
  if (NULL == p && 0 != size)
    e_raise_errno ();
  return p;
}

void *
e_malloc (size_t size)
{
  void *p = GC_MALLOC (size);
  if (NULL == p && 0 != size)
    e_raise_errno ();
  return p;
}

e_Ref
e_call (e_Ref receiver, e_Selector *selector, e_Ref *args)
{
  e_Script *script = receiver.script;
  int i;
  for (i = 0; i < script->num_methods; ++i)
    if (script->methods[i].verb == selector->verb)
      return script->methods[i].exec_func (receiver, args);
  return script->opt_otherwise (receiver, selector, args);
}

/* Default behavior for an object with an 'otherwise' call func.
   TODO: Miranda methods */
static e_Ref
otherwise_nothing (e_Ref self, e_Selector *selector, e_Ref *args)
{
  e_raise ("Unknown method", e_make_cstring (selector->verb));
  return self;			/* appease the compiler */
}

void
e_make_script (e_Script *script, 
	       e_Call_Func *opt_otherwise, 
	       e_Method *methods)
{
  int i;
  for (i = 0; NULL != methods[i].verb; ++i)
    methods[i].verb = e_intern (methods[i].verb);
  script->num_methods = i;
  script->methods = methods;
  script->opt_otherwise =
    (NULL == opt_otherwise ? otherwise_nothing : opt_otherwise);
}

const char *
e_mangle (const char *verb, int arity)
{
  char *mangled, buffer[22];
  sprintf (buffer, "%d", arity);
  mangled = e_malloc_atomic (strlen (verb) + 1 + strlen (buffer) + 1);
  sprintf (mangled, "%s/%d", verb, arity);
  return e_intern (mangled);
}

void
e_make_selector (e_Selector *selector, const char *verb, int arity)
{
  selector->verb = e_mangle (verb, arity);
  selector->arity = arity;
}
