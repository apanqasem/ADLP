#include<iomanip>
#include<iostream>
#include<fstream>

using namespace std;

struct pixel {
  float r;
  float g;
  float b;
};

const float F0 = 0.02f;
const float F1 = 0.30f;

void filter(pixel *src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int i = 0; i < num_pixels; i++) {
    float v0 = (src_img[i].r / src_img[i].g + (F0 + F1 * F1) *
		src_img[i].b) / (F1 * src_img[i].b);
    float v1 = v0 - F1 * src_img[i].b;
    
    dst_img[i].r = (src_img[i].r * v0 - src_img[i].g * F1 * v1);
    dst_img[i].g  = (src_img[i].g * F1 * (1.0f - v1) - src_img[i].r);
    dst_img[i].b = v0;
  }
}

void dump(const char *filename, pixel *img, unsigned num_pixels) {
  ofstream outfile;
  outfile.open(filename);
  outfile << fixed << setprecision(2); 
  for (unsigned int i = 0; i < num_pixels; i++) {
    outfile << img[i].r << ",";
    outfile << img[i].g << ",";
    outfile << img[i].b << endl;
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
  
  pixel *src_img = (pixel *) malloc(sizeof(pixel) * num_pixels);

  for (unsigned i = 0; i < num_pixels; i++) {
    src_img[i].r = 1.5f;
    src_img[i].g = (i + 1) * 0.3f;
    src_img[i].b = 1.5f;
  }
  
  pixel *dst_img = (pixel *) malloc(sizeof(pixel) * num_pixels);
  
  filter(src_img, dst_img, num_pixels);
  dump("img.txt", dst_img, num_pixels);

  return 0;
}
