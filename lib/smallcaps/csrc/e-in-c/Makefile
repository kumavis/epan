CFLAGS := -Wall -g2

cfiles := invoke.c prim.c intern.c
ofiles := invoke.o prim.o intern.o

all: lisp.exe test.exe 

lisp.exe: $(ofiles) lisp.o
	$(CC) -o lisp $(ofiles) lisp.o -lgc -lm

test.exe: $(ofiles) test.o
	$(CC) -o test $(ofiles) test.o -lgc

invoke.o: invoke.c elib.h
prim.o: prim.c elib.h elib_private.h
intern.o: intern.c elib.h
test.o: test.c elib.h
lisp.o: lisp.c elib.h

clean:
	rm -f test.exe lisp.exe *.o

regress:
	./check-test.sh test-result ./test 
	./check-test.sh regress-basics ./lisp --replay <regress-basics