/* Copyright 2003 Darius Bacon under the terms of the MIT X license
   found at http://www.opensource.org/licenses/mit-license.html */

#include <ctype.h>
#include <limits.h>
#include <math.h>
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

static INLINE int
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


static INLINE int
fixnum_value (e_Ref ref)
{
  if (!e_is_fixnum (ref))
    e_throw_pair ("Not a small integer", ref);
  return ref.data.fixnum;
}

#define MAX_CHAR 255		/* XXX unicode */

static INLINE int
char_value (e_Ref ref)
{
  if (!e_is_char (ref))
    e_throw_pair ("Not a char", ref);
  return ref.data.chr;
}

static e_Ref 
char_add (e_Ref self, e_Ref *args) 
{
  int sum = self.data.chr + fixnum_value (args[0]);
  if (sum < 0 || MAX_CHAR < sum)
    e_throw_cstring ("Out of range");
  return e_make_char (sum);
}

static e_Ref 
char_subtract (e_Ref self, e_Ref *args) 
{
  if (e_is_fixnum (args[0]))
    {
      int diff = self.data.chr - fixnum_value (args[0]);
      if (diff < 0 || MAX_CHAR < diff)
	e_throw_cstring ("Out of range");
      return e_make_char (diff);
    }
  else if (e_is_char (args[0]))
    {
      int diff = self.data.chr - char_value (args[0]);
      return e_make_fixnum (diff);
    }
  else
    {
      e_throw_pair ("Bad argument type", args[0]);
      return e_null;
    }
}

static e_Ref 
char_as_integer (e_Ref self, e_Ref *args) 
{
  return e_make_fixnum (self.data.chr);
}

static e_Ref 
char_compare_to (e_Ref self, e_Ref *args) 
{
  int a = self.data.chr;
  int b = char_value (args[0]);
  return e_make_fixnum (a - b);
}

static e_Ref 
char_escaped (e_Ref self, e_Ref *args) 
{
  const char *result = NULL;
  int c = self.data.chr;
  switch (c)
    {
    case '\b': result = "\\b"; break;
    case '\t': result = "\\t"; break;
    case '\n': result = "\\n"; break;
    case '\f': result = "\\f"; break;
    case '\r': result = "\\r"; break;
    case '\"': result = "\\\""; break;
    case '\'': result = "\\'"; break;
    case '\\': result = "\\\\"; break;
    default:
      {
	char buf[20];
	if (c < 32 || 255 < c)
	  sprintf (buf, "\\u%x", c);
	else
	  sprintf (buf, "%c", c);
	result = e_string_copy (buf);
      }
    }
  return e_make_cstring (result);
}

static e_Ref 
char_max (e_Ref self, e_Ref *args) 
{
  e_Ref arg = args[0];
  return self.data.chr < char_value (arg) ? arg : self;
}

static e_Ref 
char_min (e_Ref self, e_Ref *args) 
{
  e_Ref arg = args[0];
  return self.data.chr < char_value (arg) ? self : arg;
}

static e_Ref 
char_next (e_Ref self, e_Ref *args) 
{
  int c = self.data.chr + 1;
  if (MAX_CHAR < c)
    c = MAX_CHAR;		/* XXX throw error instead? */
  return e_make_char (c);
}

static e_Ref 
char_previous (e_Ref self, e_Ref *args) 
{
  int c = self.data.chr - 1;
  if (c < 0)
    c = 0;
  return e_make_char (c);
}

static e_Ref 
char_print_on (e_Ref self, e_Ref *args) 
{
  e_print (args[0], e_make_cstring ("'"));
  e_print (args[0], char_escaped (self, NULL));
  e_print (args[0], e_make_cstring ("'"));
  return e_null;
}

static e_Method char_methods[] = {
  { "__printOn/1", char_print_on },
  { "add/1", char_add },
  { "asInteger/0", char_as_integer },
  { "escaped/0", char_escaped },
  { "max/1", char_max },
  { "min/1", char_min },
  { "next/0", char_next },
  { "previous/0", char_previous },
  { "subtract/1", char_subtract },
  { "compareTo/1", char_compare_to },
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
identity (e_Ref self, e_Ref *args)
{
  return self;
}

typedef long long int int64;	/* GCC specific */

/* Return the number of bits in the two's complement representation of
   'a' that differ from its sign bit. */
static int
bit_count (int a)
{
  int n = 0;
  int bit = (0 <= a);
  while ((a >> 1) != a)		/* XXX unportable */
    {
      if (bit == (a & 1))
	++n;
      a >>= 1;
    }
  return n;
}

/* Return the number of bits in the minimal two's complement
   representation of 'a', excluding its sign bit. */
static int
bit_length (int a)
{
  int n = 0;
  while ((a >> 1) != a)		/* XXX unportable */
    {
      a >>= 1;
      ++n;
    }
  return n;
}

#define def_fixnum0(name, expr)  \
  static e_Ref                   \
  name (e_Ref self, e_Ref *args) \
  {                              \
    int a = self.data.fixnum;    \
    return expr;                 \
  }

static e_Ref 
fixnum_abs (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  if (INT_MIN == a)
    e_throw_cstring ("no bignums yet");
  return e_make_fixnum (abs (a));
}

static e_Ref 
fixnum_above_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (a > 0);
}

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
fixnum_approx_divide (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b = fixnum_value (args[0]);
  return e_make_float64 ((double)a / b);
}

static e_Ref
fixnum_as_char (e_Ref self, e_Ref *args)
{
  int a = self.data.fixnum;
  if (a < 0 || MAX_CHAR < a)
    e_throw_cstring ("Out of range");
  return e_make_char (a);
}

def_fixnum0 (fixnum_as_float64, e_make_float64 (a))

static e_Ref 
fixnum_at_least_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (a >= 0);
}

static e_Ref 
fixnum_at_most_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (a <= 0);
}

static e_Ref 
fixnum_below_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (a < 0);
}

def_fixnum0 (fixnum_bit_count, e_make_fixnum (bit_count (a)))
def_fixnum0 (fixnum_bit_length, e_make_fixnum (bit_length (a)))

static e_Ref 
fixnum_but_not (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b = fixnum_value (args[0]);
  return e_make_fixnum (a & ~b);
}

static e_Ref 
fixnum_compare_to (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b = fixnum_value (args[0]);
  return e_make_fixnum (a < b ? -1 : a == b ? 0 : 1);
}

static e_Ref 
fixnum_floor_divide (e_Ref self, e_Ref *args) 
{
  int64 numerator = self.data.fixnum;
  int other = fixnum_value (args[0]);
  /* XXX implementation-defined behavior of the '/' operator */
  if (other < 0) 
    {
      if (numerator >= 0)
	/* 5 _/ -3 == -2 */
	/* (5 - 1 - -3).truncDivide(3) == -2 */
	numerator = numerator - 1 - other;
      /* else -5 _/ -3 == (-5).truncDivide(-3) == 1 */
    } 
  else 
    {
      if (numerator < 0)
	/* -5 _/ 3 == -2 */
	/* (-5 + 1 - 3).truncDivide(3) == -2 */
	numerator = numerator + 1 - other;
      /* else 5 _/ 3 == 5.truncDivide(3) == 1 */
    }
  return e_make_fixnum (numerator / other);
}

static e_Ref 
fixnum_is_zero (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  return e_make_boolean (0 == a);
}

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

static e_Ref 
fixnum_print_on (e_Ref self, e_Ref *args) 
{
  char buffer[22];
  sprintf (buffer, "%d", self.data.fixnum);
  e_print (args[0], e_make_cstring (e_string_copy (buffer)));
  return e_null;
}

static int
gcd (int a, int b)
{
  /* FIXME: handles negatives? */
  while (0 != b)
    {
      int c = a % b;
      a = b;
      b = c;
    }
  return abs (a);		/* XXX could this ever be INT_MIN? */
}

static e_Ref 
fixnum_gcd (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b = fixnum_value (args[0]);
  return e_make_fixnum (gcd (a, b));
}

static e_Ref 
fixnum_get_lowest_set_bit (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int result;
  if (0 == a)
    result = -1;
  else
    {
      result = 0;
      for (; 0 == (a & 1); a >>= 1)
	++result;
    }
  return e_make_fixnum (result);
}

static e_Ref 
fixnum_is_NaN (e_Ref self, e_Ref *args) 
{
  return e_false;
}

static e_Ref 
fixnum_max (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b = fixnum_value (args[0]);
  return a < b ? args[0] : self;
}

static e_Ref 
fixnum_min (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int b = fixnum_value (args[0]);
  return a < b ? self : args[0];
}

static e_Ref 
fixnum_mod (e_Ref self, e_Ref *args) 
{
  /* XXX java/lang/IntegerSugar.java uses longs here for some reason */
  int a = self.data.fixnum;
  int other = fixnum_value (args[0]);
  int result = a % other;
  if (((other < 0) != (result < 0)) && 0 != result) 
    result += other;
  return e_make_fixnum (result);
  /*
    Should be equivalent, but is more expensive 
            return subtract(self,
                            multiply(floorDivide(self, o).intValue(),
                                     o));
  */
}

static e_Ref 
fixnum_mod_inverse (e_Ref self, e_Ref *args) 
{
  e_throw_cstring ("XXX unimplemented method");
  return e_null;
}

static e_Ref 
fixnum_mod_pow (e_Ref self, e_Ref *args) 
{
  e_throw_cstring ("XXX unimplemented method");
  return e_null;
}

static e_Ref 
fixnum_negate (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  if (INT_MIN == a)
    e_throw_cstring ("no bignums yet");
  return e_make_fixnum (-a);
}

static e_Ref 
fixnum_next (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int result = a + 1;
  if (0 < a && result < 0)
    e_throw_cstring ("XXX bignum result");
  return e_make_fixnum (result);
}

def_fixnum0 (fixnum_not, e_make_fixnum (~a))

static e_Ref 
fixnum_or (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int other = fixnum_value (args[0]);
  return e_make_fixnum (a | other);
}

static e_Ref 
fixnum_pow (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int other = fixnum_value (args[0]);
  if (other < 0)
    e_throw_cstring ("Negative exponent");
  {
    double p = pow (a, other);
    int result = (int)p;
    if (result != p)
      e_throw_cstring ("XXX bignum result");
    return e_make_fixnum (result);
  }
}

static e_Ref 
fixnum_previous (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int result = a - 1;
  if (a < 0 && 0 < result)
    e_throw_cstring ("XXX bignum result");
  return e_make_fixnum (result);
}

static e_Ref 
fixnum_remainder (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int other = fixnum_value (args[0]);
  return e_make_fixnum (a % other);
}

enum { int_bits = 32 };

static e_Ref 
shift_left (int a, int count)
{
  int result;
  if (0 <= count)
    {
      result = a << count;
      if (int_bits <= count || a != (result >> count))
	e_throw_cstring ("XXX bignum result");
    }
  else
    {
      if (int_bits <= -count)
	result = a >> (int_bits-1);
      else
	result = a >> (-count);
      /* XXX this claims result = floor(a / (2**n)):
	 http://java.sun.com/j2se/1.4.2/docs/api/java/math/BigInteger.html
	 rather than rounding to -infinity */
    }
  return e_make_fixnum (result);
}

static e_Ref 
fixnum_shift_left (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int other = fixnum_value (args[0]);
  return shift_left (a, other);
}

static e_Ref 
fixnum_shift_right (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int other = fixnum_value (args[0]);
  if (INT_MIN == other)
    e_throw_cstring ("XXX bignum result");
  return shift_left (a, -other);
}

static e_Ref 
fixnum_signum (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int result = (a < 0 ? -1 : 0 == a ? 0 : 1);
  return e_make_fixnum (result);
}

static e_Ref 
fixnum_to_byte_array (e_Ref self, e_Ref *args) 
{
  e_throw_cstring ("XXX unimplemented method");
  return e_null;
}

/* Pre: buffer is big enough to hold any n converted in radix, 
        and 2 <= radix <= 36. */
static void
unparse_int (char *buffer, int n, unsigned radix)
{
  unsigned u = n < 0 ? -n : n;
  if (n < 0)
    *buffer++ = '-';
  {
    char stack[32], *sp = stack + 32;

    /* First compute the digits in reverse order: */
    if (u == 0)
      *--sp = '0';
    else 
      for (; u != 0; u /= radix) 
	{
	  unsigned digit = u % radix;
	  *--sp = (digit < 10 ? '0' + digit : 'A' - 10 + digit);
	}

    /* Now stick them in the buffer: */
    memcpy (buffer, sp, (stack + 32) - sp);
    buffer [(stack + 32) - sp] = '\0';
  }
}

static e_Ref 
fixnum_to_string (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int radix = fixnum_value (args[0]);
  if (!(2 <= radix && radix <= 36))
    e_throw_pair ("Unsupported radix", args[0]);
  {
    char buf [66];		/* assuming ints have <= 64 bits */
    unparse_int (buf, a, radix);
    return e_make_cstring (e_string_copy (buf));
  }  
}

static e_Ref 
fixnum_to_string64 (e_Ref self, e_Ref *args) 
{
  e_throw_cstring ("XXX unimplemented method");
  return e_null;
}

static e_Ref 
fixnum_trunc_divide (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int other = fixnum_value (args[0]);
  return e_make_fixnum (a / other);
}

static e_Ref 
fixnum_xor (e_Ref self, e_Ref *args) 
{
  int a = self.data.fixnum;
  int other = fixnum_value (args[0]);
  return e_make_fixnum (a ^ other);
}

static e_Method fixnum_methods[] = {
  { "aboveZero/0", fixnum_above_zero },
  { "abs/0", fixnum_abs },
  { "add/1", fixnum_add },
  { "approxDivide/1", fixnum_approx_divide },
  { "asChar/0", fixnum_as_char },
  { "asFloat64/0", fixnum_as_float64 },
  { "atLeastZero/0", fixnum_at_least_zero },
  { "atMostZero/0", fixnum_at_most_zero },
  { "belowZero/0", fixnum_below_zero },
  { "bitCount/0", fixnum_bit_count },
  { "bitLength/0", fixnum_bit_length },
  { "butNot/1", fixnum_but_not },
  { "ceil/0", identity },
  { "compareTo/1", fixnum_compare_to },
  { "floor/0", identity },
  { "floorDivide/1", fixnum_floor_divide },
  { "gcd/1", fixnum_gcd },
  { "getLowestSetBit/0", fixnum_get_lowest_set_bit },
  { "isNaN/0", fixnum_is_NaN },
  { "isZero/0", fixnum_is_zero },
  { "max/1", fixnum_max },
  { "min/1", fixnum_min },
  { "mod/1", fixnum_mod },
  { "modInverse/1", fixnum_mod_inverse },
  { "modPow/2", fixnum_mod_pow },
  { "multiply/1", fixnum_multiply },
  { "negate/0", fixnum_negate },
  { "next/0", fixnum_next },
  { "not/0", fixnum_not },
  { "or/1", fixnum_or },
  { "pow/1", fixnum_pow },
  { "previous/0", fixnum_previous },
  { "remainder/1", fixnum_remainder },
  { "round/0", identity },
  { "shiftLeft/1", fixnum_shift_left },
  { "shiftRight/1", fixnum_shift_right },
  { "signum/0", fixnum_signum },
  { "subtract/1", fixnum_subtract },
  { "toByteArray/0", fixnum_to_byte_array },
  { "toString/1", fixnum_to_string },
  { "toString64/0", fixnum_to_string64 },
  { "truncDivide/1", fixnum_trunc_divide },
  { "truncate/0", identity },
  { "xor/1", fixnum_xor },
  { "__printOn/1", fixnum_print_on },
  {NULL}
};
e_Script e__fixnum_script;


static INLINE double
float64_value (e_Ref ref)
{
  if (!e_is_float64 (ref))
    e_throw_pair ("Not a float64", ref);
  return ref.data.float64[0];
}

static e_Ref 
float64_abs (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (fabs (a));
}

static e_Ref 
float64_ceil (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (ceil (a));
}

static e_Ref 
float64_cos (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (cos (a));
}

static e_Ref 
float64_exp (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (exp (a));
}

static e_Ref 
float64_floor (e_Ref self, e_Ref *args) 
{
  /* FIXME: return an integer object (see also ceil(), etc.) */
  double a = self.data.float64[0];
  return e_make_float64 (floor (a));
}

static e_Ref 
float64_acos (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (acos (a));
}

static e_Ref 
float64_asin (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (asin (a));
}

static e_Ref 
float64_atan (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (atan (a));
}

static e_Ref 
float64_atan2 (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (atan2 (a, float64_value (args[0])));
}

static e_Ref 
float64_pow (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (pow (a, float64_value (args[0])));
}

static e_Ref 
float64_log (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (log (a));
}

static e_Ref 
float64_round (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (round (a));
}

static e_Ref 
float64_sin (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (sin (a));
}

static e_Ref 
float64_sqrt (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (sqrt (a));
}

static e_Ref 
float64_tan (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (tan (a));
}

static e_Ref 
float64_truncate (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (trunc (a));
}

static e_Ref 
float64_negate (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (-a);
}

static e_Ref 
float64_max (e_Ref self, e_Ref *args) 
{
  /* FIXME: what's the result if they're incomparable? */
  double a = self.data.float64[0];
  double b = float64_value (args[0]);
  return a < b ? args[0] : self;
}

static e_Ref 
float64_min (e_Ref self, e_Ref *args) 
{
  /* FIXME: what's the result if they're incomparable? */
  double a = self.data.float64[0];
  double b = float64_value (args[0]);
  return a < b ? self : args[0];
}

static e_Ref 
float64_add (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (a + float64_value (args[0]));
}

static e_Ref 
float64_subtract (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (a - float64_value (args[0]));
}

static e_Ref 
float64_multiply (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (a * float64_value (args[0]));
}

static e_Ref 
float64_approx_divide (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_float64 (a / float64_value (args[0]));
}

static e_Ref 
float64_compare_to (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  double b = float64_value (args[0]);
  double result = 0;
  if (a < b)
    result = -1;
  else if (a == b)
    result = 0;
  else if (a > b)
    result = 1;
  else
    e_throw_cstring ("FIXME look up how to represent incomparables");
  return e_make_float64 (result);
}

static e_Ref 
float64_is_zero (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_boolean (0 == a);
}

static e_Ref 
float64_below_zero (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_boolean (a < 0);
}

static e_Ref 
float64_above_zero (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_boolean (a > 0);
}

static e_Ref 
float64_at_most_zero (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_boolean (a <= 0);
}

static e_Ref 
float64_at_least_zero (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_boolean (a >= 0);
}

static e_Ref 
float64_print_on (e_Ref self, e_Ref *args) 
{
  char buffer[22];
  sprintf (buffer, "%.16g", *self.data.float64); /* FIXME: must have decimal */
  e_print (args[0], e_make_cstring (e_string_copy (buffer)));
  return e_null;
}

static e_Ref 
float64_floor_divide (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  double b = float64_value (args[0]);
  double q = floor (a / b);
  int result = (int) q;
  if (result != q)
    e_throw_cstring ("XXX bignum result");
  return e_make_fixnum (result);
}

/* looks relevant: 
   http://herbert.the-little-red-haired-girl.org/html/glibc/libc_14.html
   http://www.die.net/doc/linux/include/math.h 
*/

static e_Ref 
float64_is_infinite (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_boolean (isinf (a)); /* XXX unportable */
}

static e_Ref 
float64_is_NaN (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  return e_make_boolean (isnan (a)); /* XXX unportable */
}

static e_Ref 
float64_mod (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  double b = float64_value (args[0]);
  double q = floor (a / b);
  double r = a - b * q;
  return e_make_float64 (r);
}

static e_Ref 
float64_mod_pow (e_Ref self, e_Ref *args) 
{
  e_throw_cstring ("XXX unimplemented method");
  return e_null;
}

static e_Ref 
float64_next (e_Ref self, e_Ref *args) 
{
  e_throw_cstring ("XXX unimplemented method");
  return e_null;
}

static e_Ref 
float64_previous (e_Ref self, e_Ref *args) 
{
  e_throw_cstring ("XXX unimplemented method");
  return e_null;
}

static e_Ref 
float64_remainder (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  double b = float64_value (args[0]);
  double r = fmod (a, b);
  int result = (int) r;
  if (result != (double)result)
    e_throw_cstring ("XXX bignum result");
  return e_make_fixnum (result);
}

static e_Ref 
float64_trunc_divide (e_Ref self, e_Ref *args) 
{
  double a = self.data.float64[0];
  double b = float64_value (args[0]);
  double q = a / b;
  int result = (int) q;
  if (result != (double)result)
    e_throw_cstring ("XXX bignum result");
  return e_make_fixnum (result);
}

static e_Method float64_methods[] = {
  { "aboveZero/0", float64_above_zero },
  { "abs/0", float64_abs },
  { "acos/0", float64_acos },
  { "add/1", float64_add },
  { "approxDivide/1", float64_approx_divide },
  { "asin/0", float64_asin },
  { "atLeastZero/0", float64_at_least_zero },
  { "atMostZero/0", float64_at_most_zero },
  { "atan/0", float64_atan },
  { "atan2/1", float64_atan2 },
  { "belowZero/0", float64_below_zero },
  { "ceil/0", float64_ceil },
  { "compareTo/1", float64_compare_to },
  { "cos/0", float64_cos },
  { "exp/0", float64_exp },
  { "floor/0", float64_floor },
  { "floorDivide/1", float64_floor_divide },
  { "isInfinite/0", float64_is_infinite },
  { "isNaN/0", float64_is_NaN },
  { "isZero/0", float64_is_zero },
  { "log/0", float64_log },
  { "max/1", float64_max },
  { "mod/1", float64_mod },
  { "modPow/2", float64_mod_pow },
  { "min/1", float64_min },
  { "multiply/1", float64_multiply },
  { "negate/0", float64_negate },
  { "next/0", float64_next },
  { "pow/1", float64_pow },
  { "round/0", float64_round },
  { "previous/0", float64_previous },
  { "remainder/1", float64_remainder },
  { "sin/0", float64_sin },
  { "sqrt/0", float64_sqrt },
  { "subtract/1", float64_subtract },
  { "tan/0", float64_tan },
  { "truncDivide/1", float64_trunc_divide },
  { "truncate/0", float64_truncate },
  { "__printOn/1", float64_print_on },
  {NULL}
};
e_Script e__float64_script;


static e_Script problem_script;

static e_Ref 
problem_print_on (e_Ref self, e_Ref *args) 
{
  e_Ref out = args[0];
  e_print (out, e_make_cstring ("<problem "));
  e_print (out, self.data.refs[0]);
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
  e_make_script (&e__float64_script, NULL, float64_methods);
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
