#include<iomanip>
#include<iostream>
#include<fstream>
#include<sys/time.h>
#include<omp.h>

using namespace std;

struct img {
  float* r;
  float* g;
  float* b;
};

struct pixel {
  float r;
  float g;
  float b;
};

const unsigned FIELDS = 3;
const int N = 20;                           // number of sweeps over data

unsigned PACK;
unsigned long TILE;

const float F0 = 0.02f;
const float F1 = 0.30f;

void filter(float *src_img, pixel *dst_img, unsigned num_pixels) {
  int pack_num = 0;
  unsigned tiles = 0;
  unsigned int j = 0;
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int m = 0; m < N; m++) {
      j = tiles * TILE * FIELDS;
      j = t;
#pragma omp parallel for
      for (unsigned int tt = 0; tt < TILE; tt++) { 
	dst_img[tt + t].r = src_img[(tt + t) * 3] * F1; 
	dst_img[tt + t].g = src_img[((tt + t) * 3)] * F0;  
	dst_img[tt + t].b = src_img[((tt + t) * 3) + 2] * F1;
      }
    }
    tiles++;
  }
}


void filter(float *src_img, float *dst_img, unsigned num_pixels) {
  int pack_num = 0;
  unsigned tiles = 0;
  unsigned int j = 0;
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int m = 0; m < N; m++) {
      j = tiles * TILE * FIELDS;
      j = t;
#pragma omp parallel for
      for (unsigned int tt = 0; tt < TILE; tt++) { 
	dst_img[(tt + t) * 3] = src_img[(tt + t) * 3] * F1; 
	dst_img[((tt + t) * 3) + 1] = src_img[((tt + t) * 3)] * F0;  
	dst_img[((tt + t) * 3) + 2] = src_img[((tt + t) * 3) + 2] * F1;
      }
    }
    tiles++;
  }
}


int main(int argc, char *argv[]) {

  if (argc < 4) {
    cout << "usage: ./img_filter num_pixels threads TILE PACK" << endl;
    exit(0);
  }
  unsigned long num_pixels = atoi(argv[1]);
  unsigned threads = atoi(argv[2]);
  TILE = atoi(argv[3]);
  PACK = atoi(argv[4]);
  
  float *src_img_ca;
  src_img_ca = (float *) malloc(sizeof(float) * num_pixels * FIELDS);
  float *dst_img_ca = (float *) malloc(sizeof(float) * num_pixels * FIELDS);
  
  pixel *dst_img = (pixel *) malloc(sizeof(pixel) * num_pixels);
  for (unsigned int t = 0, j = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int tt = t, j = t; tt < t + TILE; tt++, j = j + 3) {
      src_img_ca[j] = 1.5f; 
      src_img_ca[j + 1] = (tt + 1) * 0.3f;
      src_img_ca[j + 2] = tt * 2.1f; 
    }
  }
  
  omp_set_num_threads(threads);
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  //  filter(src_img_ca, dst_img, num_pixels);
  filter(src_img_ca, dst_img_ca, num_pixels);
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);

  cout << "Filtering ..." << endl;
  printf("compute time: %.3f s\n", runtime);
  //  printf("%3.5f,%3.5f,%3.5f\n", dst_img[17].r, dst_img[17].g, dst_img[17].b);  
  printf("%3.5f,%3.5f,%3.5f\n", dst_img_ca[51], dst_img_ca[51 + 1], dst_img_ca[51 + 2]);  

  return 0;
}
