/* Copyright 2003 Darius Bacon under the terms of the MIT X license
   found at http://www.opensource.org/licenses/mit-license.html */

#include <errno.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "elib.h"

static e_Selector do_read_line;
static e_Selector do_read_char;
static e_Selector do_peek_char;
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
do_exit (e_Ref self, e_Ref *args)
{
  exit (0);
  return e_null;
}

static e_Ref
makeFlexMap_run (e_Ref self, e_Ref *args)
{
  return e_make_flexmap (5);
}


static e_Ref e_stdin;

static e_Script reader_script;

static INLINE e_Ref
e_make_reader (FILE *fp)
{
  e_Ref ref;
  ref.script = &reader_script;
  ref.data.file_ptr = fp;
  return ref;
}

static e_Ref
reader_print_on (e_Ref self, e_Ref *args)
{
  e_print (args[0], e_make_cstring ("<reader>"));
  return e_null;
}

static e_Ref
reader_read_char (e_Ref self, e_Ref *args)
{
  int chr = getc (self.data.file_ptr);
  if (EOF != chr)
    return e_make_char (chr);
  if (ferror (self.data.file_ptr))
    e_throw_errno ();
  return e_null;
}

static e_Ref
reader_peek_char (e_Ref self, e_Ref *args)
{
  FILE *fp = self.data.file_ptr;
  int chr = getc (fp);
  if (EOF != chr)
    {
      ungetc (chr, fp);
      return e_make_char (chr);
    }
  if (ferror (self.data.file_ptr))
    e_throw_errno ();
  return e_null;
}

static e_Ref
reader_read_line (e_Ref self, e_Ref *args)
{
  char line[1024];
  if (NULL != fgets (line, sizeof line, self.data.file_ptr))
    return e_make_cstring (e_string_copy (line));
  if (ferror (self.data.file_ptr))
    e_throw_errno ();
  return e_null;
}

static e_Method reader_methods[] = {
  { "readChar/0", reader_read_char },
  { "peekChar/0", reader_peek_char },
  { "readLine/0", reader_read_line },
  { "__printOn/1", reader_print_on },
  {NULL}
};


/* TODO: make this parallel e_get_char() */
static INLINE int
char_value (e_Ref chr)
{
  if (e_is_null (chr))
    return EOF;
  if (! e_is_char (chr))
    e_throw_pair ("Not a character", chr);
  return chr.data.chr;
}

static INLINE int
read_char (e_Ref in)
{
  return char_value (e_call_0 (in, &do_read_char));
}

static INLINE int
peek_char (e_Ref in)
{
  return char_value (e_call_0 (in, &do_peek_char));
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
skip_blanks (e_Ref in)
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

static e_Ref read (e_Ref in);

static int
is_symbol_terminator (int c)
{
  return EOF == c || NULL != strchr ("();\" \t\n", c);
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
read_atom (e_Ref in, int c)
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
  {	/* try to convert it to a number */
    char *end;
    int number = (errno = 0, strtol (token, &end, 10));
    if (end == scan)
      {
	if (ERANGE == errno)
	  e_throw_errno ();
	return e_make_fixnum (number);
      }
    else
      return make_symbol (token);
  }
}

/*
  A list has the syntax:
  list ::= '(' expr* ')'
*/
static e_Ref 
rest_of_list (e_Ref in)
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
read_list (e_Ref in, int c)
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

static e_Ref keyword_quote;
static e_Ref keyword_define;
static e_Ref keyword_lambda;
static e_Ref keyword_begin;
static e_Ref keyword_if;

static e_Ref 
read (e_Ref in)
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

      return apply (eval (first, env), 
		    car (rest),
		    eval_each (cdr (rest), env));
    }

  e_throw_pair ("Don't know how to eval", expr);
  return e_null;		/* appease the compiler */
}


static e_Ref
load (e_Ref in, e_Ref env)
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
	  e_Ref in = e_make_reader (fp);
	  result = load (in, safe_env);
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
importer_print_on (e_Ref self, e_Ref *args)
{
  e_print (args[0], e_make_cstring ("<import>"));
  return e_null;
}

static e_Ref
importer_run (e_Ref self, e_Ref *args)
{
  e_Ref arg = args[0];
  if (!is_symbol (arg))
    e_throw_pair ("Bad argument type", arg);
  return import (symbol_name (arg));
}

static e_Method importer_methods[] = {
  { "__printOn/1", importer_print_on },
  { "run/1", importer_run },
  {NULL}
};
static e_Script importer_script;

static e_Ref importer = { &importer_script };



static e_Ref globals;

static void
repl (e_Ref in, e_Ref out, e_Ref err)
{
  for (;;) 
    {
      e_Ref expr = read (in);
      if (e_is_null (expr))
	break;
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
  e_make_script (&importer_script, NULL, importer_methods);
  e_make_script (&reader_script, NULL, reader_methods);
  e_make_script (&nil_script, NULL, nil_methods);
  e_make_script (&pair_script, NULL, pair_methods);
  e_make_script (&closure_script, closure_exec, closure_methods);

  e_make_selector (&do_read_line, "readLine", 0);
  e_make_selector (&do_read_char, "readChar", 0);
  e_make_selector (&do_peek_char, "peekChar", 0);
  e_make_selector (&do_get, "get", 2);
  e_make_selector (&do_put, "put", 2);

  e_stdin = e_make_reader (stdin);
  not_found = e_make_cstring ("not found");
  keyword_quote = make_symbol ("quote");
  keyword_define = make_symbol ("define");
  keyword_lambda = make_symbol ("lambda");
  keyword_begin = make_symbol ("begin");
  keyword_if = make_symbol ("if");

  safe_env = cons (e_make_flexmap (10), nil);
  def_safe ("null", e_null);
  def_safe ("false", e_false);
  def_safe ("true", e_true);

  def_safe ("list", makeList);
  def_safe ("import", importer);

  def_safe ("makeFlexMap", 
	    make_primitive ("<makeFlexMap>", "run/0", makeFlexMap_run));
  def_safe ("exit", 
	    make_primitive ("<exit>", "run/0", do_exit));

  globals = cons (e_make_flexmap (10), safe_env);
}

int 
main (int argc, char **argv)
{
  e_set_up ();
  set_up ();
  repl (e_stdin, e_stdout, e_stderr);
  return 0;
}
