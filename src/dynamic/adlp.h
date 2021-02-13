#ifndef _ADLP_H_
#define _ADLP_H_

#include<vector>
#include<typeindex>
#include<typeinfo>
#include<any>
#include<variant>
#include<iostream>
#include<tuple>

template <class ... Types>
class ADLP {
public:

  ADLP(size_t = 1, int = 1, int = 1, int = 1);
  ~ADLP();

  unsigned getNumFields() { return num_fields; }
  unsigned getNumObjects() { return num_objects; }

  unsigned getPackingFactor() { return packing;}; 
  unsigned getTileSize(){ return tile; };
  unsigned getStride() { return stride; };

  size_t getObjectSize() { return object_size; }
  size_t getBaseObjectSize() { return base_object_size; }

  void calcObjSize();  

  void printFieldSizes();
  void dump_params(bool);
  
  template <typename T>
  auto get(int i, int j);

  template <typename T>
  auto get_from_tile(int t, int i, int j);

  template <typename T>
  auto operator()(int i, int j);

  template <typename T>
  void set(int i, int j, T val);

  template <typename T>
  void set_in_tile(int t, int i, int j, T val);

  auto& operator()(int i, int j);

  template <std::size_t i = 0,
	  typename std::enable_if<(i == sizeof...(Types)), void>::type* dummy = nullptr>
  auto adlp_get(void *ptr, int field_index);

  template <std::size_t i = 0, 
	    typename std::enable_if<(i < sizeof...(Types)), void>::type* dummy = nullptr>
  auto adlp_get(void *ptr, int field_index);

private:
  void *base_ptr;
  unsigned num_fields;
  unsigned num_objects;
  size_t base_object_size;   // size of object w/out packing, tiling
  size_t object_size;

  int get_index(int i, int j);
  int get_index(int t, int i, int j);
  
  unsigned packing;
  unsigned tile;
  unsigned stride;
  unsigned stride_set_size;

  // used to infer and track data item size 
  std::tuple<Types ...> fields;
  std::vector<size_t> field_size;

  // used in type deduction in setter operator 
  std::variant<Types ...> field_type;

};

#include "adlp.cpp"
#endif
