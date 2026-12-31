CXX=g++
CPPFLAGS=-g -Wall
COMMONOBJS=game.o board2d.o chkuser.o file.o gamefile.o lists.o ratings.o sendmail.o strutl.o

all: lyngk

lyngk: lyngk_main.o lyngk.o $(COMMONOBJS)
	$(CXX) $(CPPFLAGS) $^ -o $@

lyngk_test: tests/lyngk_test.cpp lyngk.cpp lyngk.h $(COMMONOBJS)
	$(CXX) $(CPPFLAGS) -O2 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=2 tests/lyngk_test.cpp lyngk.cpp $(COMMONOBJS) -o $@

test: lyngk_test
	./lyngk_test

.c.o:
	$(CC) $(CFLAGS) $(INCLUDES) -c $<  -o $@

.PHONY:	clean test
clean:
	rm -f lyngk lyngk_test *.o *~ \#*

