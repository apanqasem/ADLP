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

void filter(pixel *src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int i = 1; i < num_pixels - 1; i++) {
    float v0 = (src_img[i - 1].r / src_img[i].g + (F0 + F1 * F1) *
		src_img[i + 1].b) / (F1 * src_img[i + 1].b);
    float v1 = v0 - F1 * src_img[i + 1].b;
    
    dst_img[i].r = (src_img[i - 1].r * v0 - src_img[i].g * F1 * v1);
    dst_img[i].g  = (src_img[i].g * F1 * (1.0f - v1) - src_img[i - 1].r);
    dst_img[i].b = v0;
  }
}

__global__ void filter(pixel *src_img, pixel *dst_img) {

  int tidx = threadIdx.x + blockDim.x * blockIdx.x;

  //  if (tidx < 10000000) {
    // float v0 = (src_img[tidx].r / src_img[tidx].g + (F0 + F1 * F1) *
    // 		src_img[tidx].b) / (F1 * src_img[tidx].b);
    // float v1 = v0 - F1 * src_img[tidx].b;
    
    // float rval = (src_img[tidx].r * v0 - src_img[tidx].g * F1 * v1);
    // float gval = (src_img[tidx].g * F1 * (1.0f - v1) - src_img[tidx].r);
    // dst_img[tidx].r = rval; 
    // dst_img[tidx].g = gval;  
    // dst_img[tidx].b = v0;
    
    float rval = src_img[tidx].r;
    float gval = src_img[tidx].g;
    float bval = src_img[tidx].b;
    
    dst_img[tidx].r = rval;
    dst_img[tidx].g = gval; 
    dst_img[tidx].b = bval;
    //  }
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

static void CudaTest(const char* const msg)
{
  cudaError_t e;
  cudaDeviceSynchronize();
  if (cudaSuccess != (e = cudaGetLastError())) {
    fprintf(stderr, "%s: %d\n", msg, e);
    fprintf(stderr, "CUDA ERROR: %s\n", cudaGetErrorString(e));
    exit(-1);
  }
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

  pixel *d_src_img, *d_dst_img;
  CudaTest("cuda malloc src img\n");
  cudaMalloc((void **) &d_src_img, sizeof(pixel) * num_pixels);
  cudaMalloc((void **) &d_dst_img, sizeof(pixel) * num_pixels);
  CudaTest("cuda malloc dst img\n");

  cudaMemcpy(d_src_img, src_img, sizeof(pixel) * num_pixels,cudaMemcpyHostToDevice);
  CudaTest("cuda copy src img\n");
    
  cout << "Filtering ..." << endl;
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  int blocksize = 512 ;
  int gridsize = (num_pixels + blocksize - 1) / blocksize; 
  filter<<<gridsize, blocksize>>>(d_src_img, d_dst_img); 
  cudaDeviceSynchronize();
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000.0 -
    (starttime.tv_sec + starttime.tv_usec / 1000.0);

  cudaMemcpy(dst_img, d_dst_img, sizeof(pixel) * num_pixels, cudaMemcpyDeviceToHost);
  CudaTest("cuda copy dst img\n");

  printf("compute time: %.3f ms\n", runtime);
  for (int i = 0; i < 1; i++)
    printf("%3.5f,%3.5f,%3.5f\n", dst_img[i].r, dst_img[i].g, dst_img[i].b);  

  return 0;
}
