#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <random>
#include <sys/time.h>

static double *mass, *posx, *posy, *posz, *velx, *vely, *velz, *accx, *accy, *accz;

/******************************************************************************/

// random number generator
static std::default_random_engine generator;
static std::uniform_real_distribution<double> distribution(0.0, 1.0);

static double drnd()
{
  return distribution(generator);
}

// input generator (based on SPLASH-2 code at https://github.com/staceyson/splash2/blob/master/codes/apps/barnes/util.C)

static void generateInput(const int nbodies)
{
  const double rsc = (3 * 3.1415926535897932384626433832795) / 16;
  const double vsc = sqrt(1.0 / rsc);
  for (int i = 0; i < nbodies; i++) {
    mass[i] = 1.0 / nbodies;
    const double r = 1.0 / sqrt(pow(drnd() * 0.999, -2.0 / 3.0) - 1);
    double x, y, z, sq;
    do {
      x = drnd() * 2.0 - 1.0;
      y = drnd() * 2.0 - 1.0;
      z = drnd() * 2.0 - 1.0;
      sq = x * x + y * y + z * z;
    } while (sq > 1.0);
    double scale = rsc * r / sqrt(sq);
    posx[i] = x * scale;
    posy[i] = y * scale;
    posz[i] = z * scale;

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
    velx[i] = x * scale;
    vely[i] = y * scale;
    velz[i] = z * scale;
  }

  for (int i = 0; i < nbodies; i++) {
    accx[i] = 0.0;
    accy[i] = 0.0;
    accz[i] = 0.0;
  }
}

/******************************************************************************/
/*** compute force ************************************************************/
/******************************************************************************/

static void calcForce(const int nbodies, const int step, const double dthf, const double epssq)
{
  for (int i = 0; i < nbodies; i++) {
    const double px = posx[i];
    const double py = posy[i];
    const double pz = posz[i];

    double ax = 0.0;
    double ay = 0.0;
    double az = 0.0;

    for (int j = 0; j < nbodies; j++) {
      const double dx = posx[j] - px;
      const double dy = posy[j] - py;
      const double dz = posz[j] - pz;
      double tmp = dx * dx + dy * dy + dz * dz;
      tmp = 1.0 / sqrtf(tmp + epssq);
      tmp = mass[j] * tmp * tmp * tmp;
      ax += dx * tmp;
      ay += dy * tmp;
      az += dz * tmp;
    }

    if (step > 0) {
      velx[i] += (ax - accx[i]) * dthf;
      vely[i] += (ay - accy[i]) * dthf;
      velz[i] += (az - accz[i]) * dthf;
    }

    accx[i] = ax;
    accy[i] = ay;
    accz[i] = az;
  }
}

/******************************************************************************/
/*** advance bodies ***********************************************************/
/******************************************************************************/

static void integrate(const int nbodies, const double dthf)
{
  const double dtime = dthf * 2.0;
  for (int i = 0; i < nbodies; i++) {
    const double dvelx = accx[i] * dthf;
    const double dvely = accy[i] * dthf;
    const double dvelz = accz[i] * dthf;

    const double velhx = velx[i] + dvelx;
    const double velhy = vely[i] + dvely;
    const double velhz = velz[i] + dvelz;

    posx[i] += velhx * dtime;
    posy[i] += velhy * dtime;
    posz[i] += velhz * dtime;

    velx[i] = velhx + dvelx;
    vely[i] = velhy + dvely;
    velz[i] = velhz + dvelz;
  }
}

/******************************************************************************/

int main(int argc, char* argv[])
{
  printf("n-body simulation [DA]\n");

  if (argc != 3) {printf("USAGE: %s number_of_bodies number_of_timesteps\n", argv[0]); exit(-1);}
  const int nbodies = atoi(argv[1]);
  const int timesteps = atoi(argv[2]);
  if (nbodies < 2) {printf("ERROR: number_of_bodies must be at least 2\n"); exit(-1);}
  if (timesteps < 1) {printf("ERROR: number_of_timesteps must be at least 1\n"); exit(-1);}
  printf("configuration: %d bodies, %d time steps\n", nbodies, timesteps);

  mass = new double [nbodies];
  posx = new double [nbodies];
  posy = new double [nbodies];
  posz = new double [nbodies];
  velx = new double [nbodies];
  vely = new double [nbodies];
  velz = new double [nbodies];
  accx = new double [nbodies];
  accy = new double [nbodies];
  accz = new double [nbodies];

  const double dthf = 0.025 * 0.5;
  const double epssq = 0.05 * 0.05;
  generateInput(nbodies);

  timeval starttime, endtime;
  gettimeofday(&starttime, NULL);

  for (int step = 0; step < timesteps; step++) {
    calcForce(nbodies, step, dthf, epssq);
    integrate(nbodies, dthf);
  }

  gettimeofday(&endtime, NULL);
  const double runtime = endtime.tv_sec + endtime.tv_usec / 1000000.0 - (starttime.tv_sec + starttime.tv_usec / 1000000.0);
  printf("compute time: %.3f s\n", runtime);

  for (int i = 0; i < 1; i++) printf("%.2e %.2e %.2e\n", posx[i], posy[i], posz[i]);

  delete [] mass;
  delete [] posx;
  delete [] posy;
  delete [] posz;
  delete [] velx;
  delete [] vely;
  delete [] velz;
  delete [] accx;
  delete [] accy;
  delete [] accz;
  return 0;
}
