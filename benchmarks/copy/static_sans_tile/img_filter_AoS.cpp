#include<iomanip>
#include<iostream>
#include<fstream>
#include<sys/time.h>

using namespace std;

struct pixel {
  float r;
  float g;
  float b;
};

const float F0 = 0.02f;
const float F1 = 0.30f;

void copy(pixel *src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int i = 0; i < num_pixels; i++) {
    dst_img[i].r = src_img[i].r; 
    dst_img[i].g = src_img[i].g;
    dst_img[i].b = src_img[i].b;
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
  
  pixel *src_img = (pixel *) malloc(sizeof(pixel) * num_pixels);
  pixel *dst_img = (pixel *) malloc(sizeof(pixel) * num_pixels);

  
  for (unsigned i = 0; i < num_pixels; i++) {
    src_img[i].r = 1.5f;
    src_img[i].g = (i + 1) * 0.3f;
    src_img[i].b = 1.5f;
  }
  
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  for (unsigned i = 0; i < 10; i++) 
    copy(src_img, dst_img, num_pixels);
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);

  cout << "Filtering ..." << endl;
  printf("compute time: %.3f s\n", runtime);
  printf("%3.5f,%3.5f,%3.5f\n", dst_img[17].r, dst_img[17].g, dst_img[17].b);  

  return 0;
}
