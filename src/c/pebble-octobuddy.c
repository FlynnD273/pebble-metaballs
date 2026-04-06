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
  P_TENTACLE_1_MIDDLE,
  P_TENTACLE_1_BOTTOM,
  P_TENTACLE_2_ANCHOR,
  P_TENTACLE_2_TOP,
  P_TENTACLE_2_MIDDLE,
  P_TENTACLE_2_BOTTOM,
  P_TENTACLE_3_ANCHOR,
  P_TENTACLE_3_TOP,
  P_TENTACLE_3_MIDDLE,
  P_TENTACLE_3_BOTTOM,
} NamedParticle;

static Particle particles[] = {
    Particle(FPoint(0, 0), UINT16_MAX), Particle(FPoint(0, 0), 12 * 16),

    Particle(FPoint(0, 0), UINT16_MAX), Particle(FPoint(0, 0), 3 * 16),
    Particle(FPoint(0, 0), 2 * 16),     Particle(FPoint(0, 0), 1 * 16),

    Particle(FPoint(0, 0), UINT16_MAX), Particle(FPoint(0, 0), 3 * 16),
    Particle(FPoint(0, 0), 2 * 16),     Particle(FPoint(0, 0), 1 * 16),

    Particle(FPoint(0, 0), UINT16_MAX), Particle(FPoint(0, 0), 3 * 16),
    Particle(FPoint(0, 0), 2 * 16),     Particle(FPoint(0, 0), 1 * 16),
};

#define S_LENGTH 2 * 16
#define S_UPPER_DAMPING 6
#define S_MIDDLE_DAMPING 12
#define S_LOWER_DAMPING 12

static Spring springs[] = {
    Spring(P_ANCHOR, P_HEAD, 0, 10),

    Spring(P_TENTACLE_1_ANCHOR, P_TENTACLE_1_TOP, S_LENGTH, S_UPPER_DAMPING),
    Spring(P_TENTACLE_1_TOP, P_TENTACLE_1_MIDDLE, S_LENGTH, S_LOWER_DAMPING),
    Spring(P_TENTACLE_1_MIDDLE, P_TENTACLE_1_BOTTOM, S_LENGTH, S_LOWER_DAMPING),

    Spring(P_TENTACLE_2_ANCHOR, P_TENTACLE_2_TOP, S_LENGTH, S_UPPER_DAMPING),
    Spring(P_TENTACLE_2_TOP, P_TENTACLE_2_MIDDLE, S_LENGTH, S_LOWER_DAMPING),
    Spring(P_TENTACLE_2_MIDDLE, P_TENTACLE_2_BOTTOM, S_LENGTH, S_LOWER_DAMPING),

    Spring(P_TENTACLE_3_ANCHOR, P_TENTACLE_3_TOP, S_LENGTH, S_UPPER_DAMPING),
    Spring(P_TENTACLE_3_TOP, P_TENTACLE_3_MIDDLE, S_LENGTH, S_LOWER_DAMPING),
    Spring(P_TENTACLE_3_MIDDLE, P_TENTACLE_3_BOTTOM, S_LENGTH, S_LOWER_DAMPING),
};

static void init_physics() {
  particles[P_ANCHOR].pos = FPoint(0, -bounds.size.h * 16 / 3);
}

static void draw_tentacle(GContext *ctx, size_t a, size_t b, size_t c,
                          size_t d) {
  graphics_context_set_stroke_color(
      ctx, PBL_IF_COLOR_ELSE(GColorLavenderIndigo, GColorBlack));

  graphics_context_set_stroke_width(ctx, 16);
  graphics_draw_line(ctx, F2GPoint(particles[a].pos, bounds),
                     F2GPoint(particles[b].pos, bounds));

  graphics_context_set_stroke_width(ctx, 14);
  graphics_draw_line(ctx, F2GPoint(particles[b].pos, bounds),
                     F2GPoint(particles[c].pos, bounds));

  graphics_context_set_stroke_width(ctx, 12);
  graphics_draw_line(ctx, F2GPoint(particles[c].pos, bounds),
                     F2GPoint(particles[d].pos, bounds));
}

static void draw_head(GContext *ctx) {
  graphics_context_set_fill_color(
      ctx, PBL_IF_COLOR_ELSE(GColorLavenderIndigo, GColorBlack));
  GPoint pos = F2GPoint(particles[P_HEAD].pos, bounds);
  graphics_fill_circle(ctx, pos, 32);
  graphics_fill_rect(ctx, GRect(pos.x - 32, pos.y, 64, 32), 0, 0);
  graphics_context_set_stroke_color(ctx, GColorWhite);
  graphics_context_set_stroke_width(ctx, 6);
  graphics_draw_line(ctx, GPoint(pos.x - 10, pos.y - 12),
                     GPoint(pos.x - 10, pos.y - 10));
  graphics_draw_line(ctx, GPoint(pos.x + 10, pos.y - 12),
                     GPoint(pos.x + 10, pos.y - 10));

  graphics_context_set_stroke_width(ctx, 2);
  graphics_draw_arc(ctx, GRect(pos.x - 10, pos.y - 10, 20, 20),
                    GOvalScaleModeFillCircle, DEG_TO_TRIGANGLE(160),
                    DEG_TO_TRIGANGLE(210));
}

static void draw_frame(Layer *layer, GContext *ctx) {
  draw_tentacle(ctx, P_TENTACLE_1_ANCHOR, P_TENTACLE_1_TOP, P_TENTACLE_1_MIDDLE,
                P_TENTACLE_1_BOTTOM);
  draw_tentacle(ctx, P_TENTACLE_2_ANCHOR, P_TENTACLE_2_TOP, P_TENTACLE_2_MIDDLE,
                P_TENTACLE_2_BOTTOM);
  draw_tentacle(ctx, P_TENTACLE_3_ANCHOR, P_TENTACLE_3_TOP, P_TENTACLE_3_MIDDLE,
                P_TENTACLE_3_BOTTOM);

  draw_head(ctx);
}

static void new_frame(void *data) {
  frame++;
  physics_tick(particles, ARR_LEN(particles), springs, ARR_LEN(springs),
               gravity, FPoint(bounds.size.w * 16 / 2, bounds.size.h * 16 / 2));
  particles[P_TENTACLE_1_ANCHOR].pos =
      FAdd(particles[P_HEAD].pos, FPoint(-24 * 16, 24 * 16));
  particles[P_TENTACLE_2_ANCHOR].pos =
      FAdd(particles[P_HEAD].pos, FPoint(0, 24 * 16));
  particles[P_TENTACLE_3_ANCHOR].pos =
      FAdd(particles[P_HEAD].pos, FPoint(24 * 16, 24 * 16));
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
