#ifndef _ADLP_H_
#define _ADLP_H_

#include<vector>
#include<typeindex>
#include<typeinfo>
#include<any>
#include<variant>
#include<iostream>
#include<tuple>

template <unsigned P = 1, unsigned B = 1, int S = 1, class ... Types>
class ADLP {
public:
  __host__ __device__ ADLP(size_t = 1);
  __host__ __device__ ~ADLP();

  __host__ __device__ unsigned getNumFields() { return num_fields; }
  __host__ __device__ unsigned getNumObjects() { return num_objects; }

  __host__ __device__ unsigned getPackingFactor() { return packing;}; 
  __host__ __device__ unsigned getBlockSize(){ return block; };
  __host__ __device__ unsigned getStride() { return stride; };

  __host__ __device__ size_t getObjectSize() { return object_size; }
  __host__ __device__ size_t getBaseObjectSize() { return base_object_size; }

  __host__ __device__ void calcObjSize();  

  __host__ __device__ void printFieldSizes();
  __host__ __device__ void dump_params(bool);
  
  template <typename T>
  __host__ __device__ auto get(int i, int j);

  template <typename T>
  __host__ __device__ auto get_from_block(int t, int i, int j);

  template <typename T>
  __host__ __device__ auto operator()(int i, int j);

  template <typename T>
  __host__ __device__ void set(int i, int j, T val);

  template <typename T>
  __host__ __device__ void set_in_block(int t, int i, int j, T val);

  __host__ __device__ auto& operator()(int i, int j);

  template <std::size_t i = 0,
	  typename std::enable_if<(i == sizeof...(Types)), void>::type* dummy = nullptr>
  __host__ __device__ auto adlp_get(void *ptr, int field_index);

  template <std::size_t i = 0, 
	    typename std::enable_if<(i < sizeof...(Types)), void>::type* dummy = nullptr>
  __host__ __device__ auto adlp_get(void *ptr, int field_index);

  void *base_ptr;

private:
  unsigned num_objects;
  size_t base_object_size;   // size of object w/out packing, tiling
  size_t object_size;

  __host__ __device__ int get_index(int i, int j);
  __host__ __device__ int get_index(int t, int i, int j);
  
  static const unsigned packing = P;
  static const unsigned block = B;
  static const int stride = S;
  unsigned stride_set_size;

  // used to infer and track data item size 
  std::tuple<Types ...> fields;
  // used in type deduction in setter operator 
  std::variant<Types ...> field_type;

  static const unsigned num_fields = std::tuple_size<std::tuple<Types ...>>::value;
  size_t field_sizes[num_fields];
  unsigned field_base_offsets[num_fields];
};

#include "adlp.cu"
#endif
