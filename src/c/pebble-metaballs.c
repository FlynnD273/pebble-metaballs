#include "physics.h"

#define FPS 30
#define INV_RADIUS 64

static Window *s_window;
static Layer *s_layer;
static GRect bounds;
static FPoint gravity;
static uint32_t frame;

typedef enum NamedParticle {
  P_ANCHOR = 0,
  P_HEAD,
} NamedParticle;

static Particle particles[] = {
    Particle(FPoint(0, 0), UINT16_MAX),
    Particle(FPoint(0, 0), 12 * 16),
};

static Spring springs[] = {
    Spring(P_ANCHOR, P_HEAD, 0, 6),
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
  // Write the pixel's byte color
  memset(&info.data[point.x], color.argb, 1);
#elif defined(PBL_BW)
  // Find the correct byte, then set the appropriate bit
  uint8_t byte = point.x / 8;
  uint8_t bit = point.x % 8;
  byte_set_bit(&info.data[byte], bit, gcolor_equal(color, GColorWhite) ? 1 : 0);
#endif
}

static void draw_frame(Layer *layer, GContext *ctx) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  for (int y = 0; y < bounds.size.h; y++) {
    GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, y);
    for (int x = info.min_x; x <= info.max_x; x++) {
      uint32_t sum = 0;
      for (size_t i = 0; i < ARR_LEN(particles); i++) {
        uint32_t dist =
            fpoint_dist_sqr(GPoint(x, y), F2GPoint(particles[i].pos, bounds));
        if (dist < 4) {
          sum += 512;
        } else if (dist < 4096) {
          sum += 512 / isqrt(dist);
        }
      }
      if (sum > INV_RADIUS) {
        set_pixel_color(info, GPoint(x, y), GColorBlack);
      }
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}

static void new_frame(void *data) {
  frame++;
  physics_tick(particles, ARR_LEN(particles), springs, ARR_LEN(springs),
               gravity, FPoint(bounds.size.w * 16 / 2, bounds.size.h * 16 / 2));
  // particles[P_HEAD].pos =
  //     G2FPoint(GPoint(frame % bounds.size.w, bounds.size.h / 2), bounds);
  layer_mark_dirty(s_layer);
  app_timer_register(1000 / FPS, new_frame, NULL);
}

static void accel_data_handler(AccelData *data, uint32_t num_samples) {
  gravity = FPoint(data->x / 4, -data->y / 4);
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  bounds = layer_get_bounds(window_layer);

  s_layer = layer_create(bounds);
  layer_set_update_proc(s_layer, draw_frame);
  layer_add_child(window_layer, s_layer);

  new_frame(NULL);
  init_physics();

  accel_service_set_sampling_rate(ACCEL_SAMPLING_25HZ);
  accel_data_service_subscribe(1, accel_data_handler);
  gravity = FPoint(0, 100);
}

static void prv_window_unload(Window *window) { layer_destroy(s_layer); }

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
