#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <random>
#include <sys/time.h>
#include <static_params/adlp.h>

using Data1 = ADLP<1, 1, 1, double, double, double, double>;
using Data2 = ADLP<1, 1, 1, double, double, double, double, double, double>;

static const int mass = 0, posx = 1, posy = 2, posz = 3;
static const int velx = 0, vely = 1, velz = 2, accx = 3, accy = 4, accz = 5;

/******************************************************************************/

// random number generator
static std::default_random_engine generator;
static std::uniform_real_distribution<double> distribution(0.0, 1.0);

static double drnd()
{
  return distribution(generator);
}

// input generator (based on SPLASH-2 code at https://github.com/staceyson/splash2/blob/master/codes/apps/barnes/util.C)

static void generateInput(const int nbodies, Data1& data1, Data2& data2)
{
  const double rsc = (3 * 3.1415926535897932384626433832795) / 16;
  const double vsc = sqrt(1.0 / rsc);
  for (int i = 0; i < nbodies; i++) {
    data1.set(i, mass, 1.0 / nbodies);
    const double r = 1.0 / sqrt(pow(drnd() * 0.999, -2.0 / 3.0) - 1);
    double x, y, z, sq;
    do {
      x = drnd() * 2.0 - 1.0;
      y = drnd() * 2.0 - 1.0;
      z = drnd() * 2.0 - 1.0;
      sq = x * x + y * y + z * z;
    } while (sq > 1.0);
    double scale = rsc * r / sqrt(sq);
    data1.set(i, posx, x * scale);
    data1.set(i, posy, y * scale);
    data1.set(i, posz, z * scale);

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
    data2.set(i, velx, x * scale);
    data2.set(i, vely, y * scale);
    data2.set(i, velz, z * scale);
  }

  for (int i = 0; i < nbodies; i++) {
    data2.set(i, accx, 0.0);
    data2.set(i, accy, 0.0);
    data2.set(i, accz, 0.0);
  }
}

/******************************************************************************/
/*** compute force ************************************************************/
/******************************************************************************/

static void calcForce(const int nbodies, Data1& data1, Data2& data2, const int step, const double dthf, const double epssq)
{
  for (int i = 0; i < nbodies; i++) {
    const double px = data1.get<double>(i, posx);
    const double py = data1.get<double>(i, posy);
    const double pz = data1.get<double>(i, posz);

    double ax = 0.0;
    double ay = 0.0;
    double az = 0.0;

    for (int j = 0; j < nbodies; j++) {
      const double dx = data1.get<double>(j, posx) - px;
      const double dy = data1.get<double>(j, posy) - py;
      const double dz = data1.get<double>(j, posz) - pz;
      double tmp = dx * dx + dy * dy + dz * dz;
      tmp = 1.0 / sqrtf(tmp + epssq);
      tmp = data1.get<double>(j, mass) * tmp * tmp * tmp;
      ax += dx * tmp;
      ay += dy * tmp;
      az += dz * tmp;
    }

    if (step > 0) {
      data2.set(i, velx, data2.get<double>(i, velx) + (ax - data2.get<double>(i, accx)) * dthf);
      data2.set(i, vely, data2.get<double>(i, vely) + (ay - data2.get<double>(i, accy)) * dthf);
      data2.set(i, velz, data2.get<double>(i, velz) + (az - data2.get<double>(i, accz)) * dthf);
    }

    data2.set(i, accx, ax);
    data2.set(i, accy, ay);
    data2.set(i, accz, az);
  }
}

/******************************************************************************/
/*** advance bodies ***********************************************************/
/******************************************************************************/

static void integrate(const int nbodies, Data1& data1, Data2& data2, const double dthf)
{
  const double dtime = dthf * 2.0;
  for (int i = 0; i < nbodies; i++) {
    const double dvelx = data2.get<double>(i, accx) * dthf;
    const double dvely = data2.get<double>(i, accy) * dthf;
    const double dvelz = data2.get<double>(i, accz) * dthf;

    const double velhx = data2.get<double>(i, velx) + dvelx;
    const double velhy = data2.get<double>(i, vely) + dvely;
    const double velhz = data2.get<double>(i, velz) + dvelz;

    data1.set(i, posx, data1.get<double>(i, posx) + velhx * dtime);
    data1.set(i, posy, data1.get<double>(i, posy) + velhy * dtime);
    data1.set(i, posz, data1.get<double>(i, posz) + velhz * dtime);

    data2.set(i, velx, velhx + dvelx);
    data2.set(i, vely, velhy + dvely);
    data2.set(i, velz, velhz + dvelz);
  }
}

/******************************************************************************/

int main(int argc, char* argv[])
{
  printf("n-body simulation [ADLP Grouped]\n");

  if (argc != 3) {printf("USAGE: %s number_of_bodies number_of_timesteps\n", argv[0]); exit(-1);}
  const int nbodies = atoi(argv[1]);
  const int timesteps = atoi(argv[2]);
  if (nbodies < 2) {printf("ERROR: number_of_bodies must be at least 2\n"); exit(-1);}
  if (timesteps < 1) {printf("ERROR: number_of_timesteps must be at least 1\n"); exit(-1);}
  printf("configuration: %d bodies, %d time steps\n", nbodies, timesteps);

  const double dthf = 0.025 * 0.5;
  const double epssq = 0.05 * 0.05;
  Data1 data1(nbodies);
  Data2 data2(nbodies);
  generateInput(nbodies, data1, data2);

  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);

  for (int step = 0; step < timesteps; step++) {
    calcForce(nbodies, data1, data2, step, dthf, epssq);
    integrate(nbodies, data1, data2, dthf);
  }

  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);
  printf("compute time: %.3f s\n", runtime);

  for (int i = 0; i < 1; i++) printf("%.2e %.2e %.2e\n", data1.get<double>(i, posx), data1.get<double>(i, posy), data1.get<double>(i, posz));

  return 0;
}
