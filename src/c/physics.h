#ifndef H_PHYICS
#define H_PHYICS
#include <pebble.h>

#define FRICTION 12
#define ARR_LEN(arr) (sizeof(arr) / sizeof(arr[0]))

typedef GPoint FPoint;

#define F2GPoint(point, bounds)                                                \
  (GPoint(point.x / 16 + bounds.size.w / 2, point.y / 16 + bounds.size.h / 2))
#define G2FPoint(point, bounds)                                                \
  (FPoint((point.x - bounds.size.w / 2) * 16,                                  \
          (point.y - bounds.size.h / 2) * 16))
#define FPoint(x, y) ((FPoint){(x), (y)})
#define FAdd(a, b) (FPoint(a.x + b.x, a.y + b.y))
#define FSub(a, b) (FPoint(a.x - b.x, a.y - b.y))
#define FMult(a, s) (FPoint(a.x * s / 16, a.y * s / 16))

typedef struct Particle {
  FPoint pos;
  FPoint vel;
  uint16_t mass;
} Particle;

#define Particle(pos, mass) ((Particle){(pos), FPoint(0, 0), (mass)})

typedef struct Spring {
  size_t a;
  size_t b;
  uint16_t length;
  uint16_t damping;
} Spring;
#define Spring(a, b, length, damping) ((Spring){(a), (b), (length), (damping)})

void physics_tick(Particle particles[], size_t particles_len, Spring springs[],
                  size_t springs_len, FPoint gravity, FPoint bounds);

uint16_t fpoint_dist(FPoint a, FPoint b);
uint32_t fpoint_dist_sqr(FPoint a, FPoint b);

uint32_t isqrt(uint32_t n);
#endif
