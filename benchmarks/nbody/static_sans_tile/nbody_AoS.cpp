#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <random>
#include <sys/time.h>

struct Data {
  double mass, posx, posy, posz, velx, vely, velz, accx, accy, accz;
};

/******************************************************************************/

// random number generator
static std::default_random_engine generator;
static std::uniform_real_distribution<double> distribution(0.0, 1.0);

static double drnd()
{
  return distribution(generator);
}

// input generator (based on SPLASH-2 code at https://github.com/staceyson/splash2/blob/master/codes/apps/barnes/util.C)

static void generateInput(const int nbodies, Data* const data)
{
  const double rsc = (3 * 3.1415926535897932384626433832795) / 16;
  const double vsc = sqrt(1.0 / rsc);
  for (int i = 0; i < nbodies; i++) {
    data[i].mass = 1.0 / nbodies;
    const double r = 1.0 / sqrt(pow(drnd() * 0.999, -2.0 / 3.0) - 1);
    double x, y, z, sq;
    do {
      x = drnd() * 2.0 - 1.0;
      y = drnd() * 2.0 - 1.0;
      z = drnd() * 2.0 - 1.0;
      sq = x * x + y * y + z * z;
    } while (sq > 1.0);
    double scale = rsc * r / sqrt(sq);
    data[i].posx = x * scale;
    data[i].posy = y * scale;
    data[i].posz = z * scale;

    do {
      x = drnd();
      y = drnd() * 0.1;
    } while (y > x * x * pow(1 - x * x, 3.5));
    const double v = x * sqrt(2.0 / sqrt(1 + r * r));
    do {
      x = drnd() * 2.0 - 1.0;
      y = drnd() * 2.0 - 1.0;
      z = drnd() * 2.0 - 1.0;
      sq = x * x + y * y + z * z;
    } while (sq > 1.0);
    scale = vsc * v / sqrt(sq);
    data[i].velx = x * scale;
    data[i].vely = y * scale;
    data[i].velz = z * scale;
  }

  for (int i = 0; i < nbodies; i++) {
    data[i].accx = 0.0;
    data[i].accy = 0.0;
    data[i].accz = 0.0;
  }
}

/******************************************************************************/
/*** compute force ************************************************************/
/******************************************************************************/

static void calcForce(const int nbodies, Data* const data, const int step, const double dthf, const double epssq)
{
  for (int i = 0; i < nbodies; i++) {
    const double px = data[i].posx;
    const double py = data[i].posy;
    const double pz = data[i].posz;

    double ax = 0.0;
    double ay = 0.0;
    double az = 0.0;

    for (int j = 0; j < nbodies; j++) {
      const double dx = data[j].posx - px;
      const double dy = data[j].posy - py;
      const double dz = data[j].posz - pz;
      double tmp = dx * dx + dy * dy + dz * dz;
      tmp = 1.0 / sqrtf(tmp + epssq);
      tmp = data[j].mass * tmp * tmp * tmp;
      ax += dx * tmp;
      ay += dy * tmp;
      az += dz * tmp;
    }

    if (step > 0) {
      data[i].velx += (ax - data[i].accx) * dthf;
      data[i].vely += (ay - data[i].accy) * dthf;
      data[i].velz += (az - data[i].accz) * dthf;
    }

    data[i].accx = ax;
    data[i].accy = ay;
    data[i].accz = az;
  }
}

/******************************************************************************/
/*** advance bodies ***********************************************************/
/******************************************************************************/

static void integrate(const int nbodies, Data* const data, const double dthf)
{
  const double dtime = dthf * 2.0;
  for (int i = 0; i < nbodies; i++) {
    const double dvelx = data[i].accx * dthf;
    const double dvely = data[i].accy * dthf;
    const double dvelz = data[i].accz * dthf;

    const double velhx = data[i].velx + dvelx;
    const double velhy = data[i].vely + dvely;
    const double velhz = data[i].velz + dvelz;

    data[i].posx += velhx * dtime;
    data[i].posy += velhy * dtime;
    data[i].posz += velhz * dtime;

    data[i].velx = velhx + dvelx;
    data[i].vely = velhy + dvely;
    data[i].velz = velhz + dvelz;
  }
}

/******************************************************************************/

int main(int argc, char* argv[])
{
  printf("n-body simulation [AoS]\n");

  if (argc != 3) {printf("USAGE: %s number_of_bodies number_of_timesteps\n", argv[0]); exit(-1);}
  const int nbodies = atoi(argv[1]);
  const int timesteps = atoi(argv[2]);
  if (nbodies < 2) {printf("ERROR: number_of_bodies must be at least 2\n"); exit(-1);}
  if (timesteps < 1) {printf("ERROR: number_of_timesteps must be at least 1\n"); exit(-1);}
  printf("configuration: %d bodies, %d time steps\n", nbodies, timesteps);

  const double dthf = 0.025 * 0.5;
  const double epssq = 0.05 * 0.05;
  Data* const data = new Data [nbodies];
  generateInput(nbodies, data);

  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);

  for (int step = 0; step < timesteps; step++) {
    calcForce(nbodies, data, step, dthf, epssq);
    integrate(nbodies, data, dthf);
  }

  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);
  printf("compute time: %.3f s\n", runtime);

  for (int i = 0; i < 1; i++) printf("%.2e %.2e %.2e\n", data[i].posx, data[i].posy, data[i].posz);

  delete [] data;
  return 0;
}
