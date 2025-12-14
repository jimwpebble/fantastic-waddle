#include <pebble.h>

static Window *s_window;
static TextLayer *s_text_layer;
static TextLayer *s_time_layer;

static void update_time() { 
  // Get a tm structure 
  time_t temp = time(NULL); 
  struct tm *tick_time = localtime(&temp); 
  WatchInfoModel wim = watch_info_get_model();

  // Write the current hours and minutes into a buffer 
  static char s_buffer[8]; 
  strftime(s_buffer, sizeof(s_buffer), clock_is_24h_style() ? "%H:%M" : "%I:%M", tick_time); 

  static char s_model_buffer[20];
  snprintf(s_model_buffer, 4, "%d ", wim);

  strcat(s_model_buffer, s_buffer);

  // Display this time on the TextLayer 
  text_layer_set_text(s_time_layer, s_model_buffer); 
}

static void tick_handler(  struct tm *tick_time, TimeUnits units_changed)   { 
  update_time(); 
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);


  // Create the TextLayer with specific bounds 
  s_time_layer = text_layer_create( GRect(0, PBL_IF_ROUND_ELSE(58, 52), bounds.size.w, 50));

  // Improve the layout to be more like a watchface
  text_layer_set_background_color(s_time_layer, GColorClear);
  text_layer_set_text_color(s_time_layer, GColorBlack);
  text_layer_set_text(s_time_layer, "00:00");
  text_layer_set_font(s_time_layer, fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD));
  text_layer_set_text_alignment(s_time_layer, GTextAlignmentCenter);

  // Add it as a child layer to the Window's root layer 
  layer_add_child(window_layer, text_layer_get_layer(s_time_layer));

  // Make sure the time is displayed from the start 
  update_time();
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_text_layer);
}

static void prv_init(void) {
  s_window = window_create();
  
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  const bool animated = true;
  window_stack_push(s_window, animated);
  // Register with TickTimerService 
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

static void prv_deinit(void) {
  window_destroy(s_window);
}

int main(void) {
  prv_init();

  APP_LOG(APP_LOG_LEVEL_DEBUG, "2015 12 10 Done initializing, pushed window: %p", s_window);

  app_event_loop();
  prv_deinit();
}
