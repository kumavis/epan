/* Copyright 2003 Darius Bacon under the terms of the MIT X license
   found at http://www.opensource.org/licenses/mit-license.html */

#include <errno.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "elib.h"

static int replay_mode = 0;

static e_Selector do_get;
static e_Selector do_put;

static e_Ref
primitive_print_on (e_Ref self, e_Ref *args)
{
  e_print (args[0], e_make_cstring (self.data.cstring));
  return e_null;
}

static e_Ref
make_primitive (const char *name, const char *mverb, e_Exec_Func exec_func)
{
  e_Script *script = e_malloc (sizeof *script);
  e_Method *methods = e_malloc (3 * sizeof methods[0]);
  methods[0].verb = "__printOn/1";
  methods[0].exec_func = primitive_print_on;
  methods[1].verb = mverb;
  methods[1].exec_func = exec_func;
  methods[2].verb = NULL;
  e_make_script (script, NULL, methods);
  {
    e_Ref result;
    result.script = script;
    result.data.cstring = name;
    return result;
  }
}

static e_Ref
exit_run (e_Ref self, e_Ref *args)
{
  exit (0);
  return e_null;
}

static e_Ref
makeFlexMap_run (e_Ref self, e_Ref *args)
{
  return e_make_flexmap (5);
}


static void
sync_to_prompt (void)
{
  for (;;)
    {
      int c = fgetc (stdin);
      if (EOF == c) return;
      if ('>' == c)
	break;
      do {
	c = fgetc (stdin);
	if (EOF == c) return;
      } while ('\n' != c);
    }
}

static int prompt = 1;
static int peeked = 0;

static int
read_char (FILE *in)
{
  if (prompt && stdin == in && !peeked)
    {
      fputc ('>', stdout);
      fflush (stdout);
      prompt = 0;
      if (replay_mode)
	sync_to_prompt ();
    }
  {
    int c = fgetc (in);
    if (EOF == c && ferror (in))
      e_throw_errno ();
    if (stdin == in)
      {
	if (peeked)
	  peeked = 0;
	else
	  {
	    if ('\n' == c)
	      prompt = 1;
	    if (EOF != c && replay_mode && '\r' != c)
	      fputc (c, stdout);
	  }
      }
    return c;
  }
}

static int
peek_char (FILE *in)
{
  int c = read_char (in);
  ungetc (c, in);
  if (stdin == in)
    peeked = 1;
  return c;
}


static e_Ref
nil_print_on (e_Ref self, e_Ref *args)
{
  e_print (args[0], e_make_cstring ("()"));
  return e_null;
}

static e_Method nil_methods[] = {
  { "__printOn/1", nil_print_on },
  {NULL}
};
static e_Script nil_script;

static e_Ref nil = { &nil_script };


static e_Script pair_script;

e_def_type_predicate (is_pair, pair_script)

/* Pre: is_pair (pair) */
static INLINE e_Ref
pair_car (e_Ref pair)
{
  return pair.data.refs[0];
}

/* Pre: is_pair (pair) */
static INLINE e_Ref
pair_cdr (e_Ref pair)
{
  return pair.data.refs[1];
}

static e_Ref
car (e_Ref ref)
{
  if (!is_pair (ref))
    e_throw_pair ("Not a pair", ref);
  return pair_car (ref);
}

static e_Ref
cdr (e_Ref ref)
{
  if (!is_pair (ref))
    e_throw_pair ("Not a pair", ref);
  return pair_cdr (ref);
}

static e_Ref 
pair_car_0 (e_Ref self, e_Ref *args) 
{
  return pair_car (self);
}

static e_Ref 
pair_cdr_0 (e_Ref self, e_Ref *args) 
{
  return pair_cdr (self);
}

static e_Ref 
pair_print_on (e_Ref self, e_Ref *args) 
{
  e_Ref out = args[0];
  e_print (out, e_make_cstring ("("));
  e_print_on (pair_car (self), out);
  {
    e_Ref rest = pair_cdr (self);
    for (; is_pair (rest); rest = pair_cdr (rest))
      {
	e_print (out, e_make_cstring (" "));
	e_print_on (pair_car (rest), out);
      }
  }
  e_print (out, e_make_cstring (")"));
  return e_null;
}

static e_Method pair_methods[] = {
  { "car/0", pair_car_0 },
  { "cdr/0", pair_cdr_0 },
  { "__printOn/1", pair_print_on },
  {NULL}
};

static e_Ref
cons (e_Ref car, e_Ref cdr)
{
  e_Ref result, *data;
  if (&nil_script != cdr.script && &pair_script != cdr.script)
    e_throw_pair ("cons only works on lists", cdr);
  data = e_malloc (2 * sizeof data[0]);
  data[0] = car;
  data[1] = cdr;
  result.script = &pair_script;
  result.data.refs = data;
  return result;
}


static int
list_length (e_Ref list)
{
  int i = 0;
  e_Ref rest = list;
  for (; is_pair (rest); rest = pair_cdr (rest))
    ++i;
  return i;
}


static e_Ref
makeList_print_on (e_Ref self, e_Ref *args)
{
  e_print (args[0], e_make_cstring ("<makeList>"));
  return e_null;
}

static e_Ref
makeList_exec (e_Ref self, e_Selector *selector, e_Ref *args)
{
  /* TODO: check the verb, not just the arity */
  int n = selector->arity;
  e_Ref list = nil;
  for (; 0 < n; --n)
    list = cons (args[n - 1], list);
  return list;
}

static e_Method makeList_methods[] = {
  { "__printOn/1", makeList_print_on },
  {NULL}
};
static e_Script makeList_script;

static e_Ref makeList = { &makeList_script };


static void
flush_line (FILE *in)
{
  for (;;)
    {
      int c = peek_char (in);
      if (isspace (c))
	read_char (in);
      if ('\n' == c)
	break;
    }
}

static void
skip_blanks (FILE *in)
{
 recurse:
  while (isspace (peek_char (in)))
    read_char (in);
  if (';' == peek_char (in))
    {		/* skip comments, too */
      int c;
      do {
	c = read_char (in);
      } while (EOF != c && '\n' != c);
      goto recurse;
    }
}

static e_Ref read (FILE *in);

static int
is_symbol_terminator (int c)
{
  return EOF == c || NULL != strchr ("();\" \t\r\n", c);
}

static e_Ref
make_symbol (const char *name)
{
  return e_make_cstring (e_intern (e_string_copy (name)));
}

#define is_symbol e_is_cstring

static INLINE const char *
symbol_name (e_Ref ref)
{
  if (!is_symbol (ref))
    e_throw_pair ("Not a symbol", ref);
  return ref.data.cstring;	/* TODO: don't go into the guts like this */
}


/* Read a symbol or number. */
static e_Ref
read_atom (FILE *in, int c)
{
  char token[100];
  char *scan = token;
  *scan++ = (char) c;
  while (!is_symbol_terminator (peek_char (in))) 
    {
      if (token + sizeof token <= scan + 1)
	e_throw_cstring ("Token too long");
      *scan++ = (char) read_char (in);
    }
  *scan = '\0';
  {	/* try to convert it to a fixnum */
    char *end;
    int number = (errno = 0, strtol (token, &end, 10));
    if (end == scan)
      {
	if (ERANGE == errno)
	  e_throw_errno ();
	return e_make_fixnum (number);
      }
  }
  {	/* try to convert it to a float64 */
    char *end;
    double number = (errno = 0, strtod (token, &end));
    if (end == scan)
      {
	if (ERANGE == errno)
	  e_throw_errno ();
	return e_make_float64 (number);
      }
  }
  return make_symbol (token);
}

static e_Ref
read_hash (FILE *in)
{
  int c;
  c = read_char (in);
  if (EOF == c)
    e_throw_cstring ("Unexpected EOF in input");
  if ('\\' != c)
    e_throw_pair ("Unexpected character in input", e_make_char (c));
  c = read_char (in);
  if (EOF == c)
    e_throw_cstring ("Unexpected EOF in input");
  return e_make_char (c);
}

/*
  A list has the syntax:
  list ::= '(' expr* ')'
*/
static e_Ref 
rest_of_list (FILE *in)
{
  e_Ref head = read (in);
  skip_blanks (in);
  {
    int c = peek_char (in);
    if (EOF == c) 
      e_throw_cstring ("Unexpected EOF in list");
    if (')' == c) 
      {
	read_char (in);
	return cons (head, nil);
      } 
    return cons (head, rest_of_list (in));
  }
}

static e_Ref 
read_list (FILE *in, int c)
{
  skip_blanks (in);
  c = peek_char (in);
  if (EOF == c) 
    e_throw_cstring ("Unexpected EOF in list");
  if (')' == c) 
    {
      read_char (in);
      return nil;
    } 
  return rest_of_list (in);
}

static e_Ref keyword_begin;
static e_Ref keyword_define;
static e_Ref keyword_eq;
static e_Ref keyword_if;
static e_Ref keyword_lambda;
static e_Ref keyword_quote;

static e_Ref 
read (FILE *in)
{
  int c;
  skip_blanks (in);
  c = read_char (in);
  if (EOF == c)
    return e_null;
  switch (c) 
    {
    case '\'':
      return cons (keyword_quote, cons (read (in), nil));
    case '(':	
      return read_list (in, c);
    case ')':	
      e_throw_cstring ("')' without matching '('"); 
      return nil;
    case '#':
      return read_hash (in);
    default:
      if (strchr ("\"#[]{}", c)) 
	e_throw_cstring ("Character reserved for future extensions");
      return read_atom (in, c);
    }
}


static e_Ref not_found;

static e_Ref
lookup (e_Ref symbol, e_Ref env)
{
  e_Ref rest = env;
  for (; is_pair (rest); rest = pair_cdr (rest))
    {
      e_Ref value = e_call_2 (pair_car (rest), &do_get, symbol, not_found);
      if (! e_same (not_found, value))
	return value;
    }
  e_throw_pair ("Unbound variable", symbol);
  return e_null;		/* appease the compiler */
}

static void
define (e_Ref env, e_Ref variable, e_Ref value)
{
  e_call_2 (car (env), &do_put, variable, value);
}


static e_Ref eval (e_Ref expr, e_Ref env);

static e_Ref
eval_sequence (e_Ref exprs, e_Ref env)
{
  if (!is_pair (exprs))
    return nil;

  for (;;)
    {
      if (!is_pair (pair_cdr (exprs)))
	return eval (pair_car (exprs), env);
      eval (pair_car (exprs), env);
      exprs = pair_cdr (exprs);
    }
}


static e_Script closure_script;

e_def_type_predicate (is_closure, closure_script)

static e_Ref 
closure_print_on (e_Ref self, e_Ref *args) 
{
  e_Ref out = args[0];
  e_print (out, e_make_cstring ("<closure>"));
  return e_null;
}

static e_Ref
closure_exec (e_Ref self, e_Selector *selector, e_Ref *args)
{
  int n = selector->arity;
  if (selector->verb != e_mangle ("run", n))
    e_throw_pair ("Closures only understand `run'", self);
  if (n != list_length (self.data.refs[1]))
    e_throw_pair ("Wrong number of arguments", self);
  {
    e_Ref flexmap = e_make_flexmap (n);
    e_Ref env = cons (flexmap, self.data.refs[0]);
    e_Ref rest = self.data.refs[1];
    int i = 0;
    for (; is_pair (rest); rest = pair_cdr (rest))
      define (env, pair_car (rest), args[i++]);
    return eval_sequence (self.data.refs[2], env);
  }
}

static e_Method closure_methods[] = {
  { "__printOn/1", closure_print_on },
  {NULL}
};

static e_Ref
make_closure (e_Ref env, e_Ref params, e_Ref body)
{
  e_Ref result, *data;
  data = e_malloc (3 * sizeof data[0]);
  data[0] = env;
  data[1] = params;
  data[2] = body;
  result.script = &closure_script;
  result.data.refs = data;
  return result;
}


static int
list_to_array (e_Ref **result, e_Ref list)
{
  int n = list_length (list);
  *result = e_make_array (n);
  {
    int i = 0;
    e_Ref rest = list;
    for (; is_pair (rest); rest = pair_cdr (rest))
      (*result)[i++] = pair_car (rest);
  }
  return n;
}

static e_Ref
apply (e_Ref object, e_Ref verb, e_Ref arg_list)
{
  e_Ref *args;
  int arity = list_to_array (&args, arg_list);
  e_Selector selector;
  e_make_selector (&selector, symbol_name (verb), arity);
  return e_call (object, &selector, args);
}

static e_Ref
eval_each (e_Ref exprs, e_Ref env)
{
  if (!is_pair (exprs))
    return nil;
  return cons (eval (pair_car (exprs), env),
	       eval_each (pair_cdr (exprs), env));
}

static e_Ref
eval (e_Ref expr, e_Ref env)
{
  /* Written in if/then/else style to keep all the Lisp junk here in
     lisp.c (we don't want this stuff in the elib scripts). */

  if (e_is_fixnum (expr))
    return expr;

  if (is_symbol (expr))
    return lookup (expr, env);

  if (is_pair (expr))
    {
      e_Ref first = pair_car (expr);
      e_Ref rest = pair_cdr (expr);

      if (e_same (keyword_quote, first))
	return car (rest);

      /* TODO: we need a way to make recursive definitions.
	 Best if we do it the E way, with promises. */
      if (e_same (keyword_define, first))
	{
	  e_Ref value = eval (car (cdr (rest)), env);
	  define (env, car (rest), value);
	  return value;
	}

      if (e_same (keyword_lambda, first))
	return make_closure (env, car (rest), cdr (rest));

      if (e_same (keyword_begin, first))
	return eval_sequence (rest, env);

      if (e_same (keyword_if, first))
	{
	  e_Ref test = car (rest);
	  e_Ref then = car (cdr (rest));
	  e_Ref els  = car (cdr (cdr (rest)));
	  return eval (e_same (e_false, eval (test, env)) ? els : then, 
		       env);
	}

      if (e_same (keyword_eq, first))
	return e_make_boolean (e_same (car (rest), car (cdr (rest))));

      return apply (eval (first, env), 
		    car (rest),
		    eval_each (cdr (rest), env));
    }

  if (e_is_char (expr))
    return expr;

  if (e_is_float64 (expr))
    return expr;

  e_throw_pair ("Don't know how to eval", expr);
  return e_null;		/* appease the compiler */
}


static e_Ref
load (FILE *in, e_Ref env)
{
  e_Ref value = e_null;
  for (;;) 
    {
      e_Ref expr = read (in);
      if (e_is_null (expr))
	return value;
      e_println (e_stdout, expr); /* just for debugging for now */
      value = eval (expr, env);
    }
}

static e_Ref safe_env;

static e_Ref
import (const char *filename)
{
  e_Ref result = e_null;
  FILE *fp = fopen (filename, "r");
  if (NULL == fp)
    e_throw_errno ();
  else
    {
      int escaping = 0;
      e_TRY (frame)
	{
	  result = load (fp, safe_env);
	  e_POP_TRY (frame);
	}
      e_CATCH (frame)
	escaping = 1;

      fclose (fp);
      if (escaping)
	e_throw (e_thrown_problem);
    }
  return result;
}

static e_Ref
import_run (e_Ref self, e_Ref *args)
{
  e_Ref arg = args[0];
  if (!is_symbol (arg))
    e_throw_pair ("Bad argument type", arg);
  return import (symbol_name (arg));
}


static e_Ref globals;

static void
read_eval_print_loop (FILE *in, e_Ref out, e_Ref err)
{
  for (;;) 
    {
      e_Ref expr = read (in);
      if (e_is_null (expr))
	break;
      flush_line (in);
      {
	e_Ref value;
	e_TRY (frame)
	  {
	    value = eval (expr, globals);
	    e_POP_TRY (frame);
	  }
	e_CATCH (frame)
	  {
	    e_println (err, e_thrown_problem);
	    continue;
	  }
	e_println (out, value);
      }
    }
}

static void
def_safe (const char *name, e_Ref value)
{
  define (safe_env, make_symbol (name), value);
}

static void
set_up (void)
{
  e_make_script (&makeList_script, makeList_exec, makeList_methods);
  e_make_script (&nil_script, NULL, nil_methods);
  e_make_script (&pair_script, NULL, pair_methods);
  e_make_script (&closure_script, closure_exec, closure_methods);

  e_make_selector (&do_get, "get", 2);
  e_make_selector (&do_put, "put", 2);

  not_found = e_make_cstring ("not found");
  keyword_begin  = make_symbol ("begin");
  keyword_define = make_symbol ("define");
  keyword_eq     = make_symbol ("==");
  keyword_lambda = make_symbol ("lambda");
  keyword_if     = make_symbol ("if");
  keyword_quote  = make_symbol ("quote");

  safe_env = cons (e_make_flexmap (10), nil);
  def_safe ("null", e_null);
  def_safe ("false", e_false);
  def_safe ("true", e_true);
  def_safe ("stdout", e_stdout);
  def_safe ("list", makeList);
  def_safe ("import", 
	    make_primitive ("<import>", "run/1", import_run));
  def_safe ("makeFlexMap", 
	    make_primitive ("<makeFlexMap>", "run/0", makeFlexMap_run));
  def_safe ("exit", 
	    make_primitive ("<exit>", "run/0", exit_run));

  globals = cons (e_make_flexmap (10), safe_env);
}

int 
main (int argc, char **argv)
{
  e_set_up ();
  if (2 < argc)
    e_throw_cstring ("Too many command-line arguments");
  if (2 == argc)
    {
      if (0 == strcmp ("--replay", argv[1]))
	replay_mode = 1;
      else
	e_throw_cstring ("Unknown command-line argument");
    }
  set_up ();
  read_eval_print_loop (stdin, e_stdout, e_stdout);
  return 0;
}
