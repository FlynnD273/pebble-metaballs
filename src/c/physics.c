#include "physics.h"

uint32_t isqrt(uint32_t n) {
  if (n == 0) {
    return 0;
  }
  uint32_t root = 0;
  uint32_t bit = 1 << 30;

  while (bit > n) {
    bit >>= 2;
  }

  while (bit != 0) {
    if (n >= root + bit) {
      n -= root + bit;
      root += 2 * bit;
    }
    root >>= 1;
    bit >>= 2;
  }
  return root;
}

uint16_t fpoint_dist(FPoint a, FPoint b) {
  return isqrt(fpoint_dist_sqr(a, b));
}

uint32_t fpoint_dist_sqr(FPoint a, FPoint b) {
  return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

void physics_tick(Particle particles[], size_t particles_len, Spring springs[],
                  size_t springs_len, FPoint gravity, FPoint bounds) {
  for (size_t i = 0; i < particles_len; i++) {
    Particle *p = &particles[i];
    if (p->mass == UINT16_MAX) {
      continue;
    }
    p->vel = FAdd(p->vel, gravity);
    p->vel = FMult(p->vel, FRICTION);
    // if (p->vel.x > 8 * 16) {
    //   p->vel.x = 8 * 16;
    // } else if (p->vel.x < -8 * 16) {
    //   p->vel.x = -8 * 16;
    // }
    // if (p->vel.y > 8 * 16) {
    //   p->vel.y = 8 * 16;
    // } else if (p->vel.y < -8 * 16) {
    //   p->vel.y = -8 * 16;
    // }

    p->pos = FAdd(p->pos, p->vel);
    // if (p->pos.x > bounds.x) {
    //   p->pos.x = bounds.x - 16;
    //   p->vel.x = -16;
    // } else if (p->pos.x < -bounds.x) {
    //   p->pos.x = -bounds.x + 16;
    //   p->vel.x = 16;
    // }
    // if (p->pos.y > bounds.y) {
    //   p->pos.y = bounds.y - 16;
    //   p->vel.y = -16;
    // } else if (p->pos.y < -bounds.y) {
    //   p->pos.y = -bounds.y + 16;
    //   p->vel.y = 16;
    // }
  }

  for (size_t i = 0; i < springs_len; i++) {
    Spring s = springs[i];
    Particle *a = &particles[s.a];
    Particle *b = &particles[s.b];

    uint16_t curr_dist = fpoint_dist(a->pos, b->pos);
    if (a->mass == UINT16_MAX) {
      if (b->mass != UINT16_MAX) {
        b->vel =
            FAdd(b->vel,
                 FMult(FMult(FSub(a->pos, b->pos), (curr_dist - s.length) / 16),
                       s.damping));
      }
    } else if (b->mass == UINT16_MAX) {
      if (a->mass != UINT16_MAX) {
        a->vel =
            FAdd(a->vel,
                 FMult(FMult(FSub(a->pos, b->pos), (s.length - curr_dist) / 16),
                       s.damping));
      }
    } else {
      a->vel = FAdd(a->vel, FMult(FMult(FMult(FSub(a->pos, b->pos),
                                              (curr_dist - s.length) / 16),
                                        s.damping),
                                  b->mass * 16 / (a->mass + b->mass)));
      b->vel = FAdd(b->vel, FMult(FMult(FMult(FSub(a->pos, b->pos),
                                              (curr_dist - s.length) / 16),
                                        s.damping),
                                  a->mass * 16 / (a->mass + b->mass)));
    }
  }
}
