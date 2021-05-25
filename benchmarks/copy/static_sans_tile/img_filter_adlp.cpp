#include<iomanip>
#include<iostream>
#include<fstream>
#include <sys/time.h>
#include<static_sans_tile/adlp.h>

using namespace std;

struct pixel {
  float r;
  float g;
  float b;
};

const int PACK = __PACK;
const int STRIDE = __STRIDE;

using Img = ADLP<PACK, STRIDE, float,float,float>;
const int r = 0, g = 1, b = 2;

const float F0 = 0.02f;
const float F1 = 0.30f;

/* 
 * copy between two ADLPs with the same type  
 */
static void copy(Img& src_img, Img&dst_img) {
  unsigned n = src_img.getNumObjects();
  int fields = src_img.getNumFields();
  for (unsigned int i = 0; i < n; i++) {
    float val = src_img.get<float>(i, r);
    dst_img.set(i, r, val);
    val = src_img.get<float>(i, g);
    dst_img.set(i, g, val);
    val = src_img.get<float>(i, b);
    dst_img.set(i, b, val);
  }
}

// static void filter(Img& src_img, Img& dst_img) {
//   unsigned n = src_img.getNumObjects();
//   for (unsigned int i = 0; i < n; i++) {
//     dst_img.set(i, 0, src_img.get<float>(i - 1, 0) * v0 - src_img.get<float>(i, 1) * F1 * v1);
//     dst_img.set(i, 1, src_img.get<float>(i, 1) * F1 * (1.0f - v1) - src_img.get<float>(i - 1, 0));
//     dst_img.set(i + 1, 2, v0);
//   }
//   return;
// }

static void dump(const char *filename, Img& img, unsigned num_pixels) {
  ofstream outfile;
  outfile.open(filename);
  int fields = img.getNumFields();
  outfile << fixed << setprecision(2);
  for (unsigned int i = 0; i < num_pixels; i++) {
    for (unsigned int j = 0; j < fields; j++) {      
      outfile << img.get<float>(i,j);
      if (j < fields - 1)
	outfile << ",";
    }
    outfile << endl;
  }
  outfile.close();
  return;
}

int main(int argc, char *argv[]) {

  if (argc < 2) {
    cout << "usage: ./img_filter_adlp_aos num_pixels" << endl;
    exit(0);
  }
  unsigned num_pixels = atoi(argv[1]);
  
  Img dst_img(num_pixels);
  Img src_img(num_pixels); 
  

  for (unsigned i = 0; i < num_pixels; i++) {
    src_img.set(i, r, 1.5f);
    src_img.set(i, g, (i + 1) * 0.3f);
    src_img.set(i, b, 1.5f);
  }
  
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  for (unsigned i = 0; i < 10; i++) 
    copy(src_img, dst_img);
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);

  cout << "Filtering ..." << endl;
  printf("compute time: %.3f s\n", runtime);
  printf("%3.5f,%3.5f,%3.5f\n", dst_img.get<float>(17,r), dst_img.get<float>(17,g),
	 dst_img.get<float>(17, b));

  return 0;
}
