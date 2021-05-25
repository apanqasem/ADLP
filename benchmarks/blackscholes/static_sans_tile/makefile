include ../../Makefile.conf

TARGETS = blackscholes blackscholes_adlp_AoS blackscholes_adlp_SoA \
          blackscholes_gpu blackscholes_gpu_adlp_AoS blackscholes_gpu_adlp_SoA \
          blackscholes_adlp blackscholes_adlp_gpu \
          blackscholes_gpu_AoS \
          blackscholes_gpu_ca \

all: $(TARGETS)

blackscholes_adlp_AoS: blackscholes_adlp_AoS.cpp
blackscholes_adlp_SoA: blackscholes_adlp_SoA.cpp
blackscholes: blackscholes.cpp
blackscholes_gpu: blackscholes_ca.h blackscholes_gpu.cu
blackscholes_gpu_ca: blackscholes_gpu_ca.cu
blackscholes_gpu_AoS: blackscholes_gpu_AoS.cu
blackscholes_gpu_adlp_AoS: blackscholes_gpu_adlp_AoS.cu
blackscholes_gpu_adlp_SoA: blackscholes_gpu_adlp_SoA.cu
blackscholes_adlp: blackscholes_adlp.cpp
blackscholes_adlp_gpu: blackscholes_adlp_gpu.cu

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

%: %.cu
	$(NVCC) -o $@ $(CUDA_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
