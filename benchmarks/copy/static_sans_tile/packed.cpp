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
unsigned PACK;
unsigned R_OFFSET;
unsigned G_OFFSET;
unsigned B_OFFSET;


const int N = 20;   // number of sweeps over data
unsigned long TILE;

const float F0 = 0.02f;
const float F1 = 0.30f;

void filter(float *src_img, pixel *dst_img, unsigned num_pixels) {
  int pack_num = 0;
  unsigned tiles = 0;
  unsigned int j = 0;
  unsigned size_of_pack = PACK * FIELDS;
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int m = 0; m < N; m++) {
      j = tiles * TILE * FIELDS;
#pragma omp parallel for 
      for (unsigned int tt = 0; tt < TILE; tt++) {
	dst_img[tt + t].r = src_img[j + tt] * F1; 
	dst_img[tt + t].g  = src_img[j + tt] * F0;  
	dst_img[tt + t].b = src_img[j + tt + PACK * 2] * F1;
      }
    }
    tiles++;
  }
}


void filter(float *src_img, float *dst_img, unsigned num_pixels) {
  int pack_num = 0;
  unsigned tiles = 0;
  unsigned int j = 0;
  unsigned size_of_pack = PACK * FIELDS;
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int m = 0; m < N; m++) {
      j = tiles * TILE * FIELDS;
#pragma omp parallel for 
      for (unsigned int tt = 0; tt < TILE; tt++) {
	dst_img[j + tt] = src_img[j + tt] * F1; 
	dst_img[j + tt + PACK]  = src_img[j + tt] * F0;  
	dst_img[j + tt + PACK * 2] = src_img[j + tt + PACK * 2] * F1;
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

  unsigned tiles = 0;
  for (unsigned int t = 0, j = 0; t < num_pixels; t = t + TILE) {
    j = (t / PACK) * PACK * FIELDS; 
      //    j = t * FIELDS; 
    //    j = tiles * TILE * FIELDS;
    for (unsigned int tt = t; tt < t + TILE; tt++) {
      src_img_ca[j] = 1.5f; 
      src_img_ca[j + PACK] = (tt + 1) * 0.3f;
      src_img_ca[j + PACK * 2] = tt * 2.1f; 
      if ((tt + 1) % PACK == 0)
	j = ((tt + 1)/ PACK) * PACK * FIELDS; 
	//	j = (tt + 1) * FIELDS;
      else 
	j++;
    }
    tiles++;
  }
  
  omp_set_num_threads(threads);
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  //  filter(src_img_ca, dst_img, num_pixels);
  filter(src_img_ca, dst_img_ca, num_pixels);
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);

  printf("compute time: %.3f s\n", runtime);
  //  printf("%3.5f,%3.5f,%3.5f\n", dst_img[17].r, dst_img[17].g, dst_img[17].b);  
  printf("%3.5f,%3.5f,%3.5f\n", dst_img_ca[17], dst_img_ca[17 + PACK], dst_img_ca[17 + PACK * 2]);  

  return 0;
}
