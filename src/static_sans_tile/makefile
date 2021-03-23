GCC = g++
CXX_FLAGS = -I. -w --std=c++17 -march=native -O3

TESTS = test0 test1 test2

all: $(TESTS) 

%: %.cpp adlp.h adlp.cpp
	$(GCC) -o $@ $(CXX_FLAGS) $<

clean:
	rm -rf *.o $(TESTS) 
