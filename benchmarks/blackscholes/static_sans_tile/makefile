include ../../Makefile.conf

TARGETS = blackscholes blackscholes_adlp_AoS blackscholes_adlp_SoA \
          blackscholes_gpu blackscholes_gpu_adlp_AoS blackscholes_gpu_adlp_SoA blackscholes_adlp
all: $(TARGETS)

blackscholes_adlp_AoS: blackscholes_adlp_AoS.cpp
blackscholes_adlp_SoA: blackscholes_adlp_SoA.cpp
blackscholes: blackscholes.cpp
blackscholes_gpu: blackscholes_gpu.cu
blackscholes_gpu_adlp_AoS: blackscholes_gpu_adlp_AoS.cu
blackscholes_gpu_adlp_SoA: blackscholes_gpu_adlp_SoA.cu
blackscholes_adlp: blackscholes_adlp.cpp

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

%: %.cu
	$(NVCC) -o $@ $(CUDA_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
