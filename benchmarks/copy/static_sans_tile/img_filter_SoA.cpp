#include<iomanip>
#include<iostream>
#include<fstream>
#include<sys/time.h>

using namespace std;

struct pixel {
  float *r;
  float *g;
  float *b;
};

const float F0 = 0.02f;
const float F1 = 0.30f;

void copy(pixel src_img, pixel dst_img, unsigned num_pixels) {
  for (unsigned int i = 0; i < num_pixels; i++) {
    dst_img.r[i] = src_img.r[i];
    dst_img.g[i] = src_img.g[i];
    dst_img.b[i] = src_img.b[i];
  }
}

void dump(const char *filename, pixel *img, unsigned num_pixels) {
  ofstream outfile;
  outfile.open(filename);
  outfile << fixed << setprecision(2); 
  for (unsigned int i = 0; i < num_pixels; i++) {
    outfile << img[i].r << ",";
    outfile << img[i].g << ",";
    outfile << img[i].b << endl;
  }
  outfile.close();
  return;
}

int main(int argc, char *argv[]) {

  if (argc < 2) {
    cout << "usage: ./img_filter num_pixels" << endl;
    exit(0);
  }
  unsigned num_pixels = atoi(argv[1]);

  pixel src_img;
  pixel dst_img;
  src_img.r = (float *) malloc(sizeof(float) * num_pixels);
  src_img.g = (float *) malloc(sizeof(float) * num_pixels);
  src_img.b = (float *) malloc(sizeof(float) * num_pixels);

  dst_img.r = (float *) malloc(sizeof(float) * num_pixels);
  dst_img.g = (float *) malloc(sizeof(float) * num_pixels);
  dst_img.b = (float *) malloc(sizeof(float) * num_pixels);

  
  for (unsigned i = 0; i < num_pixels; i++) {
    src_img.r[i] = 1.5f;
    src_img.g[i] = (i + 1) * 0.3f;
    src_img.b[i] = 1.5f;
  }
  
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  for (unsigned i = 0; i < 10; i++) {
    copy(src_img, dst_img, num_pixels);
  }
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);

  cout << "Filtering ..." << endl;
  printf("compute time: %.3f s\n", runtime);
  printf("%3.5f,%3.5f,%3.5f\n", dst_img.r[17], dst_img.g[17], dst_img.b[17]);  

  return 0;
}
