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

#include<cmath>
#include<cstdlib>
#include<cstdio>
#include<sys/time.h>

#include<static_sans_tile/adlp.h>

const int P = __PACK;
const int S = __STRIDE;

using Inputs = ADLP<P, S, float, float, float>;
using Outputs = ADLP<P, S, float, float>;

static const int stock = 0, opts_strike = 1, opts_years = 2; 
static const int call = 0, put = 1;


///////////////////////////////////////////////////////////////////////////////
// Polynomial approximation of cumulative normal distribution function
///////////////////////////////////////////////////////////////////////////////
static double CND(double d)
{
    const double       A1 = 0.31938153;
    const double       A2 = -0.356563782;
    const double       A3 = 1.781477937;
    const double       A4 = -1.821255978;
    const double       A5 = 1.330274429;
    const double RSQRT2PI = 0.39894228040143267793994605993438;

    double
    K = 1.0 / (1.0 + 0.2316419 * fabs(d));

    double
    cnd = RSQRT2PI * exp(- 0.5 * d * d) *
          (K * (A1 + K * (A2 + K * (A3 + K * (A4 + K * A5)))));

    if (d > 0)
        cnd = 1.0 - cnd;

    return cnd;
}


///////////////////////////////////////////////////////////////////////////////
// Black-Scholes formula for both call and put
///////////////////////////////////////////////////////////////////////////////
static void BlackScholesBodyCPU(
    float &callResult,
    float &putResult,
    float Sf, //Stock price
    float Xf, //Option strike
    float Tf, //Option years
    float Rf, //Riskless rate
    float Vf  //Volatility rate
)
{
    double S = Sf, X = Xf, T = Tf, R = Rf, V = Vf;

    double sqrtT = sqrt(T);
    double    d1 = (log(S / X) + (R + 0.5 * V * V) * T) / (V * sqrtT);
    double    d2 = d1 - V * sqrtT;
    double CNDD1 = CND(d1);
    double CNDD2 = CND(d2);

    //Calculate Call and Put simultaneously
    double expRT = exp(- R * T);
    callResult   = (float)(S * CNDD1 - X * expRT * CNDD2);
    putResult    = (float)(X * expRT * (1.0 - CNDD2) - S * (1.0 - CNDD1));
}


////////////////////////////////////////////////////////////////////////////////
// Process an array of optN options
////////////////////////////////////////////////////////////////////////////////
void BlackScholesCPU(
    Outputs &outputs, 
    Inputs &inputs,
    float Riskfree,
    float Volatility,
    int optN
)
{
  for (int opt = 0; opt < optN; opt++) {
      float call_val, put_val;
      BlackScholesBodyCPU(
			  call_val,
			  put_val,
			  inputs.get<float>(opt, stock),
			  inputs.get<float>(opt, opts_strike),
			  inputs.get<float>(opt, opts_years),
			  Riskfree,
			  Volatility
			  );
      outputs.set<float>(opt, call, call_val); 
      outputs.set<float>(opt, put, put_val);
  }

}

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
const int  NUM_ITERATIONS = 512;
const float      RISKFREE = 0.02f;
const float    VOLATILITY = 0.30f;

#define DIV_UP(a, b) ( ((a) + (b) - 1) / (b) )

////////////////////////////////////////////////////////////////////////////////
// Main program
////////////////////////////////////////////////////////////////////////////////
int main(int argc, char **argv)
{

  if (argc < 2) {
    fprintf(stderr, "usage: ./blackscholes options\n");
    exit(0);
  }
  unsigned options = atoi(argv[1]);
  int options_size = options * sizeof(float);

  printf("blackscholes [ADLP SoA]...\n");

  Inputs inputs(options_size);
  Outputs outputs(options_size);
  
  srand(5347);
  
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  for (unsigned i = 0; i < options; i++) {
    outputs.set(i, call, 0.0f);
    outputs.set(i, call,-1.0f);
    
    inputs.set(i, stock, RandFloat(5.0f, 30.0f));
    inputs.set(i, opts_strike, RandFloat(1.0f, 100.0f));
    inputs.set(i, opts_years, RandFloat(0.25f, 10.0f));
    
  }
  
  
  BlackScholesCPU(
		  outputs,
		  inputs,
		  RISKFREE,
		  VOLATILITY,
		  options
		  );
  
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);
  printf("compute time: %.3f s\n", runtime);
  
  printf("Options count: %i\n", 2 * options);
  printf("%3.5f,%3.5f\n", outputs.get<float>(2047,call),outputs.get<float>(3145,put));  
  
  return 0;
}

