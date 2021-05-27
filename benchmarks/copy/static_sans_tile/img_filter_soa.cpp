#include<iomanip>
#include<iostream>
#include<fstream>
#include<sys/time.h>
#include<omp.h>

using namespace std;

struct img {
  float* r;
  float* g;
  float* b;
};

struct pixel {
  float r;
  float g;
  float b;
};

// CA parameters
const unsigned FIELDS = 3;
unsigned PACK;
unsigned R_OFFSET;
unsigned G_OFFSET;
unsigned B_OFFSET;


const int N = 10;   // number of sweeps over data
unsigned long TILE;

const float F0 = 0.02f;
const float F1 = 0.30f;

/* both source and dest are SoA */
void filter(img &src_img, img &dst_img, unsigned num_pixels) {
#pragma omp parallel for 
  for (unsigned int i = 1; i < num_pixels - 1; i++) {
    float v0 = (src_img.r[i - 1] / src_img.g[i] + (F0 + F1 * F1) *
		src_img.b[i + 1]) / (F1 * src_img.b[i + 1]);
    float v1 = v0 - F1 * src_img.b[i + 1];
    
    dst_img.r[i] = (src_img.r[i - 1] * v0 - src_img.g[i] * F1 * v1);
    dst_img.g[i]  = (src_img.g[i] * F1 * (1.0f - v1) - src_img.r[i - 1]);
    dst_img.b[i] = v0;
  }
}

/* both source and dest are SoA */
void filter_ca(float *src_img, img &dst_img, unsigned num_pixels) {
  //void filter_ca(float *src_img, pixel *dst_img, unsigned num_pixels) {
  unsigned j = 1;
  int pack = 0;
#pragma omp parallel for 
  for (unsigned int i = 1; i < num_pixels - 1; i++) {
    float v0 = (src_img[(j - 1) + R_OFFSET] / src_img[j + G_OFFSET] + (F0 + F1 * F1) *
		src_img[(j + 1) + B_OFFSET]) / (F1 * src_img[(j + 1) + B_OFFSET]);
    float v1 = v0 - F1 * src_img[(j + 1) + B_OFFSET];
    
       dst_img.r[i] = (src_img[(j - 1) + R_OFFSET] * v0 - src_img[j + G_OFFSET] * F1 * v1);
       dst_img.g[i]  = (src_img[j + G_OFFSET] * F1 * (1.0f - v1) - src_img[(j - 1) + R_OFFSET]);
       dst_img.b[i] = v0;
    // dst_img[i].r = (src_img[(j - 1) + R_OFFSET] * v0 - src_img[j + G_OFFSET] * F1 * v1);
    // dst_img[i].g  = (src_img[j + G_OFFSET] * F1 * (1.0f - v1) - src_img[(j - 1) + R_OFFSET]);
    // dst_img[i].b = v0;
       if ((i + 1) % PACK == 0) {
      pack++;
      j = pack * FIELDS;
    }
    else 
      j++;
  }
}

void filter_new(img& src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int m = 0; m < N; m++) {
    for (unsigned int t = 0; t < num_pixels; t = t + TILE) {
      for (unsigned int tt = t, j = t; tt < t + TILE; tt++) {
	dst_img[tt].r = src_img.r[tt] * F1; 
	dst_img[tt].g  = src_img.g[tt] * F0;  
	dst_img[tt].b = src_img.b[tt] * F1;
      }
    }
  }
}

void filter_tiled_new(img& src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int m = 0; m < N; m++) {
      for (unsigned int tt = t, j = t; tt < t + TILE; tt++) {
	dst_img[tt].r = src_img.r[tt] * F1; 
	dst_img[tt].g  = src_img.g[tt] * F0;  
	dst_img[tt].b = src_img.b[tt] * F1;
      }
    }
  }
}

void filter_tiled_new_ca(float *src_img, pixel *dst_img, unsigned num_pixels) {
  int pack_num = 0;
  unsigned tiles = 0;
  unsigned int j = 0;
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int m = 0; m < N; m++) {
      j = tiles * TILE * FIELDS;
      // unsigned old_j;
      // if (m == 0) {
      // 	// old_j = j;
      // }
      // else
      // 	j = old_j;
      //      for (unsigned int tt = t, j = t; tt < t + TILE; tt++, j = j + 3) { /* AoS */
#pragma omp parallel for
      for (unsigned int tt = t; tt < t + TILE; tt++) {
	// dst_img[tt].r = src_img[j + R_OFFSET] * F1; 
	// dst_img[tt].g  = src_img[j + G_OFFSET] * F0;  
	// dst_img[tt].b = src_img[j + B_OFFSET] * F1;
	
	/* hard coded SoA */
#if 1
	dst_img[tt].r = src_img[tt] * F1; 
	dst_img[tt].g  = src_img[tt] * F0;  
	dst_img[tt].b = src_img[tt + num_pixels * 2] * F1;
#endif
	
	/* hard coded PACK 4 */
#if 0
	dst_img[tt].r = src_img[j] * F1; 
	dst_img[tt].g  = src_img[j + PACK] * F0;  
	dst_img[tt].b = src_img[j + PACK * 2] * F1;
#endif
	/* hard coded AoS */
	// dst_img[tt].r = src_img[j] * F1; 
	// dst_img[tt].g  = src_img[j] * F0;  
	// dst_img[tt].b = src_img[j + 2] * F1;
	
	// if ((tt + 1) % PACK == 0) {
	//   if (m == 0)
	//     pack_num++;
	//   j = pack_num * PACK * 3;
	// //     //	  cout << "**New pack**; setting j to " << j << endl;
	// }
	// else 
	j++;
      }
    }
    tiles++;
  }
}


void filter_tiled_ca(float *src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) 
    for (unsigned int m = 0; m < N; m++) {
      int pack = 0;
      for (unsigned int tt = t, j = t; tt < t + TILE; tt++) {
	float v0 = (src_img[j + R_OFFSET] / src_img[j + R_OFFSET] + (F0 + F1 * F1) *
		    src_img[j + R_OFFSET]) / (F1 * src_img[j + R_OFFSET]);
	float v1 = v0 - F1 * src_img[j + R_OFFSET];
	
	// dst_img[tt].r = (src_img[j + R_OFFSET] * v0 - dst_img[tt].r * F1 * v1);
	// dst_img[tt].g  = (src_img[j + R_OFFSET] * F1 * (1.0f - v1) - dst_img[tt].g);
	// dst_img[tt].b = v0;

  	dst_img[tt].r = (src_img[j + R_OFFSET] * v0 - src_img[j + R_OFFSET] * F1 * v1);
	dst_img[tt].g  = (src_img[j + R_OFFSET] * F1 * (1.0f - v1) - src_img[j + R_OFFSET]);
	dst_img[tt].b = v0;

	// dst_img[tt].r = src_img[j + R_OFFSET] * F1;
	// dst_img[tt].g = src_img[j + R_OFFSET] + F0; 
	// dst_img[tt].b = F1;
	
	if ((tt + 1) % PACK == 0) {
	  pack++;
	  j = pack * FIELDS;
	}
	else 
	  j++;
      }
    }
}


/* only source is SoA */
void filter(img &src_img, pixel *dst_img, unsigned num_pixels) {
#pragma omp parallel for 
  for (unsigned int i = 1; i < num_pixels - 1; i++) {
    float v0 = (src_img.r[i - 1] / src_img.g[i] + (F0 + F1 * F1) *
		src_img.b[i + 1]) / (F1 * src_img.b[i + 1]);
    float v1 = v0 - F1 * src_img.b[i + 1];
    
    dst_img[i].r = (src_img.r[i - 1] * v0 - src_img.g[i] * F1 * v1);
    dst_img[i].g  = (src_img.g[i] * F1 * (1.0f - v1) - src_img.r[i - 1]);
    dst_img[i].b = v0;
  }
}

/* only source is SoA; no cross-iteration reuse  */
void filter_no_reuse(img &src_img, pixel *dst_img, unsigned num_pixels) {

  for (unsigned int i = 0; i < num_pixels; i++) {
    float v0 = (src_img.r[i] / src_img.g[i] + (F0 + F1 * F1) *
		src_img.b[i]) / (F1 * src_img.b[i]);
    float v1 = v0 - F1 * src_img.b[i];
    
    dst_img[i].r = (src_img.r[i] * v0 - src_img.g[i] * F1 * v1);
    dst_img[i].g  = (src_img.g[i] * F1 * (1.0f - v1) - src_img.r[i]);
    dst_img[i].b = v0;
  }
}

void filter_tiled(img &src_img, pixel *dst_img, unsigned num_pixels) {
  for (unsigned int t = 0; t < num_pixels; t = t + TILE) 
    for (unsigned int m = 0; m < N; m++) 
      for (unsigned int tt = t; tt < t + TILE; tt++) {
	float v0 = (src_img.r[tt] / src_img.b[tt] + (F0 + F1 * F1) *
		    src_img.b[tt]) / (F1 * src_img.b[tt]);
	float v1 = v0 - F1 * src_img.b[tt];
	
	dst_img[tt].r = (src_img.r[tt] * v0 - src_img.b[tt] * F1 * v1);
	dst_img[tt].g  = (src_img.b[tt] * F1 * (1.0f - v1) - src_img.r[tt]);
	dst_img[tt].b = v0;
      }
}


void dump(const char *filename, img &img, unsigned num_pixels) {
  ofstream outfile;
  outfile.open(filename);
  outfile << fixed << setprecision(2); 
  for (unsigned int i = 0; i < num_pixels; i++) {
    outfile << img.r[i] << ",";
    outfile << img.g[i] << ",";
    outfile << img.b[i] << endl;
  }
  outfile.close();
  return;
}

int main(int argc, char *argv[]) {

  if (argc < 3) {
    cout << "usage: ./img_filter num_pixels threads" << endl;
    exit(0);
  }
  unsigned long num_pixels = atoi(argv[1]);
  unsigned threads = atoi(argv[2]);
  TILE = atoi(argv[3]);// * 100000;
  PACK = atoi(argv[4]);
  

  float *src_img_ca;
  src_img_ca = (float *) malloc(sizeof(float) * num_pixels * FIELDS);
  
  R_OFFSET = PACK * (FIELDS - 3);
  G_OFFSET = PACK * (FIELDS - 2);
  B_OFFSET = PACK * (FIELDS - 1);

  img src_img;  
  src_img.r = (float *) malloc(sizeof(float) * num_pixels);
  src_img.g = (float *) malloc(sizeof(float) * num_pixels);
  src_img.b = (float *) malloc(sizeof(float) * num_pixels);
  
  pixel *dst_img = (pixel *) malloc(sizeof(pixel) * num_pixels);
  // img dst_img;
  // dst_img.r = (float *) malloc(sizeof(float) * num_pixels);
  // dst_img.g = (float *) malloc(sizeof(float) * num_pixels);
  // dst_img.b = (float *) malloc(sizeof(float) * num_pixels);
  
  unsigned int pack = 0;
  for (unsigned i = 0, j = 0; i < num_pixels; i++) {
    src_img.r[i] = 1.5f;
    src_img.g[i] = (i + 1) * 0.3f;
    src_img.b[i] = 1.5f;

#if 0
    src_img_ca[j + R_OFFSET] = 1.5f;
    src_img_ca[j + G_OFFSET] = (i + 1) * 0.3f;
    src_img_ca[j + B_OFFSET] = 1.5f;

    if ((i + 1) % PACK == 0) {
      pack++;
      j = pack * FIELDS;
    }
    else
      j++;
#endif
  }


#if 0
  unsigned tiles = 0;
  for (unsigned int t = 0, j = 0; t < num_pixels; t = t + TILE) {
    j = tiles * TILE * FIELDS;
    for (unsigned int tt = t; tt < t + TILE; tt++) {
      src_img_ca[j] = 1.5f; 
      src_img_ca[j + PACK] = 3.2f;
      src_img_ca[j + PACK * 2] = 2.1f; 
      j++;
    }
    tiles++;
  }
#endif

#if 1
  for (unsigned int t = 0, j = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int tt = t; tt < t + TILE; tt++) {
      src_img_ca[tt] = 1.5f; 
      src_img_ca[tt + num_pixels] = 3.2f;
      src_img_ca[tt + num_pixels * 2] = 2.1f; 
    }
  }
#endif

#if 0
  for (unsigned int t = 0, j = 0; t < num_pixels; t = t + TILE) {
    for (unsigned int tt = t, j = t; tt < t + TILE; tt++, j = j + 3) {
      src_img_ca[j] = 1.5f; 
      src_img_ca[j + 1] = 3.2f;
      src_img_ca[j + 2] = 2.1f; 
    }
  }
#endif
  
  omp_set_num_threads(threads);
  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);
  //  for (int i = 0; i < 50; i++)
  //    filter(src_img, dst_img, num_pixels);
  //    filter_ca(src_img_ca, dst_img, num_pixels);
  //  filter_tiled_ca(src_img_ca, dst_img, num_pixels);
  // filter_new(src_img, dst_img, num_pixels);

  filter_tiled_new_ca(src_img_ca, dst_img, num_pixels);
  //  filter_tiled_new(src_img, dst_img, num_pixels);
  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);

  cout << "Filtering ..." << endl;
  printf("compute time: %.3f s\n", runtime);
  //  printf("%3.5f,%3.5f,%3.5f\n", dst_img.r[17], dst_img.g[17], dst_img.b[17]);  
  printf("%3.5f,%3.5f,%3.5f\n", dst_img[17].r, dst_img[17].g, dst_img[17].b);  

  return 0;
}
