#include <pebble.h>
#include <math.h>

static Window *s_window;
static TextLayer *s_text_layer;
static Layer *s_sweep_hand_layer;
char current_time_name[16]; 
int second_hand_length;
int start_time;


static  GPoint arrow_points[] = { 
  {20, 75}, 
  {100, 75}, 
  {100, 65}, 
  {120, 80}, // Arrow tip 
  {100, 95}, 
  {100, 85}, 
  {20, 85} 
}; 

static  uint32_t num_arrow_points = ARRAY_LENGTH(arrow_points); 
static  GPath *s_arrow_path;


static void reset_timer () {
  start_time = time(NULL);
};

static void accel_tap_handler(AccelAxisType axis, int32_t direction) {
  reset_timer();
}

static void sweep_hand_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  GPoint center = grect_center_point(&bounds);
  int seconds_since = time(NULL) - start_time;

  snprintf(current_time_name, sizeof(current_time_name), "%d", seconds_since+1);
  
  int32_t second_angle = TRIG_MAX_ANGLE * seconds_since / 60;
  GPoint second_hand = {
    .x = (int16_t)(sin_lookup(second_angle) * (int32_t)second_hand_length / TRIG_MAX_RATIO) + center.x,
    .y = (int16_t)(-cos_lookup(second_angle) * (int32_t)second_hand_length / TRIG_MAX_RATIO) + center.y,
  };

  // second hand
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_stroke_width(ctx, 3);
  graphics_draw_line(ctx, second_hand, center);

}

static void handle_second_tick(struct tm *tick_time, TimeUnits units_changed) {
  text_layer_set_text(s_text_layer, current_time_name);
  layer_mark_dirty(window_get_root_layer(s_window));
}

static void prv_select_click_handler(ClickRecognizerRef recognizer, void *context) {
  text_layer_set_text(s_text_layer, "Select");
}

static void prv_up_click_handler(ClickRecognizerRef recognizer, void *context) {
  text_layer_set_text(s_text_layer, "Up");
  reset_timer();
}

static void prv_down_click_handler(ClickRecognizerRef recognizer, void *context) {
  text_layer_set_text(s_text_layer, "Down");
  reset_timer();
}

static void prv_click_config_provider(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click_handler);
  window_single_click_subscribe(BUTTON_ID_UP, prv_up_click_handler);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_down_click_handler);
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  s_text_layer = text_layer_create(GRect(0, 65, bounds.size.w, 40));
  text_layer_set_text(s_text_layer, "00");
  text_layer_set_text_alignment(s_text_layer, GTextAlignmentCenter);

  GFont my_font = fonts_get_system_font(FONT_KEY_BITHAM_34_MEDIUM_NUMBERS); 
    text_layer_set_font(s_text_layer, my_font);

  GSize text_size = graphics_text_layout_get_content_size("00", my_font, bounds, GTextOverflowModeFill, GTextAlignmentCenter);
  
  //layer_set_frame(s_text_layer, GRect(0,bounds.size.h-text_size.h,bounds.size.w,text_size.h));

  layer_add_child(window_layer, text_layer_get_layer(s_text_layer));


  s_sweep_hand_layer = layer_create(bounds);
  second_hand_length = (bounds.size.w)+(bounds.size.h);
  layer_set_update_proc(s_sweep_hand_layer, sweep_hand_update_proc);
  layer_add_child(window_layer, s_sweep_hand_layer);

  // Create the GPath structure once 
  s_arrow_path = gpath_create((GPathInfo) { 
    .num_points = num_arrow_points, 
    .points = arrow_points }); 

  // You might want to translate the path to center it or position it correctly 
  gpath_move_to_d(s_arrow_path, GPoint(0, 0)); 
  // Create and set the layer's update proc 
  Layer *arrow_layer = layer_create(bounds); 
  layer_set_update_proc(arrow_layer, arrow_update_proc_filled); 
  layer_add_child(window_layer, arrow_layer);

  reset_timer();
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_text_layer);
  gpath_destroy(s_arrow_path);
}

static void prv_init(void) {
  s_window = window_create();
  window_set_click_config_provider(s_window, prv_click_config_provider);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  const bool animated = true;
  window_stack_push(s_window, animated);

  tick_timer_service_subscribe(SECOND_UNIT, handle_second_tick);
  accel_tap_service_subscribe(accel_tap_handler);
}

static void prv_deinit(void) {
  tick_timer_service_unsubscribe();
  accel_tap_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  prv_init();

  APP_LOG(APP_LOG_LEVEL_DEBUG, "Done initializing, pushed window: %p", s_window);

  app_event_loop();
  prv_deinit();
}
