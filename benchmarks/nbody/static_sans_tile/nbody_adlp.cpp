#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <random>
#include <sys/time.h>
#include <static_sans_tile/adlp.h>

const int PACK = __PACK;
const int STRIDE = __STRIDE;

using Data = ADLP<PACK, STRIDE, double, double, double, double, double, double, double, double, double, double>;

static const int mass = 0, posx = 1, posy = 2, posz = 3, velx = 4, vely = 5, velz = 6, accx = 7, accy = 8, accz = 9;

/******************************************************************************/

// random number generator
static std::default_random_engine generator;
static std::uniform_real_distribution<double> distribution(0.0, 1.0);

static double drnd()
{
  return distribution(generator);
}

// input generator (based on SPLASH-2 code at https://github.com/staceyson/splash2/blob/master/codes/apps/barnes/util.C)

static void generateInput(const int nbodies, Data& data)
{
  const double rsc = (3 * 3.1415926535897932384626433832795) / 16;
  const double vsc = sqrt(1.0 / rsc);
  for (int i = 0; i < nbodies; i++) {
    data.set(i, mass, 1.0 / nbodies);
    const double r = 1.0 / sqrt(pow(drnd() * 0.999, -2.0 / 3.0) - 1);
    double x, y, z, sq;
    do {
      x = drnd() * 2.0 - 1.0;
      y = drnd() * 2.0 - 1.0;
      z = drnd() * 2.0 - 1.0;
      sq = x * x + y * y + z * z;
    } while (sq > 1.0);
    double scale = rsc * r / sqrt(sq);
    data.set(i, posx, x * scale);
    data.set(i, posy, y * scale);
    data.set(i, posz, z * scale);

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
    data.set(i, velx, x * scale);
    data.set(i, vely, y * scale);
    data.set(i, velz, z * scale);
  }

  for (int i = 0; i < nbodies; i++) {
    data.set(i, accx, 0.0);
    data.set(i, accy, 0.0);
    data.set(i, accz, 0.0);
  }
}

/******************************************************************************/
/*** compute force ************************************************************/
/******************************************************************************/

static void calcForce(const int nbodies, Data& data, const int step, const double dthf, const double epssq)
{
  for (int i = 0; i < nbodies; i++) {
    const double px = data.get<double>(i, posx);
    const double py = data.get<double>(i, posy);
    const double pz = data.get<double>(i, posz);

    double ax = 0.0;
    double ay = 0.0;
    double az = 0.0;

    for (int j = 0; j < nbodies; j++) {
      const double dx = data.get<double>(j, posx) - px;
      const double dy = data.get<double>(j, posy) - py;
      const double dz = data.get<double>(j, posz) - pz;
      double tmp = dx * dx + dy * dy + dz * dz;
      tmp = 1.0 / sqrtf(tmp + epssq);
      tmp = data.get<double>(j, mass) * tmp * tmp * tmp;
      ax += dx * tmp;
      ay += dy * tmp;
      az += dz * tmp;
    }

    if (step > 0) {
      data.set(i, velx, data.get<double>(i, velx) + (ax - data.get<double>(i, accx)) * dthf);
      data.set(i, vely, data.get<double>(i, vely) + (ay - data.get<double>(i, accy)) * dthf);
      data.set(i, velz, data.get<double>(i, velz) + (az - data.get<double>(i, accz)) * dthf);
    }

    data.set(i, accx, ax);
    data.set(i, accy, ay);
    data.set(i, accz, az);
  }
}

/******************************************************************************/
/*** advance bodies ***********************************************************/
/******************************************************************************/

static void integrate(const int nbodies, Data& data, const double dthf)
{
  const double dtime = dthf * 2.0;
  for (int i = 0; i < nbodies; i++) {
    const double dvelx = data.get<double>(i, accx) * dthf;
    const double dvely = data.get<double>(i, accy) * dthf;
    const double dvelz = data.get<double>(i, accz) * dthf;

    const double velhx = data.get<double>(i, velx) + dvelx;
    const double velhy = data.get<double>(i, vely) + dvely;
    const double velhz = data.get<double>(i, velz) + dvelz;

    data.set(i, posx, data.get<double>(i, posx) + velhx * dtime);
    data.set(i, posy, data.get<double>(i, posy) + velhy * dtime);
    data.set(i, posz, data.get<double>(i, posz) + velhz * dtime);

    data.set(i, velx, velhx + dvelx);
    data.set(i, vely, velhy + dvely);
    data.set(i, velz, velhz + dvelz);
  }
}

/******************************************************************************/

int main(int argc, char* argv[])
{
  printf("n-body simulation [ADLP AoS]\n");

  if (argc != 3) {printf("USAGE: %s number_of_bodies number_of_timesteps\n", argv[0]); exit(-1);}
  const int nbodies = atoi(argv[1]);
  const int timesteps = atoi(argv[2]);
  if (nbodies < 2) {printf("ERROR: number_of_bodies must be at least 2\n"); exit(-1);}
  if (timesteps < 1) {printf("ERROR: number_of_timesteps must be at least 1\n"); exit(-1);}
  printf("configuration: %d bodies, %d time steps\n", nbodies, timesteps);

  const double dthf = 0.025 * 0.5;
  const double epssq = 0.05 * 0.05;
  Data data(nbodies);  //, 2, 4, 2);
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

  for (int i = 0; i < 1; i++) printf("%.2e %.2e %.2e\n", data.get<double>(i, posx), data.get<double>(i, posy), data.get<double>(i, posz));

  return 0;
}
