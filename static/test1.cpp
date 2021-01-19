/*
 * Test for setter operator () 
 */
#include<adlp.h>
#include<iostream>

using namespace std;

int main() {

  ADLP<1, 1, 1, float, char, int> A;
  A.dump_params(true);

  float float_val = 17.3;
  A(0,0) = float_val;
  cout << A.get<float>(0,0) << endl;

  char char_val = 'A';
  A(0,1) = char_val;
  cout << A.get<char>(0,1) << endl;

  int int_val;
  A(0,2) = 13;
  cout << A.get<int>(0,2) << endl;

  /* SoA with packing */
  int N = 100;
  ADLP<100, 1, 1, float, char, int> B(100);
  B.dump_params(true);

  B(10,1) = 'B';
  cout << B.get<char>(10,1) << endl;

  float_val = 17.314;
  B(10, 0) = float_val;
  float_val = B.get<float>(10,0);
  cout << float_val << endl;
  
  B(10,2) = 17;
  int_val = B.get<int>(10,2);
  cout << int_val << endl;  
  
  return 0;
}
