#include "physics.h"

#define FPS 10
#define INV_RADIUS 24

static Window *s_window;
static Layer *s_layer;
static GRect bounds;
static FPoint gravity;
static uint32_t frame;

#define LUT_LEN (256 * 256 / 2)
static uint8_t *inv_sqrt_lut;

typedef enum NamedParticle {
  P_ANCHOR = 0,
  P_HEAD,
} NamedParticle;

static Particle particles[] = {
    Particle(FPoint(0, 0), UINT16_MAX),
    Particle(FPoint(0, 0), 12 * 16),
};

static Spring springs[] = {
    Spring(P_ANCHOR, P_HEAD, 0, 2),
};

static void init_physics() {
  particles[P_HEAD].pos =
      FPoint(bounds.size.w * 16 / 4, bounds.size.h * 16 / 3);
}

static void byte_set_bit(uint8_t *byte, uint8_t bit, uint8_t value) {
  *byte ^= (-value ^ *byte) & (1 << bit);
}

static void set_pixel_color(GBitmapDataRowInfo info, GPoint point,
                            GColor color) {
#if defined(PBL_COLOR)
  memset(&info.data[point.x], color.argb, 1);
#elif defined(PBL_BW)
  uint8_t byte = point.x / 8;
  uint8_t bit = point.x % 8;
  byte_set_bit(&info.data[byte], bit, gcolor_equal(color, GColorWhite) ? 1 : 0);
#endif
}

static void draw_frame(Layer *layer, GContext *ctx) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  for (int y = 0; y < bounds.size.h; y++) {
    GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, y);
    for (int x = info.min_x + y % 2; x < info.max_x; x += 2) {
      uint32_t sum = 0;
      GPoint pixel_pos = GPoint(x, y);
      for (size_t i = 0; i < ARR_LEN(particles); i++) {
        GPoint particle_pos = F2GPoint(particles[i].pos, bounds);
        if (abs(pixel_pos.x - particle_pos.x) > 512 ||
            abs(pixel_pos.y - particle_pos.y) > 512) {
          continue;
        }

        uint32_t dist = fpoint_dist_sqr(pixel_pos, particle_pos);
        if (dist < 4) {
          sum += 512;
        } else if (dist < LUT_LEN) {
          if (inv_sqrt_lut != NULL) {
            sum += inv_sqrt_lut[dist] * 2;
          } else {
            sum += 512 / isqrt(dist);
          }
        }
      }
      if (sum > INV_RADIUS) {
        if ((x * y) % 4 == 0 || sum > INV_RADIUS * 3 / 2) {
          set_pixel_color(info, GPoint(x, y), GColorBlack);
        }
        if (sum > INV_RADIUS * 2) {
          set_pixel_color(info, GPoint(x + 1, y), GColorBlack);
        }
      }
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}

static void new_frame(void *data) {
  frame++;
  physics_tick(particles, ARR_LEN(particles), springs, ARR_LEN(springs),
               gravity, FPoint(bounds.size.w * 16 / 2, bounds.size.h * 16 / 2));
  layer_mark_dirty(s_layer);
  app_timer_register(1000 / FPS, new_frame, NULL);
}

static void start(void *data) {
  init_physics();
  new_frame(NULL);
}

static void accel_data_handler(AccelData *data, uint32_t num_samples) {
  gravity = FPoint(data->x / 4, -data->y / 4);
}

static void build_lut() {
  inv_sqrt_lut = malloc(LUT_LEN * sizeof(uint8_t));
  if (inv_sqrt_lut == NULL) {
    printf("Failed to init sqrt LUT");
  } else {
    for (size_t i = 4; i < LUT_LEN; i++) {
      inv_sqrt_lut[i] = 256 / isqrt(i);
    }
  }
}

static void prv_window_load(Window *window) {
  build_lut();
  Layer *window_layer = window_get_root_layer(window);
  bounds = layer_get_bounds(window_layer);

  s_layer = layer_create(bounds);
  layer_set_update_proc(s_layer, draw_frame);
  layer_add_child(window_layer, s_layer);

  app_timer_register(600, start, NULL);

  accel_service_set_sampling_rate(ACCEL_SAMPLING_25HZ);
  accel_data_service_subscribe(1, accel_data_handler);
  gravity = FPoint(0, 100);
}

static void prv_window_unload(Window *window) {
  layer_destroy(s_layer);
  free(inv_sqrt_lut);
}

static void prv_init(void) {
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
                                           .load = prv_window_load,
                                           .unload = prv_window_unload,
                                       });
  window_stack_push(s_window, true);
}

static void prv_deinit(void) { window_destroy(s_window); }

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
