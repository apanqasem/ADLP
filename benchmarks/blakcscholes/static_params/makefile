include ../../Makefile.conf

TARGETS = blackscholes blackscholes_adlp_AoS blackscholes_adlp_SoA
all: $(TARGETS)

blackscholes_adlp_AoS: blackscholes_adlp_AoS.cpp
blackscholes_adlp_SoA: blackscholes_adlp_SoA.cpp
blackscholes: blackscholes.cpp

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
