include ../../Makefile.conf

TARGETS = nbody nbody_adlp
all: $(TARGETS)

nbody: nbody.cpp
nbody_adlp: nbody_adlp.cpp

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

clean:
	rm -rf *.o nbody nbody_adlp
