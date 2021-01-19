GCC = g++
CXX_FLAGS = -I. -w --std=c++17 

TESTS = test0 test1

all: $(TESTS) 

%: %.cpp adlp.h adlp.cpp
	$(GCC) -o $@ $(CXX_FLAGS) $<

img_filter: adlp.h adlp.cpp img_filter_adlp.cpp img_filter.cpp
	$(GCC) -o img_filter $(CXX_FLAGS) img_filter.cpp
	$(GCC) -o img_filter_adlp $(CXX_FLAGS) img_filter_adlp.cpp

clean:
	rm -rf *.o $(TESTS) img_filter img_filter_adlp
