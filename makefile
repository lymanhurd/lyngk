CXX=g++
CPPFLAGS=-g -Wall
HEADERS=$(wildcard *.h)
COMMONOBJS=game.o board2d.o chkuser.o file.o gamefile.o lists.o ratings.o sendmail.o strutl.o

all: lyngk

lyngk: lyngk_main.o lyngk.o $(COMMONOBJS)
	$(CXX) $(CPPFLAGS) $^ -o $@

# Rebuild everything when a header changes, as the classes are shared.
%.o: %.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) -c $< -o $@

lyngk_test: tests/lyngk_test.cpp lyngk.cpp $(HEADERS) $(COMMONOBJS)
	$(CXX) $(CPPFLAGS) -O2 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=2 tests/lyngk_test.cpp lyngk.cpp $(COMMONOBJS) -o $@

test: lyngk_test lyngk
	./lyngk_test
	sh tests/server_test.sh ./lyngk

.PHONY:	clean test
clean:
	rm -f lyngk lyngk_test *.o *~ \#*

