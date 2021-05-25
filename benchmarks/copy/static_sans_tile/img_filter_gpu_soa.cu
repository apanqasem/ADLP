#include<iomanip>
#include<iostream>
#include<fstream>
#include<sys/time.h>

using namespace std;

struct img {
  float* r;
  float* g;
  float* b;
};

const float F0 = 0.02f;
const float F1 = 0.30f;

void filter(img &src_img, img &dst_img, unsigned num_pixels) {
  for (unsigned int i = 1; i < num_pixels - 1; i++) {
    float v0 = (src_img.r[i - 1] / src_img.g[i] + (F0 + F1 * F1) *
		src_img.b[i + 1]) / (F1 * src_img.b[i + 1]);
    float v1 = v0 - F1 * src_img.b[i + 1];
    
    dst_img.r[i] = (src_img.r[i - 1] * v0 - src_img.g[i] * F1 * v1);
    dst_img.g[i]  = (src_img.g[i] * F1 * (1.0f - v1) - src_img.r[i - 1]);
    dst_img.b[i] = v0;
  }
}

__global__ void filter(img *src_img, img *dst_img) {

  int tidx = threadIdx.x + blockDim.x * blockIdx.x;

  //  if (tidx < 1000000) {
    // float v0 = (src_img->r[tidx] / src_img->g[tidx] + (F0 + F1 * F1) *
    // 		src_img->b[tidx]) / (F1 * src_img->b[tidx]);
    // float v1 = v0 - F1 * src_img->b[tidx];
    
    // float rval = (src_img->r[tidx] * v0 - src_img->g[tidx] * F1 * v1);
    // float gval = (src_img->g[tidx] * F1 * (1.0f - v1) - src_img->r[tidx]);

    float rval = src_img->r[tidx];
    float gval = src_img->g[tidx];
    float bval = src_img->b[tidx];
    
    // dst_img->r[tidx] = rval;
    // dst_img->g[tidx]  = gval; 
    // dst_img->b[tidx] = bval;
    dst_img->r[tidx] = rval;
    dst_img->g[tidx]  = gval; 
    dst_img->b[tidx] = bval;
    //}
}

void dump(const char *filename, img &img, unsigned num_pixels) {
  ofstream outfile;
  outfile.open(filename);
  outfile << fixed << setprecision(2); 
  for (unsigned int i = 0; i < num_pixels; i++) {
    outfile << img.r[i] << ",";
    outfile << img.g[i] << ",";
    outfile << img.b[i] << endl;
  }
  outfile.close();
  return;
}

static void CudaTest(const char* const msg) {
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
  
  img src_img;
  src_img.r = (float *) malloc(sizeof(float) * num_pixels);
  src_img.g = (float *) malloc(sizeof(float) * num_pixels);
  src_img.b = (float *) malloc(sizeof(float) * num_pixels);

  for (unsigned i = 0; i < num_pixels; i++) {
    src_img.r[i] = 1.5f;
    src_img.g[i] = (i + 1) * 0.3f;
    src_img.b[i] = 1.5f;
  }

  img *d_src_img;
  float *d_src_r_buf;
  float *d_src_g_buf;
  float *d_src_b_buf;
  const int soa_size = sizeof(img);
  const int buf_size = sizeof(float) * num_pixels;

  cudaMalloc((void **)&d_src_img, soa_size);
  cudaMalloc((void **)&d_src_r_buf, buf_size);
  cudaMalloc((void **)&d_src_g_buf, buf_size);
  cudaMalloc((void **)&d_src_b_buf, buf_size);

  float *bkup_r = src_img.r;
  float *bkup_g = src_img.g;
  float *bkup_b = src_img.b;

  src_img.r = d_src_r_buf;
  src_img.g = d_src_g_buf;
  src_img.b = d_src_b_buf;

  cudaMemcpy(d_src_img,  &src_img, soa_size, cudaMemcpyHostToDevice);  

  src_img.r = bkup_r;
  src_img.g = bkup_g;
  src_img.b = bkup_b;

  cudaMemcpy(d_src_r_buf, src_img.r, buf_size, cudaMemcpyHostToDevice);
  cudaMemcpy(d_src_g_buf, src_img.g, buf_size, cudaMemcpyHostToDevice);
  cudaMemcpy(d_src_b_buf, src_img.b, buf_size, cudaMemcpyHostToDevice);
  CudaTest("after input copy\n");

  img dst_img;
  dst_img.r = (float *) malloc(sizeof(float) * num_pixels);
  dst_img.g = (float *) malloc(sizeof(float) * num_pixels);
  dst_img.b = (float *) malloc(sizeof(float) * num_pixels);

  img *d_dst_img;
  float *d_dst_r_buf;
  float *d_dst_g_buf;
  float *d_dst_b_buf;

  cudaMalloc((void **)&d_dst_img, soa_size);
  cudaMalloc((void **)&d_dst_r_buf, buf_size);
  cudaMalloc((void **)&d_dst_g_buf, buf_size);
  cudaMalloc((void **)&d_dst_b_buf, buf_size);

  bkup_r = dst_img.r;
  bkup_g = dst_img.g;
  bkup_b = dst_img.b;

  dst_img.r = d_dst_r_buf;
  dst_img.g = d_dst_g_buf;
  dst_img.b = d_dst_b_buf;

  cudaMemcpy(d_dst_img,  &dst_img, soa_size, cudaMemcpyHostToDevice);  

  dst_img.r = bkup_r;
  dst_img.g = bkup_g;
  dst_img.b = bkup_b;


  CudaTest("after output allocation\n");

  cout << "Filtering ..." << endl;
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  int blocksize = 512 ;
  int gridsize = (num_pixels + blocksize - 1) / blocksize; 
  filter<<<gridsize, blocksize>>>(d_src_img, d_dst_img); 
  cudaDeviceSynchronize();
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000.0
    - (starttime.tv_sec + starttime.tv_usec / 1000.0);

  cudaMemcpy(dst_img.r, d_dst_r_buf, buf_size, cudaMemcpyDeviceToHost);
  cudaMemcpy(dst_img.g, d_dst_g_buf, buf_size, cudaMemcpyDeviceToHost);
  cudaMemcpy(dst_img.b, d_dst_b_buf, buf_size, cudaMemcpyDeviceToHost);
  CudaTest("cuda copy dst img\n");

  printf("compute time: %.3f ms\n", runtime);
  for (int i = 0; i < 1; i++)
    printf("%3.5f,%3.5f,%3.5f\n", dst_img.r[i], dst_img.g[i], dst_img.b[i]);  

  return 0;
}
