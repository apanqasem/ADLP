#include<adlp.h>
#include<iostream>

using namespace std;

int main() {

  /* AoS */
  int N = 100;
  ADLP<float, char, int> A(100);
  A.dump_params(true);

  char char_val = 'B';
  A.set(0,1,char_val);
  char_val = A.get<char>(0,1);
  cout << char_val << endl;

  float float_val = 17.314;
  A.set(0, 0, float_val);
  float_val = A.get<float>(0,0);
  cout << float_val << endl;
  
  A.set(0,2,17);
  int int_val = A.get<int>(0,2);
  cout << int_val << endl;


  /* Packing (creates SoA) */
  ADLP<float, char, int> B(100, 100);
  B.dump_params(true);

  char_val = 'B';
  B.set(10,1,char_val);
  char_val = B.get<char>(10,1);
  cout << char_val << endl;

  float_val = 17.314;
  B.set(10, 0, float_val);
  float_val = B.get<float>(10,0);
  cout << float_val << endl;
  
  B.set(10,2,17);
  int_val = B.get<int>(10,2);
  cout << int_val << endl;  

  /* Tiling */
  ADLP<float, char, int> C(100, 2, 4);
  C.dump_params(true);

  char_val = 'B';
  C.set_in_tile<char>(2,2,1,char_val);
  char_val = C.get_from_tile<char>(2,2,1);
  cout << char_val << endl;

  /* Striding */
  ADLP<float, char, int> D(100, 2, 4, 2);
  D.dump_params(true);

  char_val = 'B';
  D.set(0,1,char_val);
  char_val = D.get<char>(0,1);
  cout << char_val << endl;
  D.set(1,1,char_val);
  char_val = D.get<char>(1,1);
  cout << char_val << endl;

  return 0;
}
