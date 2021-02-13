include ../../Makefile.conf

TARGETS = img_filter img_filter_aos img_filter_soa
all: $(TARGETS)

img_filter: img_filter.cpp
img_filter_aos: img_filter_aos.cpp
img_filter_soa: img_filter_soa.cpp

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
