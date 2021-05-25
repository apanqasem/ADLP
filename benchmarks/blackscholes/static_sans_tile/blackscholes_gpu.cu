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
#include<sys/time.h>  // timer 

////////////////////////////////////////////////////////////////////////////////
// Process an array of optN options on CPU
////////////////////////////////////////////////////////////////////////////////
extern "C" void BlackScholesCPU(
    float *h_CallResult,
    float *h_PutResult,
    float *h_StockPrice,
    float *h_OptionStrike,
    float *h_OptionYears,
    float Riskfree,
    float Volatility,
    int optN
);

////////////////////////////////////////////////////////////////////////////////
// Process an array of OptN options on GPU
////////////////////////////////////////////////////////////////////////////////
#include "BlackScholes_kernel.cuh"
#include "blackscholes_ca.h"

////////////////////////////////////////////////////////////////////////////////
// Helper function, returning uniformly distributed
// random float in [low, high] range
////////////////////////////////////////////////////////////////////////////////
float RandFloat(float low, float high)
{
    float t = (float)rand() / (float)RAND_MAX;
    return (1.0f - t) * low + t * high;
}

////////////////////////////////////////////////////////////////////////////////
// Data configuration
////////////////////////////////////////////////////////////////////////////////
const int  NUM_ITERATIONS = 1024;
const float      RISKFREE = 0.02f;
const float    VOLATILITY = 0.30f;

#define DIV_UP(a, b) ( ((a) + (b) - 1) / (b) )

////////////////////////////////////////////////////////////////////////////////
// Main program
////////////////////////////////////////////////////////////////////////////////
int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: ./blackscholes options\n");
    exit(0);
  }
  unsigned options = atoi(argv[1]);
  int options_size = options * sizeof(float);
  
  printf("blackscholes GPU ...\n");

  //'h_' prefix - CPU (host) memory space
  float
    //CPU copy of GPU results
    *h_CallResultGPU,
    *h_PutResultGPU,
    //CPU instance of input data
    *h_StockPrice,
    *h_OptionStrike,
    *h_OptionYears;

  //'d_' prefix - GPU (device) memory space
  float
    //Results calculated by GPU
    *d_CallResult,
    *d_PutResult,
    //GPU instance of input data
    *d_StockPrice,
    *d_OptionStrike,
    *d_OptionYears;
  
  
  int i;
  
  h_CallResultGPU = (float *)malloc(options_size);
  h_PutResultGPU  = (float *)malloc(options_size);
  h_StockPrice    = (float *)malloc(options_size);
  h_OptionStrike  = (float *)malloc(options_size);
  h_OptionYears   = (float *)malloc(options_size);
  
  cudaMalloc((void **)&d_CallResult,   options_size);
  cudaMalloc((void **)&d_PutResult,    options_size);
  cudaMalloc((void **)&d_StockPrice,   options_size);
  cudaMalloc((void **)&d_OptionStrike, options_size);
  cudaMalloc((void **)&d_OptionYears,  options_size);

  srand(5347);

  for (i = 0; i < options; i++)
    {
      h_StockPrice[i]    = RandFloat(5.0f, 30.0f);
      h_OptionStrike[i]  = RandFloat(1.0f, 100.0f);
      h_OptionYears[i]   = RandFloat(0.25f, 10.0f);
    }
  
  //Copy options data to GPU memory for further processing
  cudaMemcpy(d_StockPrice,  h_StockPrice,   options_size, cudaMemcpyHostToDevice);
  cudaMemcpy(d_OptionStrike, h_OptionStrike,  options_size, cudaMemcpyHostToDevice);
  cudaMemcpy(d_OptionYears,  h_OptionYears,   options_size, cudaMemcpyHostToDevice);
  
  cudaDeviceSynchronize();

  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  
  for (i = 0; i < NUM_ITERATIONS; i++) {
      BlackScholesGPU<<<DIV_UP(options, 1024), 1024>>>(
						     d_CallResult,
						     d_PutResult,
						     d_StockPrice,
						     d_OptionStrike,
						     d_OptionYears,
						     RISKFREE,
						     VOLATILITY,
						     options
						     );
  }

  cudaDeviceSynchronize();
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0); 
  
  /* copy back */
  cudaMemcpy(h_CallResultGPU, d_CallResult, options_size, cudaMemcpyDeviceToHost);
  cudaMemcpy(h_PutResultGPU,  d_PutResult,  options_size, cudaMemcpyDeviceToHost);
    
  printf("compute time: %.3f s\n", runtime);
  printf("Options count: %i\n", 2 * options);
  printf("%3.5f,%3.5f\n", h_CallResultGPU[2047],h_PutResultGPU[3145]);  
  
  cudaFree(d_OptionYears);
  cudaFree(d_OptionStrike);
  cudaFree(d_StockPrice);
  cudaFree(d_PutResult);
  cudaFree(d_CallResult);
    
  free(h_OptionYears);
  free(h_OptionStrike);
  free(h_StockPrice);
  free(h_PutResultGPU);
  free(h_CallResultGPU);
  
  cudaDeviceReset();
  
  return 0; 
}
