include ../../Makefile.conf

TARGETS = img_filter img_filter_aos img_filter_soa img_filter_adlp_AoS img_filter_adlp_SoA img_filter_adlp img_filter_gpu_adlp \
          img_filter_gpu_aos img_filter_gpu_soa \
          img_filter_gpu_AoS img_filter_gpu_adlp_SoA \
          img_filter_soa_many \
	  aos soa packed

all: $(TARGETS)

img_filter_adlp_AoS: img_filter_adlp_AoS.cpp
img_filter_adlp_SoA: img_filter_adlp_SoA.cpp
img_filter: img_filter.cpp 
img_filter_aos: img_filter_aos.cpp 
img_filter_soa: img_filter_soa.cpp 
img_filter_man: img_filter_soa_many.cpp 
img_filter_adlp: img_filter_adlp.cpp
img_filter_gpu_adlp: img_filter_gpu_adlp.cu
img_filter_gpu_aos: img_filter_gpu_aos.cu
img_filter_gpu_soa: img_filter_gpu_soa.cu
img_filter_gpu_adlp_AoS: img_filter_gpu_adlp_AoS.cu
img_filter_gpu_adlp_SoA: img_filter_gpu_adlp_SoA.cu
aos: aos.cpp
soa: soa.cpp
packed: packed.cpp

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) -fopenmp $<

%: %.cu
	$(NVCC) -o $@ $(CUDA_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
