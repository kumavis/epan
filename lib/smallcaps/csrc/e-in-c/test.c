/* Copyright 2003 Darius Bacon under the terms of the MIT X license
   found at http://www.opensource.org/licenses/mit-license.html */

#include "elib.h"

static e_Selector do_add;
static e_Selector do_wrong;

int 
main (int argc, char **argv)
{
  e_set_up ();
  e_make_selector (&do_add, "add", 1);
  e_make_selector (&do_wrong, "wrong", 1);

  {
    e_TRY (frame)
      {
	e_print (e_stdout, e_make_cstring ("Hello, world!\n"));
	e_POP_TRY (frame);
      }
    e_EXCEPT (frame)
      e_println (e_stderr, e_thrown_problem);
  }
  {
    e_TRY (frame)
      {
	e_call_1 (e_stdout, &do_wrong, e_make_cstring ("Hello, world!\n"));
	e_POP_TRY (frame);
      }
    e_EXCEPT (frame)
      e_println (e_stderr, e_thrown_problem);
  }
  {
    e_TRY (frame)
      {
	e_println (e_stdout,
		   e_call_1 (e_make_fixnum (2), &do_add, e_make_fixnum (3)));
	e_POP_TRY (frame);
      }
    e_EXCEPT (frame)
      e_println (e_stderr, e_thrown_problem);
  }
  {
    e_TRY (frame)
      {
	e_println (e_stdout,
		   e_call_1 (e_make_fixnum (2000000000),
			     &do_add, 
			     e_make_fixnum (2000000000)));
	e_POP_TRY (frame);
      }
    e_EXCEPT (frame)
      e_println (e_stderr, e_thrown_problem);
  }

  return 0;
}
