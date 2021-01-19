#include<adlp.h>
#include<stdlib.h>
#include<utility> 
#include<iostream>

using namespace std;

/**************************************************** 
 *   Extract Field Sizes; needs to be non-member    *
 ****************************************************/
template<std::size_t i = 0, typename... Types>
typename std::enable_if<i == sizeof...(Types), void>::type
calcFieldSizes(std::vector<size_t> &v, std::tuple<Types...>& fields) { }

template<std::size_t i = 0, typename... Types>
typename std::enable_if<i < sizeof...(Types), void>::type
calcFieldSizes(std::vector<size_t> &v, std::tuple<Types...>& fields) {
  v.push_back(sizeof(get<i>(fields)));
  calcFieldSizes<i + 1, Types...>(v, fields);
}


/********************* 
 *   Constructors    *
 *********************/

/* helper function called at construction */
template <class ... Types>
void ADLP<Types ...>::calcObjSize() {  
  int total_size = 0;
  for (unsigned i = 0; i < field_size.size(); i++)
    total_size += field_size[i];
  base_object_size = total_size;
  object_size = total_size * packing;
}  

template <class ... Types>
ADLP<Types ...>::ADLP(size_t n, int _packing, int _tile, int _stride) {
  num_fields = std::tuple_size<tuple<Types ...>>::value;
  num_objects = n;
  packing = _packing;
  tile = _tile;
  stride = _stride;
  calcFieldSizes(field_size, fields);
  calcObjSize();
  stride_set_size = (n / stride) * base_object_size; 
  base_ptr = operator new(base_object_size * n);
}


/********************* 
 *   Destructors    *
 *********************/
template <class ... Types>
ADLP<Types ...>::~ADLP() {
  operator delete(base_ptr);
}


/**************** 
 *   Getters    *
 ****************/
template <class ... Types>
template <typename T>
auto ADLP<Types ...>::get(int i, int j) {
  int index = get_index(i, j); 
  void *elem_ptr = base_ptr + index;
  return *((T *) elem_ptr);  
}

template <class ... Types>
template <typename T>
auto ADLP<Types ...>::get_from_tile(int t, int i, int j) {
  int index = get_index(t, i, j); 
#ifdef DEBUG
  cout << "*** index (byte offset from base): " << index << endl;
#endif
  void *elem_ptr = base_ptr + index;
  return *((T *) elem_ptr);  
}

template <class ... Types>
template <typename T>
auto ADLP<Types...>::operator()(int i, int j) {
  int index = get_index(i, j); 
  void *elem_ptr = base_ptr + index;
  return *((T *) elem_ptr);  
}

/**************** 
 *   Setters    *
 ****************/
template <class ... Types>
template <typename T>
void ADLP<Types ...>::set(int i, int j, T val) {
  int index = get_index(i, j);
#ifdef DEBUG
  cout << "*** index (byte offset from base): " << index << endl;
#endif
  void *elem_ptr = base_ptr + index;
  *((T *) elem_ptr) = val;
  return;
}

template <class ... Types>
template <typename T>
void ADLP<Types ...>::set_in_tile(int t, int i, int j, T val) {
  int index = get_index(t, i, j);
#ifdef DEBUG
  cout << "*** index (byte offset from base): " << index << endl;
#endif
  void *elem_ptr = base_ptr + index;
  *((T *) elem_ptr) = val;
  return;
}

template <class ... Types>
auto& ADLP<Types...>::operator()(int i, int j) {
  int index = get_index(i, j); 
  void *elem_ptr = base_ptr + index;
  typedef decltype(field_type) T;
  return *((T *) elem_ptr);  
}



/******************************* 
 *         Indexing            *
 *******************************/
template<class ... Types>
template<std::size_t i,
	 typename std::enable_if<(i == sizeof...(Types)), void>::type* dummy>
auto ADLP<Types...>::adlp_get(void *elem_ptr, int field_index) {
  return;
}

template <class ... Types>
template<std::size_t i,
	  typename std::enable_if<(i < sizeof...(Types)), void>::type* dummy>
auto ADLP<Types...>::adlp_get(void *elem_ptr, int field_index) {
  if (i == field_index) {
    using T = typename tuple_element<i, std::tuple<Types...>>::type;
    field_type = *((T *) elem_ptr);
    return std::get<i>(field_type);
  }
  adlp_get<i + 1>(elem_ptr, field_index);
}

template <class ... Types>
int ADLP<Types ...>::get_index(int i, int j) {
  int stride_set = stride > 1 ? i % stride : 0;
  unsigned stride_set_base_offset = stride_set * stride_set_size;
  unsigned object_base_offset = ((i / stride) / packing) * object_size;
  int field_base_offset = 0;
  for (unsigned k = 0; k < j; k++)
    field_base_offset += field_size[k] * packing;     
  int field_offset = ((i / stride) % packing) * field_size[j];
#ifdef DEBUG
  cout << "stride set offset = " << stride_set_base_offset << endl;
  cout << "object base offset = " << object_base_offset << endl;
  cout << "field base offset = " << field_base_offset << endl;
  cout << "field offset = " << field_offset << endl;
#endif 
  return (stride_set_base_offset + object_base_offset + field_base_offset + field_offset);
}


template <class ... Types>
int ADLP<Types ...>::get_index(int t, int i, int j) {
  unsigned tile_base_offset = t * tile * base_object_size; 
  return tile_base_offset + get_index(i, j);
}




/*************************
 * Print and diagnostics *
 *************************/

/*
 * Dump ADLP parameters to stdout 
 */
template <class ... Types>
void ADLP<Types...>::dump_params(bool verbose) {
  if (verbose) {
    cout << endl << "*** ADLP object ***" << endl; 
    cout << "Number of fields: " << getNumFields() << endl;
    cout << "Size of fields: " << endl;
    printFieldSizes();
    cout << "Number of objects: " << getNumObjects() << endl;
    cout << "Size of object: " << getObjectSize() << endl;
    cout << "Packing factor: " << getPackingFactor() << endl;
    cout << "Tile size: " << getTileSize() << endl;
    cout << "Stride: " << getStride() << endl;
  }
  return;
}

template <class ... Types>
void ADLP<Types...>::printFieldSizes() {
  int total_size = 0;
  for (unsigned i = 0; i < field_size.size(); i++)
    cout << "   Field " << i << ": " << field_size[i] << " Bytes" << endl;
  return;
}

template<std::size_t i, typename... Types,
	 typename std::enable_if<(i == sizeof...(Types)), void>::type* dummy = nullptr>
const auto& printVal(std::tuple<Types...>& fields, int index) { return 'c'; }

template<std::size_t i, typename...Types, 
	 typename std::enable_if<(i < sizeof...(Types)), void>::type* dummy = nullptr>
const auto& printVal(std::tuple<Types...>& fields, int index) {
  if (i == index) {
    cout << "tuple< " << i << "> = " << std::get<i>(fields) << endl;
    return std::get<i>(fields);
  }
  printVal<i + 1, Types...>(fields, index);
}
  

  
