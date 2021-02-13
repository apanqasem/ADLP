include ../../Makefile.conf

TARGETS = img_filter img_filter_aos img_filter_soa
all: $(TARGETS)

img_filter_adlp: img_filter_aos.cpp
img_filter_adlp: img_filter_soa.cpp
img_filter: img_filter.cpp

%: %.cpp
	$(CXX) -o $@ $(CXX_FLAGS) $<

clean:
	rm -rf *.o $(TARGETS) 
