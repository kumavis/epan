cfiles := PrimBool.cpp \
	  PrimChar16.cpp \
	  PrimDouble.cpp \
	  PrimNull.cpp \
	  PrimString.cpp \
	  Script.cpp \
	  SmallInteger.cpp \
	  TextWriter.cpp \
	  VTable.cpp \
	  enative.cpp

ofiles := PrimBool.o \
	  PrimChar16.o \
	  PrimDouble.o \
	  PrimNull.o \
	  PrimString.o \
	  Script.o \
	  SmallInteger.o \
	  TextWriter.o \
	  VTable.o \
	  enative.o

enative.exe: $(ofiles)
	g++ -o enative.exe $(ofiles)

PrimBool.o: PrimBool.cpp
	g++ -c $<

PrimChar16.o: PrimChar16.cpp
	g++ -c $<

PrimDouble.o: PrimDouble.cpp
	g++ -c $<

PrimNull.o: PrimNull.cpp
	g++ -c $<

PrimString.o: PrimString.cpp
	g++ -c $<

Script.o: Script.cpp
	g++ -c $<

SmallInteger.o: SmallInteger.cpp
	g++ -c $<

TextWriter.o: TextWriter.cpp
	g++ -c $<

VTable.o: VTable.cpp
	g++ -c $<

enative.o: enative.cpp
	g++ -c $<

clean:
	rm -f enative.exe *.o
