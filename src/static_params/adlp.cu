#include<stdlib.h>
#include<utility> 
#include<iostream>

using namespace std;

template<std::size_t i = 0, typename... Types>
typename std::enable_if<i == sizeof...(Types), void>::type
__host__ __device__ calcFieldSizes(size_t v[], std::tuple<Types...>& fields) { }

template<std::size_t i = 0, typename... Types>
typename std::enable_if<i < sizeof...(Types), void>::type
__host__ __device__ calcFieldSizes(size_t v[], std::tuple<Types...>& fields) {
  v[i] = sizeof(get<i>(fields));
  calcFieldSizes<i + 1, Types...>(v, fields);
}

/********************* 
 *   Constructors    *
 *********************/

/* helper function called at construction */
template <unsigned P, unsigned B, int S, class  ... Types>
__host__ __device__ void ADLP<P, B, S, Types ...>::calcObjSize() {  
  int total_size = 0;
  for (unsigned i = 0; i < num_fields; i++)
    total_size += field_sizes[i];
  base_object_size = total_size;
  if (packing == -1)
    object_size = base_object_size * num_objects;
  else
    object_size = base_object_size * packing;
}  

template <unsigned P, unsigned B, int S, class  ... Types>
__host__ __device__ ADLP<P, B, S, Types ...>::ADLP(int n) {
  num_objects = n;
#if 0
  /* cerr is undefined in device code */
  if (packing == 0 || block == 0 || stride == 0) {
    cerr << "Fatal error: illegal parameter" << endl;
    cerr << "ADLP parameters cannot be 0" << endl;
    exit(0);
  }
  if (packing > n) {
    cerr << "Fatal error: invalid packing size " << packing << endl;
    cerr << "Packing size is must be <= number of objects" << endl;
    exit(0);
  }
  if (block > n) {
    cerr << "Fatal error: invalid block size " << block << endl;
    cerr << "Block size must be <= number of objects" << endl;
    exit(0);
  }
  if (stride > n) {
    cerr << "Fatal error: invalid stride " << stride << endl;
    cerr << "Stride must evenly divide number of objects and must be <= number of objects / 2" << endl;
    exit(0);
  }
  if ((packing > (n / stride)) || (packing == -1 && stride > 1)) {
    /* stride takes precedence over packing */
    cerr << "Fatal Error: unsupported packing size" << endl;
    exit(0);
  }
#endif
  calcFieldSizes(field_sizes, fields);
  calcObjSize();
  unsigned fbo = 0;
  field_base_offsets[0] = 0;
  for (unsigned k = 0; k < num_fields - 1; k++) {
    if (packing == -1)
      fbo += field_sizes[k] * num_objects;
    else
      fbo += field_sizes[k] * packing;
    field_base_offsets[k + 1] = fbo; 
  }
  if (stride == -1) {
    stride_set_size = base_object_size;
  } else {
    stride_set_size = (n / stride) * base_object_size;
  }
  base_ptr = operator new(base_object_size * n);
}


/********************* 
 *   Destructors    *
 *********************/
template <unsigned P, unsigned B, int S, class  ... Types>
__host__ __device__ ADLP<P, B, S, Types ...>::~ADLP() {
  operator delete(base_ptr);
}


/**************** 
 *   Getters    *
 ****************/
template <unsigned P, unsigned B, int S, class  ... Types>
template <typename T>
__host__ __device__ auto ADLP<P, B, S, Types ...>::get(int i, int j) {
  int index = get_index(i, j); 
  void *elem_ptr = base_ptr + index;
  return *((T *) elem_ptr);  
}

template <unsigned P, unsigned B, int S, class  ... Types>
template <typename T>
__host__ __device__ auto ADLP<P, B, S, Types ...>::get_from_block(int t, int i, int j) {
  int index = get_index(t, i, j); 
#ifdef DEBUG
  cout << "*** index (byte offset from base): " << index << endl;
#endif
  void *elem_ptr = base_ptr + index;
  return *((T *) elem_ptr);  
}

template <unsigned P, unsigned B, int S, class  ... Types>
template <typename T>
__host__ __device__ auto ADLP<P, B, S, Types...>::operator()(int i, int j) {
  int index = get_index(i, j); 
  void *elem_ptr = base_ptr + index;
  return *((T *) elem_ptr);  
}

/**************** 
 *   Setters    *
 ****************/
template <unsigned P, unsigned B, int S, class  ... Types>
template <typename T>
__host__ __device__ void ADLP<P, B, S, Types ...>::set(int i, int j, T val) {
  int index = get_index(i, j);
#ifdef DEBUG
  cout << "*** index (byte offset from base): " << index << endl;
#endif
  void *elem_ptr = base_ptr + index;
  *((T *) elem_ptr) = val;
  return;
}

template <unsigned P, unsigned B, int S, class  ... Types>
template <typename T>
__host__ __device__ void ADLP<P, B, S, Types ...>::set_in_block(int t, int i, int j, T val) {
  int index = get_index(t, i, j);
#ifdef DEBUG
  cout << "*** index (byte offset from base): " << index << endl;
#endif
  void *elem_ptr = base_ptr + index;
  *((T *) elem_ptr) = val;
  return;
}

template <unsigned P, unsigned B, int S, class  ... Types>
__host__ __device__ auto& ADLP<P, B, S, Types...>::operator()(int i, int j) {
  int index = get_index(i, j); 
  void *elem_ptr = base_ptr + index;
  typedef decltype(field_type) T;
  return *((T *) elem_ptr);  
}



/******************************* 
 *         Indexing            *
 *******************************/
template<unsigned P, unsigned B, int S, class  ... Types>
template<std::size_t i,
	 typename std::enable_if<(i == sizeof...(Types)), void>::type* dummy>
__host__ __device__ auto ADLP<P, B, S, Types...>::adlp_get(void *elem_ptr, int field_index) {
  return;
}

template <unsigned P, unsigned B, int S, class  ... Types>
template<std::size_t i,
	  typename std::enable_if<(i < sizeof...(Types)), void>::type* dummy>
__host__ __device__ auto ADLP<P, B, S, Types...>::adlp_get(void *elem_ptr, int field_index) {
  if (i == field_index) {
    using T = typename tuple_element<i, std::tuple<Types ...>>::type;
    field_type = *((T *) elem_ptr);
    return std::get<i>(field_type);
  }
  adlp_get<i + 1>(elem_ptr, field_index);
}

template <unsigned P, unsigned B, int S, class  ... Types>
__host__ __device__ int ADLP<P, B, S, Types ...>::get_index(int i, int j) {
  int stride_set;
  unsigned stride_set_base_offset;
  unsigned object_base_offset; 
  int field_offset; 
  if (stride == -1) {
    stride_set = i;
    stride_set_base_offset = stride_set * stride_set_size;
    object_base_offset = 0;
    field_offset = 0;
  }
  else {
    stride_set = i % stride;
    stride_set_base_offset = stride_set * stride_set_size;
    if (packing == -1) {
      object_base_offset = ((i / stride) / num_objects) * object_size;
      field_offset = ((i / stride) % num_objects) * field_sizes[j];
    }
    else {
      object_base_offset = ((i / stride) / packing) * object_size;
      field_offset = ((i / stride) % packing) * field_sizes[j];
    }
  }
#ifdef DEBUG
    cout << "stride set offset = " << stride_set_base_offset << endl;
    cout << "object base offset = " << object_base_offset << endl;
    cout << "field base offset[" << j << "]= " << field_base_offsets[j] << endl;
    cout << "field offset = " << field_offset << endl;
#endif 
  return (stride_set_base_offset + object_base_offset + field_base_offsets[j] + field_offset);
}


template <unsigned P, unsigned B, int S, class  ... Types>
__host__ __device__ int ADLP<P, B, S, Types ...>::get_index(int t, int i, int j) {
  unsigned block_base_offset;
  if (block == -1)
    block_base_offset = t * num_objects * base_object_size;
  else
    block_base_offset = t * block * base_object_size;
  return block_base_offset + get_index(i, j);
}




/*************************
 * Print and diagnostics *
 *************************/

/*
 * Dump ADLP parameters to stdout 
 */
template <unsigned P, unsigned B, int S, class  ... Types>
__host__ __device__ void ADLP<P, B, S, Types...>::dump_params(bool verbose) {
  if (verbose) {
    cout << endl << "*** ADLP object ***" << endl; 
    cout << "Number of fields: " << getNumFields() << endl;
    cout << "Size of fields: " << endl;
    printFieldSizes();
    cout << "Number of objects: " << getNumObjects() << endl;
    cout << "Size of object: " << getObjectSize() << endl;
    cout << "Packing factor: " << getPackingFactor() << endl;
    cout << "Block size: " << getBlockSize() << endl;
    cout << "Stride: " << getStride() << endl;
  }
  return;
}

template <unsigned P, unsigned B, int S, class  ... Types>
__host__ __device__ void ADLP<P, B, S, Types...>::printFieldSizes() {
  int total_size = 0;
  for (unsigned i = 0; i < num_fields; i++)
    cout << "   Field " << i << ": " << field_sizes[i] << " Bytes" << endl;
  return;
}

template<std::size_t i, typename... Types,
	 typename std::enable_if<(i == sizeof...(Types)), void>::type* dummy = nullptr>
__host__ __device__ const auto& printVal(std::tuple<Types...>& fields, int index) { return 'c'; }

template<std::size_t i, typename...Types, 
	 typename std::enable_if<(i < sizeof...(Types)), void>::type* dummy = nullptr>
__host__ __device__ const auto& printVal(std::tuple<Types...>& fields, int index) {
  if (i == index) {
    cout << "tuple< " << i << "> = " << std::get<i>(fields) << endl;
    return std::get<i>(fields);
  }
  printVal<i + 1, Types...>(fields, index);
}
