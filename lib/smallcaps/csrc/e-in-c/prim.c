/* Copyright 2003 Darius Bacon under the terms of the MIT X license
   found at http://www.opensource.org/licenses/mit-license.html */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "elib.h"
#include "elib_private.h"


e_Selector e_do_print;
e_Selector e_do_println;
e_Selector e_do_print_on;


static e_Ref
null_print_on (e_Ref self, e_Ref *args)
{
  e_print (args[0], e_make_cstring ("null"));
  return e_null;
}

static e_Method null_methods[] = {
  { "__printOn/1", null_print_on },
  {NULL}
};
e_Script e__null_script;

e_Ref e_null = { &e__null_script };


static e_Ref
cstring_size (e_Ref self, e_Ref *args)
{
  const char *string = self.data.cstring;
  return e_make_fixnum (strlen (string));
}

static e_Ref 
cstring_print_on (e_Ref self, e_Ref *args) 
{
  e_print (args[0], self);
  return e_null;
}

static e_Method cstring_methods[] = {
  { "size/0", cstring_size },
  { "__printOn/1", cstring_print_on },
  {NULL}
};
e_Script e__cstring_script;


static e_Ref 
boolean_print_on (e_Ref self, e_Ref *args) 
{
  e_Ref string = e_make_cstring (self.data.fixnum ? "true" : "false");
  e_print (args[0], string);
  return e_null;
}

static int
boolean_value (e_Ref ref)
{
  if (!e_is_boolean (ref))
    e_throw_pair ("Not a boolean", ref);
  return ref.data.fixnum;
}

static e_Ref 
boolean_not (e_Ref self, e_Ref *args) 
{
  return e_make_boolean (1 - self.data.fixnum);
}

static e_Ref 
boolean_or (e_Ref self, e_Ref *args) 
{
  return e_make_boolean (self.data.fixnum | boolean_value (args[0]));
}

static e_Ref 
boolean_xor (e_Ref self, e_Ref *args) 
{
  return e_make_boolean (self.data.fixnum ^ boolean_value (args[0]));
}

static e_Ref 
boolean_and (e_Ref self, e_Ref *args) 
{
  return e_make_boolean (self.data.fixnum & boolean_value (args[0]));
}

static e_Ref 
boolean_pick (e_Ref self, e_Ref *args) 
{
  return args[1 - self.data.fixnum];
}

static e_Method boolean_methods[] = {
  { "__printOn/1", boolean_print_on },
  { "not/0", boolean_not },
  { "and/1", boolean_and },
  { "or/1", boolean_or },
  { "xor/1", boolean_xor },
  { "pick/2", boolean_pick },
  {NULL}
};
e_Script e__boolean_script;

e_Ref e_true, e_false;


static e_Ref 
char_print_on (e_Ref self, e_Ref *args) 
{
  e_print (args[0], self);
  return e_null;
}

static e_Method char_methods[] = {
  { "__printOn/1", char_print_on },
  {NULL}
};
e_Script e__char_script;


static e_Ref
writer_print (e_Ref self, e_Ref *args)
{
  FILE *fp = self.data.file_ptr;
  e_Ref arg = args[0];

  if (&e__cstring_script == arg.script)
    fprintf (fp, "%s", arg.data.cstring);
  else if (&e__char_script == arg.script)
    fprintf (fp, "%c", arg.data.chr);
  else
    e_print_on (args[0], self);

  return e_null;
}

static e_Ref
writer_println (e_Ref self, e_Ref *args)
{
  writer_print (self, args);
  e_print (self, e_make_cstring ("\n"));
  return e_null;
}

static e_Ref
writer_print_on (e_Ref self, e_Ref *args)
{
  e_print (args[0], e_make_cstring ("<writer>"));
  return e_null;
}

static e_Method writer_methods[] = {
  { "print/1", writer_print },
  { "println/1", writer_println },
  { "__printOn/1", writer_print_on },
  {NULL}
};
e_Script e__writer_script;

e_Ref e_stdout;
e_Ref e_stderr;


static e_Ref 
fixnum_add (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b, sum;

  if (! e_get_fixnum (&b, args[0])) 
    e_throw_pair ("XXX Integral coercions not yet implemented", args[0]);

  sum = a + b;
  /* This depends on int being 2's complement with wraparound. */
  if (((sum ^ a) & (sum ^ b)) < 0)
    e_throw_cstring ("BigInteger not yet implemented");
  return e_make_fixnum (sum);
}

static e_Ref 
fixnum_subtract (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b, diff;

  if (! e_get_fixnum (&b, args[0])) 
    e_throw_pair ("XXX Integral coercions not yet implemented", args[0]);

  diff = a - b;
  /* This depends on int being 2's complement with wraparound. */
  if (((a ^ b) & (diff ^ a)) < 0)
    e_throw_cstring ("BigInteger not yet implemented");
  return e_make_fixnum (diff);
}

typedef long long int int64;	/* GCC specific */

static e_Ref 
fixnum_multiply (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b;
  if (! e_get_fixnum (&b, args[0])) 
    e_throw_pair ("XXX Integral coercions not yet implemented", args[0]);
  {
    int64 product = (int64) a * (int64) b;
    int ip = product;
    if (product != (int64) ip)
      e_throw_cstring ("BigInteger not yet implemented");
    return e_make_fixnum (ip);
  }
}

static e_Ref 
fixnum_compare_to (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b;
  if (! e_get_fixnum (&b, args[0])) 
    e_throw_pair ("XXX Integral coercions not yet implemented", args[0]);

  return e_make_fixnum (a < b ? -1 : a == b ? 0 : 1);
}

static e_Ref 
fixnum_is_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (0 == a);
}

static e_Ref 
fixnum_below_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (a < 0);
}

static e_Ref 
fixnum_above_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (a > 0);
}

static e_Ref 
fixnum_at_most_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (a <= 0);
}

static e_Ref 
fixnum_at_least_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (a >= 0);
}

static e_Ref 
fixnum_print_on (e_Ref self, e_Ref *args) 
{
  char buffer[22];
  sprintf (buffer, "%d", self.data.fixnum);
  e_print (args[0], e_make_cstring (e_string_copy (buffer)));
  return e_null;
}

static e_Method fixnum_methods[] = {
  { "add/1", fixnum_add },
  { "subtract/1", fixnum_subtract },
  { "multiply/1", fixnum_multiply },
  { "compareTo/1", fixnum_compare_to },
  { "isZero/0", fixnum_is_zero },
  { "belowZero/0", fixnum_below_zero },
  { "aboveZero/0", fixnum_above_zero },
  { "atMostZero/0", fixnum_at_most_zero },
  { "atLeastZero/0", fixnum_at_least_zero },
  { "__printOn/1", fixnum_print_on },
  {NULL}
};
e_Script e__fixnum_script;


static e_Script problem_script;

static e_Ref 
problem_print_on (e_Ref self, e_Ref *args) 
{
  e_Ref out = args[0];
  e_print (out, e_make_cstring ("<problem "));
  e_print_on (self.data.refs[0], out);
  e_print (out, e_make_cstring (": "));
  e_print_on (self.data.refs[1], out);
  e_print (out, e_make_cstring (">"));
  return e_null;
}

static e_Method problem_methods[] = {
  { "__printOn/1", problem_print_on },
  {NULL}
};

e_Ref
e_make_problem (const char *complaint, e_Ref irritant)
{
  e_Ref result, *data = e_malloc (2 * sizeof data[0]);
  data[0] = e_make_cstring (complaint);
  data[1] = irritant;
  result.script = &problem_script;
  result.data.refs = data;
  return result;
}


/* An array of refs is not itself an E object; we use it to implement
   collections. */

e_Ref *
e_make_array (int size)
{
  e_Ref *result = e_malloc (size * sizeof result[0]);
  int i;
  for (i = 0; i < size; ++i)
    result[i] = e_null;
  return result;
}

static e_Ref *
array_grow (e_Ref *array, int size, int new_size)
{
  e_Ref *result = e_malloc (new_size * sizeof result[0]);
  int i;
  for (i = 0; i < size; ++i)
    result[i] = array[i];
  for (; i < new_size; ++i)
    result[i] = e_null;
  return result;
}


e_Script e__flexmap_script;

typedef struct Flexmap_data Flexmap_data;
struct Flexmap_data {
  int size;			/* count of associations elements can hold */
  int occupancy;		/* count of associations stored */
  e_Ref *elements;
  /* Represents a mutable map 
     [elements[0] => elements[1], elements[2] => elements[3], ..., 
      elements[2*(occupancy-1)] => elements[2*(occupancy-1)+1]]
     No two of the keys listed above are the same.  
     Any remaining members of the elements array are null.
     (Obviously this representation won't scale up to serious use.)
   */
};

/* Return a pointer to the array element holding the value that 'key'
   maps to, if any; otherwise NULL. */
static e_Ref *
flexmap_find (e_Ref self, e_Ref key)
{
  Flexmap_data *data = (Flexmap_data *)self.data.other;
  int i;
  for (i = 0; i < data->occupancy; ++i)
    if (e_same (key, data->elements[2 * i]))
      return &data->elements[2 * i + 1];
  return NULL;
}

static e_Ref 
flexmap_print_on (e_Ref self, e_Ref *args) 
{
  e_Ref out = args[0];
  e_print (out, e_make_cstring ("<flexmap>"));
  return e_null;
}

static e_Ref 
flexmap_get_2 (e_Ref self, e_Ref *args) 
{
  e_Ref key = args[0];
  e_Ref other = args[1];
  e_Ref *pvalue = flexmap_find (self, key);
  return NULL != pvalue ? *pvalue : other;
}

static e_Ref 
flexmap_get_1 (e_Ref self, e_Ref *args) 
{
  e_Ref key = args[0];
  e_Ref *pvalue = flexmap_find (self, key);
  if (NULL != pvalue)
    return *pvalue;
  e_throw_pair ("Key not in FlexMap", key);
  return e_null;
}

static void
flexmap_grow (e_Ref flexmap, int new_size)
{
  Flexmap_data *data = (Flexmap_data *)flexmap.data.other;
  data->elements = array_grow (data->elements, data->size, 2 * new_size);
}

static e_Ref 
flexmap_put (e_Ref self, e_Ref *args) 
{
  e_Ref key = args[0];
  e_Ref value = args[1];
  e_Ref *pvalue = flexmap_find (self, key);
  if (NULL != pvalue)
    *pvalue = value;
  else 
    {
      Flexmap_data *data = (Flexmap_data *)self.data.other;
      if (data->occupancy == data->size)
	flexmap_grow (self, 2 * data->size);

      data->elements[2 * data->occupancy] = key;
      data->elements[2 * data->occupancy + 1] = value;
      data->occupancy++;
    }
  return e_null;
}

e_Ref
e_make_flexmap (int initial_size)
{
  e_Ref result;
  Flexmap_data *data = e_malloc (sizeof *data);
  data->size = initial_size;
  data->occupancy = 0;
  data->elements = e_make_array (2 * initial_size);
  result.script = &e__flexmap_script;
  result.data.other = data;
  return result;
}

static e_Method flexmap_methods[] = {
  { "__printOn/1", flexmap_print_on },
  { "get/2", flexmap_get_2 },
  { "get/1", flexmap_get_1 },
  { "put/2", flexmap_put },
  {NULL}
};


static void
set_up_prims (void)
{
  e_make_selector (&e_do_print_on, "__printOn", 1);
  e_make_selector (&e_do_print, "print", 1);
  e_make_selector (&e_do_println, "println", 1);

  e_make_script (&e__null_script, NULL, null_methods);
  e_make_script (&e__boolean_script, NULL, boolean_methods);
  e_make_script (&e__char_script, NULL, char_methods);
  e_make_script (&e__cstring_script, NULL, cstring_methods);
  e_make_script (&e__fixnum_script, NULL, fixnum_methods);
  e_make_script (&e__writer_script, NULL, writer_methods);
  e_make_script (&e__flexmap_script, NULL, flexmap_methods);
  e_make_script (&problem_script, NULL, problem_methods);

  e_stdout = e_make_writer (stdout);
  e_stderr = e_make_writer (stderr);

  e_true.script = &e__boolean_script;
  e_true.data.fixnum = 1;

  e_false.script = &e__boolean_script;
  e_false.data.fixnum = 0;
}

void
e_set_up (void)
{
  e_ctx = NULL;
  e__set_up_interner ();
  set_up_prims ();
}
