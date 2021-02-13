#include<iomanip>
#include<iostream>
#include<fstream>
#include<dynamic/adlp.h>

using namespace std;

struct pixel {
  float r;
  float g;
  float b;
};

const float F0 = 0.02f;
const float F1 = 0.30f;

/* 
 * copy between two ADLPs with the same type  
 */
void copy(ADLP<float,float,float>& src_img, ADLP<float,float,float>& dst_img) {
  unsigned n = src_img.getNumObjects();
  int fields = src_img.getNumFields();
  
  for (unsigned int i = 0; i < n; i++)
    /* can iterate over fields, which is convenient */
    for (unsigned int j = 0; j < fields; j++)     
      dst_img.set(i, j, src_img.get<float>(i, j));
}

void filter(ADLP<float,float,float>& src_img, ADLP<float,float,float>& dst_img) {
  unsigned n = src_img.getNumObjects();
  for (unsigned int i = 0; i < n; i++) {
    float v0 = (src_img.get<float>(i, 0) / src_img.get<float>(i, 1) + (F0 + F1 * F1) *
		src_img.get<float>(i, 2)) / (F1 * src_img.get<float>(i, 2));
    float v1 = v0 - F1 * src_img.get<float>(i, 2);

    dst_img.set(i, 0, src_img.get<float>(i, 0) * v0 - src_img.get<float>(i, 1) * F1 * v1);
    dst_img.set(i, 1, src_img.get<float>(i, 1) * F1 * (1.0f - v1) - src_img.get<float>(i, 0));
    dst_img.set(i, 2, v0);
  }
  return;
}

void dump(const char *filename, ADLP<float,float,float>& img, unsigned num_pixels) {
  ofstream outfile;
  outfile.open(filename);
  int fields = img.getNumFields();
  outfile << fixed << setprecision(2);
  for (unsigned int i = 0; i < num_pixels; i++) {
    for (unsigned int j = 0; j < fields; j++) {      
      outfile << img.get<float>(i,j);
      if (j < fields - 1)
	outfile << ",";
    }
    outfile << endl;
  }
  outfile.close();
  return;
}

int main(int argc, char *argv[]) {

  if (argc < 2) {
    cout << "usage: ./img_filter num_pixels" << endl;
    exit(0);
  }
  unsigned num_pixels = atoi(argv[1]);
  
  ADLP<float,float,float> dst_img(num_pixels);

  /* AoS */
  ADLP<float, float, float> src_img_aos(num_pixels);
  
  for (unsigned i = 0; i < num_pixels; i++) {
    src_img_aos.set(i, 0, 1.5f);
    src_img_aos.set(i, 1, (i + 1) * 0.3f);
    src_img_aos.set(i, 2, 1.5f);
  }
  
  filter(src_img_aos, dst_img);
  dump("img_adlp_aos.txt", dst_img, num_pixels);

  /* SoA */
  ADLP<float, float, float> src_img_soa(num_pixels, num_pixels);

  /* initialization code identical as AoS */
  for (unsigned i = 0; i < num_pixels; i++) {
    src_img_soa.set(i, 0, 1.5f);
    src_img_soa.set(i, 1, (i + 1) * 0.3f);
    src_img_soa.set(i, 2, 1.5f);
  }

  /* same filter function works with SoA layout */
  filter(src_img_soa, dst_img);
  dump("img_adlp_soa.txt", dst_img, num_pixels);

  return 0;
}
