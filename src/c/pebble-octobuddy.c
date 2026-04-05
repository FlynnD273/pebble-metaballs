#include "physics.h"

#define FPS 30

static Window *s_window;
static Layer *s_layer;
static GRect bounds;
static FPoint gravity;
static uint32_t frame;

typedef enum NamedParticle {
  P_ANCHOR = 0,
  P_HEAD,
  P_TENTACLE_1_ANCHOR,
  P_TENTACLE_1_TOP,
} NamedParticle;

static Particle particles[] = {
    Particle(FPoint(0, 0), UINT16_MAX),
    Particle(FPoint(0, 0), 6 * 16),
    Particle(FPoint(0, 0), UINT16_MAX),
    Particle(FPoint(0, 0), 1 * 16),
};

static Spring springs[] = {
    Spring(&particles[P_ANCHOR], &particles[P_HEAD], 0, 12),
    Spring(&particles[P_TENTACLE_1_ANCHOR], &particles[P_TENTACLE_1_TOP], 0,
           12),
};

static void init_physics() {
  particles[P_ANCHOR].pos = FPoint(0, -bounds.size.h * 16 / 3);
}

static void draw_frame(Layer *layer, GContext *ctx) {
  graphics_context_set_fill_color(
      ctx, PBL_IF_COLOR_ELSE(GColorLavenderIndigo, GColorBlack));
  size_t i = 1;
  Particle p;
  p = particles[P_HEAD];
  graphics_fill_circle(ctx, F2GPoint(p.pos, bounds), 6);
  p = particles[P_TENTACLE_1_TOP];
  graphics_fill_circle(ctx, F2GPoint(p.pos, bounds), 6);
}

static void new_frame(void *data) {
  frame++;
  if (frame % 20 == 0) {
    printf("New frame %d %d %d", frame, particles[P_HEAD].vel.x,
           particles[P_HEAD].vel.y);
  }
  particles[P_TENTACLE_1_ANCHOR].pos =
      FAdd(particles[P_HEAD].pos, FPoint(-20 * 16, 40 * 16));
  physics_tick(particles, ARR_LEN(particles), springs, ARR_LEN(springs),
               gravity, FPoint(bounds.size.w * 16 / 2, bounds.size.h * 16 / 2));
  layer_mark_dirty(s_layer);
  app_timer_register(1000 / FPS, new_frame, NULL);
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
  init_physics();

  accel_data_service_subscribe(3, accel_data_handler);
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
