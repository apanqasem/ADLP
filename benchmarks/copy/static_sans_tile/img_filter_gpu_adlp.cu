#include<iomanip>
#include<iostream>
#include<fstream>
#include<sys/time.h>
#include<static_sans_tile/adlp2.h>  // ADLP 

using namespace std;

const int P = __PACK;
const int S = __STRIDE;

using SrcImg = ADLP<P, S, float, float, float>;
using DstImg = ADLP<1, 1, float, float, float>;

static const int r = 0, g = 1, b = 2; 

const float F0 = 0.02f;
const float F1 = 0.30f;


__global__ void filter(SrcImg *src_img, DstImg *dst_img, unsigned imgs, unsigned num_pixels) {

  int tidx = threadIdx.x + blockDim.x * blockIdx.x;

  unsigned num_objs = src_img->getNumObjects();
  for (unsigned j = 0; j < imgs * num_pixels; j = j + num_pixels) {
    if (tidx < num_objs) {
      float v0 = (src_img->get<float>(tidx, r) / src_img->get<float>(tidx, g) + (F0 + F1 * F1) *
		  src_img->get<float>(tidx, b)) / (F1 * src_img->get<float>(tidx, b));
      float v1 = v0 - F1 * src_img->get<float>(tidx, b);
      
      float rval = src_img->get<float>(tidx, r) * v0 - src_img->get<float>(tidx, g) * F1 * v1;
      float gval = src_img->get<float>(tidx, g) * F1 * (1.0f - v1) - src_img->get<float>(tidx, r);
      dst_img->set<float>(tidx, r, rval);
      dst_img->set<float>(tidx, g, gval);
      dst_img->set<float>(tidx, b, v0);
    }
  }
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
    cout << "usage: ./img_filter imgs num_pixels_per_img" << endl;
    exit(0);
  }
  unsigned imgs = atoi(argv[1]);
  unsigned num_pixels = atoi(argv[2]);

  SrcImg src_img(imgs * num_pixels);
  
  for (unsigned i = 0; i < imgs * num_pixels; i++) {
    src_img.set<float>(i, r, 1.5f);
    src_img.set<float>(i, g, (i + 1) * 0.3f);
    src_img.set<float>(i, b, 1.5f);
  }

  SrcImg *d_src_img; 
  void *d_buff;

  const int src_img_size = sizeof(src_img);
  const int buf_size = src_img.getNumObjects() * src_img.getBaseObjectSize();
  
  cudaMalloc((void **)&d_src_img, src_img_size);
  cudaMalloc((void **)&d_buff, buf_size);

  void *backup = src_img.base_ptr;
  src_img.base_ptr = d_buff;
  cudaMemcpy(d_src_img,  &src_img, src_img_size, cudaMemcpyHostToDevice);  
  src_img.base_ptr = backup;
  cudaMemcpy(d_buff, src_img.base_ptr, buf_size, cudaMemcpyHostToDevice);
  CudaTest("after copy of src img\n");

  DstImg dst_img(imgs * num_pixels);
  DstImg *d_dst_img;
  void *d_out_buf;

  const int dst_img_size = sizeof(dst_img);
  const int out_buf_size = dst_img.getNumObjects() * dst_img.getBaseObjectSize();

  cudaMalloc((void **)&d_dst_img, dst_img_size);
  cudaMalloc((void **)&d_out_buf, out_buf_size);  

  backup = dst_img.base_ptr;
  dst_img.base_ptr = d_out_buf;
  cudaMemcpy(d_dst_img,  &dst_img, dst_img_size, cudaMemcpyHostToDevice);  
  dst_img.base_ptr = backup;
  CudaTest("after allocation of dst img\n");

  cudaDeviceSynchronize();
    
  cout << "Filtering ..." << endl;
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  int blocksize = 512;
  unsigned long gridsize = ((imgs * num_pixels) + blocksize - 1) / blocksize; 
  filter<<<gridsize, blocksize>>>(d_src_img, d_dst_img, imgs, num_pixels); 
  cudaDeviceSynchronize();
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000.0 - (starttime.tv_sec + starttime.tv_usec / 1000.0);

  CudaTest("after kernel launch\n");
  cudaMemcpy(dst_img.base_ptr, d_out_buf, out_buf_size, cudaMemcpyDeviceToHost);
  CudaTest("after memcopy\n");
  //  cudaMemcpy(dst_img, d_dst_img, sizeof(pixel) * num_pixels, cudaMemcpyDeviceToHost);
  //  CudaTest("cuda copy dst img\n");

  printf("compute time: %.3f ms\n", runtime);
  for (int i = 0; i < 1; i++)
    printf("%3.5f,%3.5f,%3.5f\n", dst_img.get<float>(i, r), dst_img.get<float>(i, g), dst_img.get<float>(i,b));  

  return 0;
}
