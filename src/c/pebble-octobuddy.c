#include "physics.h"

#define FPS 30

static Window *s_window;
static Layer *s_layer;
static GRect bounds;
static AppTimer *frame_timer;
static FPoint gravity;

static Particle particles[] = {
    Particle(FPoint(0, 0), UINT16_MAX),
    Particle(FPoint(0, 0), 3 * 16),
    Particle(FPoint(0, 0), 1 * 16),
};
static Spring springs[] = {
    Spring(&particles[0], &particles[1], 0, 12),
    Spring(&particles[1], &particles[2], 40 * 16, 20),
};

static void draw_frame(Layer *layer, GContext *ctx) {
  graphics_context_set_fill_color(
      ctx, PBL_IF_COLOR_ELSE(GColorLavenderIndigo, GColorBlack));
  for (size_t i = 1; i < ARR_LEN(particles); i++) {
    Particle p = particles[i];
    graphics_fill_circle(ctx, F2GPoint(p.pos, bounds), 12);
  }
}

static void new_frame(void *data) {
  physics_tick(particles, ARR_LEN(particles), springs, ARR_LEN(springs),
               gravity);
  layer_mark_dirty(s_layer);
  frame_timer = app_timer_register(1000 / FPS, new_frame, NULL);
}

static void accel_data_handler(AccelData *data, uint32_t num_samples) {
  gravity = FPoint(data->x / 2, data->y / -2);
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  bounds = layer_get_bounds(window_layer);

  s_layer = layer_create(bounds);
  layer_set_update_proc(s_layer, draw_frame);
  layer_add_child(window_layer, s_layer);
  new_frame(NULL);

  accel_data_service_subscribe(1, accel_data_handler);
  gravity = FPoint(1, 2);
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
