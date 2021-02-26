/*
 * Copyright 1993-2014 NVIDIA Corporation.  All rights reserved.
 *
 * Please refer to the NVIDIA end user license agreement (EULA) associated
 * with this source code for terms and conditions that govern your use of
 * this software. Any use, reproduction, disclosure, or distribution of
 * this software and related documentation outside the terms of the EULA
 * is strictly prohibited.
 *
 */

/*
 * This sample evaluates fair call and put prices for a
 * given set of European options by Black-Scholes formula.
 * See supplied whitepaper for more explanations.
 */


#include<cstdio>
#include<sys/time.h>             // timer 
#include<cuda.h>                
#include<static_params/adlp2.h>  // ADLP 

using Inputs = ADLP<-1, -1, 1, float, float, float>;
using Outputs = ADLP<-1, -1, 1, float, float>;

static const int stock = 0, opts_strike = 1, opts_years = 2; 
static const int call = 0, put = 1;


///////////////////////////////////////////////////////////////////////////////
// Polynomial approximation of cumulative normal distribution function
///////////////////////////////////////////////////////////////////////////////
__device__ inline float cndGPU(float d) {
    const float       A1 = 0.31938153f;
    const float       A2 = -0.356563782f;
    const float       A3 = 1.781477937f;
    const float       A4 = -1.821255978f;
    const float       A5 = 1.330274429f;
    const float RSQRT2PI = 0.39894228040143267793994605993438f;

    float
    K = 1.0f / (1.0f + 0.2316419f * fabsf(d));

    float
    cnd = RSQRT2PI * __expf(- 0.5f * d * d) *
          (K * (A1 + K * (A2 + K * (A3 + K * (A4 + K * A5)))));

    if (d > 0)
        cnd = 1.0f - cnd;

    return cnd;
}


__device__ inline void BlackScholesBodyGPU(
					   float &CallResult,
					   float &PutResult,
					   float S, //Stock price
					   float X, //Option strike
					   float T, //Option years
					   float R, //Riskless rate
					   float V  //Volatility rate
					   ) {
    float sqrtT, expRT;
    float d1, d2, CNDD1, CNDD2;

    sqrtT = sqrtf(T);
    d1 = (__logf(S / X) + (R + 0.5f * V * V) * T) / (V * sqrtT);
    d2 = d1 - V * sqrtT;

    CNDD1 = cndGPU(d1);
    CNDD2 = cndGPU(d2);

    //Calculate Call and Put simultaneously
    expRT = __expf(- R * T);
    CallResult = S * CNDD1 - X * expRT * CNDD2;
    PutResult  = X * expRT * (1.0f - CNDD2) - S * (1.0f - CNDD1);

}


__global__ void BlackScholesGPU(
				Outputs* const outputs,
				Inputs* const inputs,
				float Riskfree,
				float Volatility,
				int optN) {

  const int opt = blockDim.x * blockIdx.x + threadIdx.x;

  if (opt < optN) {
    float call_val, put_val;
    BlackScholesBodyGPU(
			call_val,
			put_val,
			inputs->get<float>(opt, stock),
			inputs->get<float>(opt, opts_strike),
			inputs->get<float>(opt, opts_years),
			Riskfree,
			Volatility
			);
    
    outputs->set<float>(opt, call, call_val); 
    outputs->set<float>(opt, put, put_val);
  }
}

float RandFloat(float low, float high) {
    float t = (float)rand() / (float)RAND_MAX;
    return (1.0f - t) * low + t * high;
}

const int  NUM_ITERATIONS = 512;
const float      RISKFREE = 0.02f;
const float    VOLATILITY = 0.30f;

#define DIV_UP(a, b) ( ((a) + (b) - 1) / (b) )

static void CudaTest(const char* const msg) {
  cudaError_t e;
  cudaDeviceSynchronize();
  if (cudaSuccess != (e = cudaGetLastError())) {
    fprintf(stderr, "%s: %d\n", msg, e);
    fprintf(stderr, "CUDA ERROR: %s\n", cudaGetErrorString(e));
    exit(-1);
  }
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: ./blackscholes options\n");
    exit(0);
  }
  unsigned options = atoi(argv[1]);
  int options_size = options * sizeof(float);
  
  printf("blackscholes GPU ...\n");

  Inputs inputs(options_size);
  srand(5347);
  for (int i = 0; i < options; i++) {
    inputs.set(i, stock, RandFloat(5.0f, 30.0f));
    inputs.set(i, opts_strike, RandFloat(1.0f, 100.0f));
    inputs.set(i, opts_years, RandFloat(0.25f, 10.0f));
  }
  
  Inputs* d_inputs;
  void *d_buff;
  const int input_size = sizeof(inputs);
  const int buf_size = inputs.getNumObjects() * inputs.getBaseObjectSize();

  cudaMalloc((void **)&d_inputs, input_size);
  cudaMalloc((void **)&d_buff, buf_size);

  void *backup = inputs.base_ptr;
  inputs.base_ptr = d_buff;
  cudaMemcpy(d_inputs,  &inputs, input_size, cudaMemcpyHostToDevice);  
  inputs.base_ptr = backup;
  cudaMemcpy(d_buff, inputs.base_ptr, buf_size, cudaMemcpyHostToDevice);
  CudaTest("after input copy\n");

  Outputs outputs(options_size);
  Outputs *d_outputs;
  void *d_out_buf;
  const int output_size = sizeof(outputs);
  const int out_buf_size = outputs.getNumObjects() * outputs.getBaseObjectSize();

  cudaMalloc((void **)&d_outputs, output_size);
  cudaMalloc((void **)&d_out_buf, out_buf_size);  

  backup = outputs.base_ptr;
  outputs.base_ptr = d_out_buf;
  cudaMemcpy(d_outputs,  &outputs, output_size, cudaMemcpyHostToDevice);  
  outputs.base_ptr = backup;
  CudaTest("after output allocation\n");

  cudaDeviceSynchronize();

  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  
  for (int i = 0; i < NUM_ITERATIONS; i++) {
      BlackScholesGPU<<<DIV_UP(options, 128), 128>>>(
						     d_outputs,
						     d_inputs,
						     RISKFREE,
						     VOLATILITY,
						     options
						     );
  }

  cudaDeviceSynchronize();
  gettimeofday(&endtime, NULL);
  const double runtime =
    endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0); 
  
  CudaTest("after kernel launch\n");
  cudaMemcpy(outputs.base_ptr, d_out_buf, out_buf_size, cudaMemcpyDeviceToHost);
  CudaTest("after memcopy\n");
    
  printf("compute time: %.3f s\n", runtime);
  printf("Options count: %i\n", 2 * options);
  printf("%3.5f,%3.5f\n", outputs.get<float>(2047,call),outputs.get<float>(3145,put));
  
  cudaDeviceReset();
  
  return 0; 
}
