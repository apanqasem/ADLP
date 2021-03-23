include ../../Makefile.conf

TARGETS = nbody nbody_adlp_AoS nbody_adlp_SoA nbody_Grouped nbody_adlp_Grouped nbody_DA nbody_adlp_AoS2 nbody_adlp 
all: $(TARGETS)

nbody: nbody.cpp
nbody_adlp_AoS: nbody_adlp_AoS.cpp
nbody_adlp_SoA: nbody_adlp_SoA.cpp
nbody_Grouped: nbody_Grouped.cpp
nbody_adlp_Grouped: nbody_adlp_Grouped.cpp
nbody_DA: nbody_DA.cpp
nbody_adlp_AoS2: nbody_adlp_AoS2.cu 
nbody_adlp: nbody_adlp.cpp 

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

%: %.cu
	$(NVCC) -o $@ $(CUDA_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
