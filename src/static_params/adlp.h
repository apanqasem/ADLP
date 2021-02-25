#ifndef _ADLP_H_
#define _ADLP_H_

#include<vector>
#include<typeindex>
#include<typeinfo>
#include<any>
#include<variant>
#include<iostream>
#include<tuple>

/* 
 * Parameter constraints
 * 
 * Let N = number of entries 
 * 
 *  1. 0 < P <= N or P == -1; P must be <= number of stride sets    
 *  2. 0 < B <= N or B == -1
 *  3. 0 < S <= N or S == -1
 */
template <int P = 1, int B = 1, int S = 1, class ... Types>
class ADLP {
public:

  ADLP(int = 1);
  ~ADLP();

  unsigned getNumFields() { return num_fields; }
  unsigned getNumObjects() { return num_objects; }

  int getPackingFactor() { return packing;}; 
  int getBlockSize(){ return block; };
  int getStride() { return stride; };

  size_t getObjectSize() { return object_size; }
  size_t getBaseObjectSize() { return base_object_size; }

  void calcObjSize();  

  void printFieldSizes();
  void dump_params(bool);
  
  template <typename T>
  auto get(int i, int j);

  template <typename T>
  auto get_from_block(int t, int i, int j);

  template <typename T>
  auto operator()(int i, int j);

  template <typename T>
  void set(int i, int j, T val);

  template <typename T>
  void set_in_block(int t, int i, int j, T val);

  auto& operator()(int i, int j);

  template <std::size_t i = 0,
	  typename std::enable_if<(i == sizeof...(Types)), void>::type* dummy = nullptr>
  auto adlp_get(void *ptr, int field_index);

  template <std::size_t i = 0, 
	    typename std::enable_if<(i < sizeof...(Types)), void>::type* dummy = nullptr>
  auto adlp_get(void *ptr, int field_index);

private:
  void *base_ptr;
  unsigned num_objects;
  size_t base_object_size;   // size of object w/out packing, tiling
  size_t object_size;

  int get_index(int i, int j);
  int get_index(int t, int i, int j);
  
  static const int packing = P;
  static const int block = B;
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

#include "adlp.cpp"
#endif
