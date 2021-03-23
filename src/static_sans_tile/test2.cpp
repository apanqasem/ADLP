/*
 * Test for setter operator () 
 */
#include<adlp.h>
#include<iostream>

using namespace std;

struct vals {
  float a;
  float b;
};

int main() {

  struct vals nums[10];
  
  for (unsigned i = 0; i < 10; i++) {
    nums[i].a = i + 2.78;
    nums[i].b = i + 3.14;
  }

  float sum = 0;
  for (unsigned i = 0; i < 10; i++) {
    sum += nums[i].a + nums[i].b;
  }  

  cout << "Result = " << sum << endl;

  ADLP<3, 2, float, float> A(10);

  for (unsigned i = 0; i < 10; i++) {
    float a = i + 2.78;
    float b = i + 3.14;
    A.set(i, 0, a);
    A.set(i, 1, b);
  }

  sum = 0;
  for (unsigned i = 0; i < 10; i++) {
    sum += A.get<float>(i, 0) + A.get<float>(i, 1);
  }  
  
  cout << "[ADLP] Result = " << sum << endl;
  return 0;
}
