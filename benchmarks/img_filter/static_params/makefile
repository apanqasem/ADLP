include ../../Makefile.conf

TARGETS = img_filter img_filter_adlp_AoS img_filter_adlp_SoA img_filter_adlp
all: $(TARGETS)

img_filter_adlp_AoS: img_filter_adlp_AoS.cpp
img_filter_adlp_SoA: img_filter_adlp_SoA.cpp
img_filter: img_filter.cpp 
img_filter: img_filter_adlp.cpp

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
