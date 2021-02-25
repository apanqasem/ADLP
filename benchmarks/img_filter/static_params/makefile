include ../../Makefile.conf

TARGETS = img_filter img_filter_adlp_AoS img_filter_adlp_SoA
all: $(TARGETS)

img_filter_adlp_AoS: img_filter_adlp_AoS.cpp
img_filter_adlp_SoA: img_filter_adlp_SoA.cpp
img_filter: img_filter.cpp

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
