#include<iomanip>
#include<iostream>
#include<fstream>
#include<sys/time.h>
#include<omp.h>
using namespace std;

struct pixel {
  float r;
  float g;
  float b;
};

const float F0 = 0.02f;
const float F1 = 0.30f;

const int N = 100;        // number of sweeps over data
const int TILE = 1000;


void filter(pixel *src_img, pixel *dst_img, unsigned num_pixels) {
#pragma omp parallel for 
  for (unsigned int i = 1; i < num_pixels - 1; i++) {
    float v0 = (src_img[i - 1].r / src_img[i].g + (F0 + F1 * F1) *
		src_img[i + 1].b) / (F1 * src_img[i + 1].b);
    float v1 = v0 - F1 * src_img[i + 1].b;
    
    dst_img[i].r = (src_img[i - 1].r * v0 - src_img[i].g * F1 * v1);
    dst_img[i].g  = (src_img[i].g * F1 * (1.0f - v1) - src_img[i - 1].r);
    dst_img[i].b = v0;
  }
}

/* no cross-iteration reuse */ 
void filter_no_reuse(pixel *src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int i = 0; i < num_pixels; i++) {
    float v0 = (src_img[i].r / src_img[i].g + (F0 + F1 * F1) *
		src_img[i].b) / (F1 * src_img[i].b);
    float v1 = v0 - F1 * src_img[i].b;
    dst_img[i].r = (src_img[i].r * v0 - src_img[i].g * F1 * v1);
    dst_img[i].g  = (src_img[i].g * F1 * (1.0f - v1) - src_img[i].r);
    dst_img[i].b = v0;
  }
}


/* no cross-iteration reuse; tiled  */ 
void filter_tiled(pixel *src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) 
    for (unsigned int m = 0; m < N; m++) 
      for (unsigned int tt = t; tt < t + TILE; tt++) {
	float v0 = (src_img[tt].r / src_img[tt].b + (F0 + F1 * F1) *
		    src_img[tt].b) / (F1 * src_img[tt].b);
	float v1 = v0 - F1 * src_img[tt].b;
	dst_img[tt].r = (src_img[tt].r * v0 - src_img[tt].b * F1 * v1);
	dst_img[tt].g  = (src_img[tt].b * F1 * (1.0f - v1) - src_img[tt].r);
	dst_img[tt].b = v0;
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

  if (argc < 3) {
    cout << "usage: ./img_filter num_pixels threads" << endl;
    exit(0);
  }
  unsigned num_pixels = atoi(argv[1]);
  unsigned threads = atoi(argv[2]);

  pixel *src_img = (pixel *) malloc(sizeof(pixel) * num_pixels);
  pixel *dst_img = (pixel *) malloc(sizeof(pixel) * num_pixels);

  
  for (unsigned i = 0; i < num_pixels; i++) {
    src_img[i].r = 1.5f;
    src_img[i].g = (i + 1) * 0.3f;
    src_img[i].b = 1.5f;
  }

  omp_set_num_threads(threads);
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  // for (int i = 0; i < 1; i++) 
  //   filter(src_img, dst_img, num_pixels);
  filter_tiled(src_img, dst_img, num_pixels);
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);

  cout << "Filtering ..." << endl;
  printf("compute time: %.3f s\n", runtime);
  printf("%3.5f,%3.5f,%3.5f\n", dst_img[17].r, dst_img[17].g, dst_img[17].b);  

  return 0;
}
