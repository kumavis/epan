#!/bin/sh
expected=$1 &&
shift &&
"$@" >actual 2>&1 &&
diff $expected actual
