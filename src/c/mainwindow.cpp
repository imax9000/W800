#include "mainwindow.h"

#include "debug.h"
#include "global.h"
#include "vibes.h"
#include "weather.h"

// Fonts
GFont s_font_hour;
GFont s_font_second;
GFont s_font_hour_big;
GFont s_font_4char;
GFont s_font_infobig;
GFont s_font_infosmall;
GFont s_font_bat;

// Text Layers
TextLayer *s_layer_hour;
TextLayer *s_layer_second;
TextLayer *s_layer_4char;
TextLayer *s_layer_infobar_right;
TextLayer *s_layer_infobar_left;
TextLayer *s_layer_bottombar;

TextLayer *s_layer_weatherTop;
TextLayer *s_layer_weatherBottom;
TextLayer *s_layer_branding_top;
TextLayer *s_layer_branding_bottom;

// Canvas Bitmap Layer
Layer *s_layer_background;
Layer *s_layer_toggle;

// Bitmap Layers
BitmapLayer *s_layer_pm;

// Bitmaps
GBitmap *s_bitmap_sheet_branding;
GBitmap *s_bitmap_sheet_toggles;

GBitmap *s_bitmap_background;
GBitmap *s_bitmap_brand_logo;
GBitmap *s_bitmap_brand_top;
GBitmap *s_bitmap_brand_bottom;
GBitmap *s_bitmap_brand_labels;
GBitmap *s_bitmap_brand_bg;
GBitmap *s_bitmap_toggle_label;
GBitmap *s_bitmap_toggle_enabled;
GBitmap *s_bitmap_toggle_battery;
GBitmap *s_bitmap_toggle_charge;
GBitmap *s_bitmap_toggle_pm;

// Palettes
GColor *cornerPalette;
GColor *brandingPalette;
GColor *brandingPalette2;
GColor *togglePalette;

MainWindow::MainWindow(ClaySettings &settings) : settings_(settings) {
  window_ = window_create();
  window_set_user_data(window_, reinterpret_cast<void *>(this));
  WindowHandlers handlers = {
      .load = MainWindow::HandleLoad,
      .unload = MainWindow::HandleUnload,
  };
  window_set_window_handlers(window_, handlers);
}

MainWindow::~MainWindow() {
  if (window_ != NULL) {
    window_destroy(window_);
  }
}

void MainWindow::Show() { window_stack_push(window_, true); }

void MainWindow::HandleLoad(Window *w) {
  (reinterpret_cast<MainWindow *>(window_get_user_data(w)))->OnLoad();
}

void MainWindow::HandleUnload(Window *w) {
  (reinterpret_cast<MainWindow *>(window_get_user_data(w)))->OnUnload();
}

void MainWindow::OnLoad() {
#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Main Window Load - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif

  window_set_background_color(window_, conf.bgColor);

  // Get information about the Window
  Layer *window_layer = window_get_root_layer(window_);
  GRect bounds = layer_get_bounds(window_layer);

  // Create GFonts
#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Create Fonts - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif
  s_font_hour =
      fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_HOUR_35));
  s_font_hour_big =
      fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_HOUR_BIG_42));
  s_font_second =
      fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_SECOND_25));
  s_font_4char =
      fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_FOURCHAR_16));
  s_font_infobig =
      fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_INFO_BIG_16));
  s_font_infosmall = fonts_load_custom_font(
      resource_get_handle(RESOURCE_ID_FONT_INFO_SMALL_16));
  s_font_bat =
      fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BAT_16));

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG,
          "Load Bitmap Sheets - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif
  // Load Bitmaps
  s_bitmap_background = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BG_TINY);
  s_bitmap_sheet_branding =
      gbitmap_create_with_resource(RESOURCE_ID_IMAGE_SHEET_BRANDING);
  s_bitmap_sheet_toggles =
      gbitmap_create_with_resource(RESOURCE_ID_IMAGE_SHEET_TOGGLES);
  s_bitmap_brand_labels =
      gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BUTTON_LABELS);

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Creating bitmaps - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif
#if defined(PBL_RECT)
  s_bitmap_brand_bg =
      gbitmap_create_as_sub_bitmap(s_bitmap_background, GRect(20, 0, 74, 24));
#else
  s_bitmap_brand_bg =
      gbitmap_create_as_sub_bitmap(s_bitmap_background, GRect(0, 23, 74, 24));
  gbitmap_set_bounds(s_bitmap_background, GRect(0, 0, 128, 23));
#endif
  s_bitmap_brand_logo = gbitmap_create_as_sub_bitmap(
      s_bitmap_sheet_branding,
      GRect(0, (conf.brandingLogo > 0 ? (conf.brandingLogo - 1) * 16 : 0), 52,
            16));
  s_bitmap_brand_top = gbitmap_create_as_sub_bitmap(
      s_bitmap_sheet_branding,
      GRect(52, (conf.brandingTop > 0 ? (conf.brandingTop - 1) * 9 : 0), 76,
            9));
  s_bitmap_brand_bottom = gbitmap_create_as_sub_bitmap(
      s_bitmap_sheet_branding,
      GRect(
          0,
          (conf.brandingBottom > 0 ? ((conf.brandingBottom - 1) * 12) + 48 : 0),
          128, 12));
  s_bitmap_toggle_enabled =
      gbitmap_create_as_sub_bitmap(s_bitmap_sheet_toggles, GRect(46, 0, 17, 4));
  s_bitmap_toggle_battery =
      gbitmap_create_as_sub_bitmap(s_bitmap_sheet_toggles, GRect(46, 4, 17, 4));
  s_bitmap_toggle_charge =
      gbitmap_create_as_sub_bitmap(s_bitmap_sheet_toggles, GRect(46, 8, 17, 4));
  s_bitmap_toggle_label = gbitmap_create_as_sub_bitmap(
      s_bitmap_sheet_toggles,
      GRect((conf.toggleBold == true ? 23 : 0), 0, 23, 20));
  s_bitmap_toggle_pm =
      gbitmap_create_as_sub_bitmap(s_bitmap_sheet_toggles, GRect(46, 12, 6, 7));

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG,
          "Setting Bitmap Palettes - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif

  cornerPalette = gbitmap_get_palette(s_bitmap_background);
  cornerPalette[0] = conf.displayBorderColor;
  cornerPalette[1] = conf.bgColor;
  cornerPalette[2] = conf.displayColor;
  cornerPalette[3] = conf.displayColor;
  gbitmap_set_palette(s_bitmap_background, cornerPalette, false);

  brandingPalette = gbitmap_get_palette(s_bitmap_sheet_branding);
  brandingPalette[0] = conf.bgBrandColor;
  brandingPalette[1] = conf.bgColor;
  gbitmap_set_palette(s_bitmap_sheet_branding, brandingPalette, false);

  brandingPalette2 = gbitmap_get_palette(s_bitmap_brand_labels);
  brandingPalette2[0] = conf.bgBrandColor;
  brandingPalette2[1] = conf.bgColor;
  gbitmap_set_palette(s_bitmap_brand_labels, brandingPalette2, false);

  togglePalette = gbitmap_get_palette(s_bitmap_sheet_toggles);
  togglePalette[0] = conf.displayTextColor;
  togglePalette[1] = conf.displayColor;
  gbitmap_set_palette(s_bitmap_sheet_toggles, togglePalette, false);

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Creating layers - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif
  // Create background Layer
  s_layer_background = layer_create(bounds);
  layer_set_update_proc(s_layer_background, background_update_proc);
  layer_add_child(window_get_root_layer(window_), s_layer_background);

  // Create Toggles Layer
  s_layer_toggle = layer_create(GRect(SCREENLEFT + 85, SCREENTOP + 3, 55, 22));
  layer_set_update_proc(s_layer_toggle, toggle_update_proc);
  layer_add_child(window_get_root_layer(window_), s_layer_toggle);

  // Create AM/PM toggle Layers
  s_layer_pm =
      bitmap_layer_create(GRect(SCREENLEFT + 13, SCREENTOP + 55, 10, 11));
  bitmap_layer_set_compositing_mode(s_layer_pm, GCompOpSet);
  bitmap_layer_set_bitmap(s_layer_pm, s_bitmap_toggle_pm);
  layer_set_hidden(bitmap_layer_get_layer(s_layer_pm), true);

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Creating Text Layers - heap used %d",
          (int)heap_bytes_used());
#endif
  // Text Layers
  s_layer_hour = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_second = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_4char = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_infobar_right = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_infobar_left = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_bottombar = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_branding_top = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_branding_bottom = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_weatherTop = text_layer_create(GRect(0, 0, 0, 0));
  s_layer_weatherBottom = text_layer_create(GRect(0, 0, 0, 0));

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Configuring Layers - heap used %d",
          (int)heap_bytes_used());
#endif

  // Configure Main Time Layers
  if (conf.mainTimeStyle == 1) {
    editTextLayer(s_layer_hour, GRect(SCREENLEFT + 18, SCREENTOP + 48, 100, 70),
                  conf.displayTextColor, GColorClear, s_font_hour,
                  GTextAlignmentRight);
    layer_set_frame(bitmap_layer_get_layer(s_layer_pm),
                    GRect(SCREENLEFT + 25, SCREENTOP + 55, 10, 11));
  } else if (conf.mainTimeStyle == 2) {
    editTextLayer(s_layer_hour, GRect(SCREENLEFT - 8, SCREENTOP + 45, 144, 100),
                  conf.displayTextColor, GColorClear, s_font_hour_big,
                  GTextAlignmentRight);
    layer_set_frame(bitmap_layer_get_layer(s_layer_pm),
                    GRect(SCREENLEFT + 12, SCREENTOP + 52, 10, 11));
  } else if (conf.mainTimeStyle == 3) {
    editTextLayer(s_layer_hour, GRect(SCREENLEFT + 3, SCREENTOP + 48, 100, 70),
                  conf.displayTextColor, GColorClear, s_font_hour,
                  GTextAlignmentRight);
    editTextLayer(
        s_layer_second, GRect(SCREENLEFT + 96, SCREENTOP + 58, 40, 40),
        conf.displayTextColor, GColorClear, s_font_second, GTextAlignmentRight);
    layer_set_frame(bitmap_layer_get_layer(s_layer_pm),
                    GRect(SCREENLEFT + 10, SCREENTOP + 55, 10, 11));
  }

  // Four Char Layer
  if (conf.fourData != 0 || conf.fourDataTap != 0)
    editTextLayer(s_layer_4char, GRect(SCREENLEFT + 9, SCREENTOP + 4, 64, 20),
                  conf.displayTextColor, GColorClear, s_font_4char,
                  GTextAlignmentRight);

  // Top Infobar
  if (conf.infoLeftStyle == 1)
    editTextLayer(s_layer_infobar_left,
                  GRect(SCREENLEFT - 4, SCREENTOP + 26, 72, 20),
                  conf.displayTextColor, GColorClear, s_font_infosmall,
                  GTextAlignmentRight);
  else if (conf.infoLeftStyle == 2)
    editTextLayer(s_layer_infobar_left,
                  GRect(SCREENLEFT - 4, SCREENTOP + 25, 72, 20),
                  conf.displayTextColor, GColorClear, s_font_infobig,
                  GTextAlignmentRight);
  if (conf.infoRightStyle == 1)
    editTextLayer(s_layer_infobar_right,
                  GRect(SCREENLEFT + 69, SCREENTOP + 26, 72, 20),
                  conf.displayTextColor, GColorClear, s_font_infosmall,
                  GTextAlignmentLeft);
  else if (conf.infoRightStyle == 2)
    editTextLayer(
        s_layer_infobar_right, GRect(SCREENLEFT + 69, SCREENTOP + 25, 72, 20),
        conf.displayTextColor, GColorClear, s_font_infobig, GTextAlignmentLeft);

  // Bottom Infobar
  if (conf.bottomStyle == 1)
    editTextLayer(s_layer_bottombar,
                  GRect(SCREENLEFT - 4, SCREENTOP + 91, 144, 20),
                  conf.displayTextColor, GColorClear, s_font_infosmall,
                  GTextAlignmentCenter);
  else if (conf.bottomStyle == 2)
    editTextLayer(s_layer_bottombar,
                  GRect(SCREENLEFT - 4, SCREENTOP + 90, 144, 20),
                  conf.displayTextColor, GColorClear, s_font_infobig,
                  GTextAlignmentCenter);

  // Weather Box layer
  editTextLayer(
      s_layer_weatherTop, GRect(SCREENLEFT - 4, SCREENTOP - 29 - 4, 144, 28),
      conf.bgTextColor, GColorClear, fonts_get_system_font(FONT_KEY_GOTHIC_14),
      GTextAlignmentCenter);
  editTextLayer(s_layer_weatherBottom,
                GRect(SCREENLEFT - 4, SCREENTOP - 29 + 139, 144, 28),
                conf.bgTextColor, GColorClear,
                fonts_get_system_font(FONT_KEY_GOTHIC_14),
                GTextAlignmentCenter);
  text_layer_set_overflow_mode(s_layer_weatherTop, GTextOverflowModeWordWrap);
  text_layer_set_overflow_mode(s_layer_weatherBottom,
                               GTextOverflowModeWordWrap);

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Hiding Layers - heap used %d",
          (int)heap_bytes_used());
#endif

  // Sets the layer hidden or visible based on config
  layer_set_hidden(text_layer_get_layer(s_layer_hour),
                   conf.mainTimeStyle == 0 ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_second),
                   conf.mainTimeStyle != 3 ? true : false);
  layer_set_hidden(
      text_layer_get_layer(s_layer_4char),
      (conf.fourData == 0 && conf.fourDataTap == 0) ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_infobar_left),
                   conf.infoLeftStyle == 0 ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_infobar_right),
                   conf.infoRightStyle == 0 ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar),
                   conf.bottomStyle == 0 ? true : false);

  // Marks bg and toggle layer dirty to force a redraw
  layer_mark_dirty(s_layer_background);
  layer_mark_dirty(s_layer_toggle);

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Adding layers to window - heap used %d",
          (int)heap_bytes_used());
#endif

  // Add text layers
  layer_add_child(window_layer, text_layer_get_layer(s_layer_hour));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_second));
  layer_add_child(window_layer, bitmap_layer_get_layer(s_layer_pm));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_4char));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_infobar_left));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_infobar_right));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_bottombar));

  layer_add_child(window_layer, text_layer_get_layer(s_layer_branding_top));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_branding_bottom));

  layer_add_child(window_layer, text_layer_get_layer(s_layer_weatherTop));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_weatherBottom));

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Handlers - heap used %d",
          (int)heap_bytes_used());
#endif

  // Bluetooth
  connection_service_subscribe(
      (ConnectionHandlers){.pebble_app_connection_handler = handle_bluetooth});
  handle_bluetooth(bluetooth_connection_service_peek());

  // Battery
  battery_state_service_subscribe(handle_battery);
  handle_battery(battery_state_service_peek());

#if defined(PBL_HEALTH)
  // Attempt to subscribe
  if (conf.enHealth) {
    if (!health_service_events_subscribe(handle_health, NULL))
      APP_LOG(APP_LOG_LEVEL_ERROR, "Health not available!");
    else
      health_service_set_heart_rate_sample_period(0);
  }
#endif

  // TAp handler
  accel_tap_service_subscribe(handle_tap);

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Main Window Loaded - heap used %d",
          (int)heap_bytes_used());
#endif
  timeInit();
}

void MainWindow::OnUnload() {
  // Service unload
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  health_service_events_unsubscribe();
  accel_tap_service_unsubscribe();

  // Destroy TextLayer
  text_layer_destroy(s_layer_hour);
  text_layer_destroy(s_layer_second);
  text_layer_destroy(s_layer_4char);
  text_layer_destroy(s_layer_infobar_right);
  text_layer_destroy(s_layer_infobar_left);
  text_layer_destroy(s_layer_bottombar);
  text_layer_destroy(s_layer_branding_top);
  text_layer_destroy(s_layer_branding_bottom);
  text_layer_destroy(s_layer_weatherTop);
  text_layer_destroy(s_layer_weatherBottom);

  // Destroy canvas BG layer
  layer_destroy(s_layer_background);
  layer_destroy(s_layer_toggle);

  // Destroy GBitmap
  gbitmap_destroy(s_bitmap_brand_bg);

  gbitmap_destroy(s_bitmap_brand_logo);
  gbitmap_destroy(s_bitmap_brand_top);
  gbitmap_destroy(s_bitmap_brand_bottom);
  gbitmap_destroy(s_bitmap_toggle_label);
  gbitmap_destroy(s_bitmap_toggle_battery);
  gbitmap_destroy(s_bitmap_toggle_enabled);
  gbitmap_destroy(s_bitmap_brand_labels);

  gbitmap_destroy(s_bitmap_toggle_charge);
  gbitmap_destroy(s_bitmap_toggle_pm);

  gbitmap_destroy(s_bitmap_background);
  gbitmap_destroy(s_bitmap_sheet_branding);
  gbitmap_destroy(s_bitmap_sheet_toggles);

  // Destroy BitmapLayer
  bitmap_layer_destroy(s_layer_pm);

  // Unload GFont
  fonts_unload_custom_font(s_font_hour);
  fonts_unload_custom_font(s_font_hour_big);
  fonts_unload_custom_font(s_font_second);
  fonts_unload_custom_font(s_font_4char);
  fonts_unload_custom_font(s_font_infobig);
  fonts_unload_custom_font(s_font_infosmall);
  fonts_unload_custom_font(s_font_bat);
}

// Keeps track of the FourCharSlot data and tap updates.
void update_fourSlot(bool tap) {
  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "update_fourSlot");

  // We allow regular updates only when tap is not activated.
  if ((tap && tapTrigger) || (!tap && !tapTrigger)) {
    // 4char
    snprintf(s_bufferFourData, sizeof(s_bufferFourData), "%4s",
             conf.fourCaps ? upcase(getSlotData(s_bufferFourData, tap))
                           : getSlotData(s_bufferFourData, tap));
    text_layer_set_text(s_layer_4char, s_bufferFourData);

    // Info Bar
    snprintf(s_bufferInfoLeft, sizeof(s_bufferInfoLeft),
             conf.infoLeftStyle == 1 ? "%8s" : "%6s",
             upcase(getSlotData(s_bufferInfoLeft, tap)));
    text_layer_set_text(s_layer_infobar_left, s_bufferInfoLeft);

    snprintf(s_bufferInfoRight, sizeof(s_bufferInfoRight),
             conf.infoRightStyle == 1 ? "%-8s" : "%-6s",
             upcase(getSlotData(s_bufferInfoRight, tap)));
    text_layer_set_text(s_layer_infobar_right, s_bufferInfoRight);

    // Bottom bar
    snprintf(s_bufferBottomLeft, sizeof(s_bufferBottomLeft), "%s",
             getSlotData(s_bufferBottomLeft, tap));
    snprintf(s_bufferBottomRight, sizeof(s_bufferBottomRight), "%s",
             getSlotData(s_bufferBottomRight, tap));
    snprintf(s_bufferBottom, sizeof(s_bufferBottom),
             conf.bottomStyle == 1 ? "%8s%-8s" : "%6s%-6s",
             upcase(s_bufferBottomLeft), upcase(s_bufferBottomRight));
    text_layer_set_text(s_layer_bottombar, s_bufferBottom);

    setWeatherData(s_layer_weatherTop, s_bufferWeatherTop,
                   sizeof(s_bufferWeatherTop), tap);
    setWeatherData(s_layer_weatherBottom, s_bufferWeatherBottom,
                   sizeof(s_bufferWeatherBottom), tap);
  }
}

// Builds the background layer
void background_update_proc(Layer *layer, GContext *ctx) {
  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "background_update_proc");

  // Draw the BG bitmap
  // graphics_context_set_compositing_mode(ctx, GCompOpAssign);

  // graphics_context_set_fill_color(ctx, conf.bgColor);
  // graphics_fill_rect(ctx, GRect(0, 0, 180, 180), 0, 0);

  // Draw the display box
  graphics_context_set_fill_color(ctx, conf.displayColor);
  graphics_fill_rect(ctx, GRect(SCREENLEFT - 3, SCREENTOP - 3, 142, 116), 0,
                     GCornerNone);
  graphics_context_set_fill_color(ctx, conf.displayBorderColor);
  graphics_fill_rect(ctx, GRect(SCREENLEFT - 2, SCREENTOP - 2, 140, 114), 0,
                     GCornerNone);
  graphics_context_set_fill_color(ctx, conf.displayColor);
  graphics_fill_rect(ctx, GRect(SCREENLEFT, SCREENTOP, 136, 110), 0,
                     GCornerNone);

  // Draw the corners
  graphics_context_set_fill_color(ctx, conf.bgColor);
#if defined(PBL_RECT)
  gbitmap_set_bounds(s_bitmap_background, GRect(10, 10, 10, 10));
  graphics_draw_bitmap_in_rect(ctx, s_bitmap_background,
                               GRect(SCREENLEFT - 4, SCREENTOP - 4, 10, 10));
  gbitmap_set_bounds(s_bitmap_background, GRect(0, 10, 10, 10));
  graphics_draw_bitmap_in_rect(ctx, s_bitmap_background,
                               GRect(SCREENLEFT + 130, SCREENTOP - 4, 10, 10));
  gbitmap_set_bounds(s_bitmap_background, GRect(10, 0, 10, 10));
  graphics_draw_bitmap_in_rect(ctx, s_bitmap_background,
                               GRect(SCREENLEFT - 4, SCREENTOP + 104, 10, 10));
  gbitmap_set_bounds(s_bitmap_background, GRect(0, 0, 10, 10));
  graphics_draw_bitmap_in_rect(
      ctx, s_bitmap_background,
      GRect(SCREENLEFT + 130, SCREENTOP + 104, 10, 10));
#else
  graphics_draw_rotated_bitmap(ctx, s_bitmap_background, GPoint(0, 0),
                               DEG_TO_TRIGANGLE(90),
                               GPoint(SCREENLEFT + 154, SCREENTOP - 9));
  graphics_draw_rotated_bitmap(ctx, s_bitmap_background, GPoint(128, 23),
                               DEG_TO_TRIGANGLE(270),
                               GPoint(SCREENLEFT + 4, SCREENTOP - 10));
#endif

  // Show the W800 border...
  if (conf.brandingStyle == 1) {
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_brand_bg,
        GRect(SCREENLEFT + 3, SCREENTOP + 3,
              gbitmap_get_bounds(s_bitmap_brand_bg).size.w,
              gbitmap_get_bounds(s_bitmap_brand_bg).size.h));
  } else if (conf.brandingStyle == 2) {
    // ..or draw the UI Lines for W86
    graphics_context_set_fill_color(ctx, conf.displayBorderColor);
    graphics_fill_rect(ctx, GRect(SCREENLEFT, SCREENTOP + 25, 75, 2), 0,
                       GCornerNone);
    graphics_fill_rect(ctx, GRect(SCREENLEFT + 75, SCREENTOP + 25, 1, 1), 0,
                       GCornerNone);
    graphics_fill_rect(ctx, GRect(SCREENLEFT + 76, SCREENTOP, 1, 25), 0,
                       GCornerNone);
  }

  if (conf.brandingStyle != 0 && conf.brandingStyle != 3) {
    // Draw Toggle line
    graphics_context_set_fill_color(ctx, conf.displayBorderColor);
    graphics_fill_rect(
        ctx,
        GRect(SCREENLEFT + 79, SCREENTOP + 26, PBL_IF_RECT_ELSE(57, 68), 1), 0,
        GCornerNone);
    graphics_fill_rect(
        ctx,
        GRect(SCREENLEFT + 80, SCREENTOP + 25, PBL_IF_RECT_ELSE(56, 68), 1), 0,
        GCornerNone);
  }

  if (conf.brandingStyle != 0 && conf.brandingStyle != 2 &&
      conf.brandingStyle != 4) {
    // Draw Bottom Line
    graphics_context_set_fill_color(ctx, conf.displayBorderColor);
    graphics_fill_rect(
        ctx,
        GRect(
            PBL_IF_RECT_ELSE(SCREENLEFT, SCREENLEFT - 8), SCREENTOP + 90,
            PBL_IF_RECT_ELSE(144 - SCREENLEFT * 2, 180 - (SCREENLEFT - 9) * 2),
            2),
        0, GCornerNone);
  }

  // If weather box is empty, draw the branding.
  if ((!tapTrigger && conf.weatherBoxTop == 0) ||
      (tapTrigger && conf.weatherBoxTopTap == 0)) {
#if defined(PBL_RECT)
    if (conf.brandingTop != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_top,
          GRect(SCREENLEFT + 56, SCREENTOP - 20,
                gbitmap_get_bounds(s_bitmap_brand_top).size.w,
                gbitmap_get_bounds(s_bitmap_brand_top).size.h));
    if (conf.brandingLogo != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_logo,
          GRect(SCREENLEFT + 4, SCREENTOP - 23,
                gbitmap_get_bounds(s_bitmap_brand_logo).size.w,
                gbitmap_get_bounds(s_bitmap_brand_logo).size.h));
#else
    if (conf.brandingLogo != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_logo,
          GRect(90 - (gbitmap_get_bounds(s_bitmap_brand_logo).size.w / 2), 9,
                gbitmap_get_bounds(s_bitmap_brand_logo).size.w,
                gbitmap_get_bounds(s_bitmap_brand_logo).size.h));
    if (conf.brandingTop != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_top,
          GRect(90 - (gbitmap_get_bounds(s_bitmap_brand_top).size.w / 2),
                168 - gbitmap_get_bounds(s_bitmap_brand_top).size.h,
                gbitmap_get_bounds(s_bitmap_brand_top).size.w,
                gbitmap_get_bounds(s_bitmap_brand_top).size.h));
#endif
  }

// Bottom Branding
#if defined(PBL_RECT)
  if ((!tapTrigger && conf.weatherBoxBottom == 0) ||
      (tapTrigger && conf.weatherBoxBottomTap == 0)) {
    if (conf.brandingBottom != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_bottom,
          GRect(SCREENLEFT + 4, SCREENTOP + 121,
                gbitmap_get_bounds(s_bitmap_brand_bottom).size.w,
                gbitmap_get_bounds(s_bitmap_brand_bottom).size.h));
  }
#endif

// NExt/Prev/Light labels
#if defined(PBL_RECT)
  if (conf.brandingLabel != 0) {
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_brand_labels,
        GRect(SCREENLEFT - 9, SCREENTOP - 50,
              gbitmap_get_bounds(s_bitmap_brand_labels).size.w,
              gbitmap_get_bounds(s_bitmap_brand_labels).size.h));
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_brand_labels,
        GRect(SCREENLEFT + 135, SCREENTOP - 49,
              gbitmap_get_bounds(s_bitmap_brand_labels).size.w,
              gbitmap_get_bounds(s_bitmap_brand_labels).size.h));
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_brand_labels,
        GRect(SCREENLEFT + 135, SCREENTOP + 117,
              gbitmap_get_bounds(s_bitmap_brand_labels).size.w,
              gbitmap_get_bounds(s_bitmap_brand_labels).size.h));
  }
#endif
}

// Builds the toggle layer
void toggle_update_proc(Layer *layer, GContext *ctx) {
  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "toggle_update_proc");

  // Draw the labels
  graphics_draw_bitmap_in_rect(
      ctx, s_bitmap_toggle_label,
      GRect(0, 0, gbitmap_get_bounds(s_bitmap_toggle_label).size.w,
            gbitmap_get_bounds(s_bitmap_toggle_label).size.h));

  // Battery
  if (conf.batteryStyle == 1) {
    // Full bar
    if (batteryLevel >= 1 || batteryCharge == 1) {
      graphics_context_set_fill_color(ctx, conf.displayTextColor);
      graphics_context_set_stroke_color(ctx, conf.displayTextColor);
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_toggle_charge,
          GRect(28, 0, gbitmap_get_bounds(s_bitmap_toggle_charge).size.w,
                gbitmap_get_bounds(s_bitmap_toggle_charge).size.h));
      graphics_fill_rect(
          ctx, GRect(30, 1, (batteryLevel == 10 ? 13 : batteryLevel + 2), 2), 0,
          GCornerNone);
      if (batteryCharge != 1) {
        graphics_fill_rect(
            ctx, GRect(31, 0, (batteryLevel == 10 ? 13 : batteryLevel + 2), 1),
            0, GCornerNone);
        graphics_fill_rect(
            ctx, GRect(29, 3, (batteryLevel == 10 ? 13 : batteryLevel + 2), 1),
            0, GCornerNone);
      }
    }
  } else if (conf.batteryStyle == 2) {
    // Text
    char batBuf[8];
    if (batteryLevel >= 1 || batteryCharge == 1) {
      snprintf(batBuf, sizeof(batBuf), batteryCharge == 1 ? "%d!" : "%d",
               batteryLevel * 10);
    } else {
      snprintf(batBuf, sizeof(batBuf), "!!!");
    }
    graphics_context_set_text_color(ctx, conf.displayTextColor);
    graphics_draw_text(ctx, batBuf, s_font_bat, GRect(26, -11, 16, 16),
                       GTextOverflowModeWordWrap, GTextAlignmentRight, NULL);
  } else {
    if (batteryLevel >= 1 || batteryCharge == 1) {
      // Toggle button
      graphics_context_set_fill_color(ctx, conf.displayTextColor);
      graphics_context_set_stroke_color(ctx, conf.displayTextColor);
      graphics_draw_bitmap_in_rect(
          ctx,
          (batteryCharge == 1 ? s_bitmap_toggle_charge
                              : s_bitmap_toggle_battery),
          GRect(28, 0, gbitmap_get_bounds(s_bitmap_toggle_charge).size.w,
                gbitmap_get_bounds(s_bitmap_toggle_charge).size.h));
      graphics_fill_rect(
          ctx, GRect(30, 1, (batteryLevel == 10 ? 13 : batteryLevel + 2), 1), 0,
          GCornerNone);
      graphics_fill_rect(
          ctx, GRect(29, 2, (batteryLevel == 10 ? 13 : batteryLevel + 2), 1), 0,
          GCornerNone);
    }
  }

  // BT
  if (bluetoothState)
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_toggle_enabled,
        GRect(28, 7, gbitmap_get_bounds(s_bitmap_toggle_enabled).size.w,
              gbitmap_get_bounds(s_bitmap_toggle_enabled).size.h));

  // QT
  if (quietTimeState)
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_toggle_enabled,
        GRect(28, 14, gbitmap_get_bounds(s_bitmap_toggle_enabled).size.w,
              gbitmap_get_bounds(s_bitmap_toggle_enabled).size.h));
}

// Time update function
void update_time(struct tm *tick_time, TimeUnits units_changed, bool firstRun) {
  if (DEBUG)
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Time Tick - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());

  // Hourly Vibration
  if (units_changed & HOUR_UNIT && !quietTimeState && conf.hourVibe) {
    Vibes::GetInstance().Do(Vibes::Pattern(conf.hourVibe));
  }

  // Handle the tap countdown
  if (tapTrigger && units_changed & SECOND_UNIT) {
    if (tapDuration > 0) {
      tapDuration = tapDuration - 1;
    }
    if (tapDuration <= 0) {
      // Unsubscribe back to the minute tick service if seconds aren't needed
      // anymore
      if (conf.mainTimeStyle != 3) {
        tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
      }
      tapDuration = 0;
      tapTrigger = false;
      // layer_mark_dirty(s_layer_background);
      update_fourSlot(false);
    }
  }

  // Time, Seconds
  if (conf.mainTimeStyle == 3 && (units_changed & SECOND_UNIT || firstRun)) {
    strftime(s_bufferSecond, sizeof(s_bufferSecond), "%S", tick_time);
    text_layer_set_text(s_layer_second, s_bufferSecond);
  }

  // Time, Minutes/Hours (Also weather update)
  if (units_changed & MINUTE_UNIT || firstRun) {
    // Poll for Quiet Time
    quietTimeState = quiet_time_is_active();

    // Check for weather update, assuming we need to and haven't retried in a
    // while
    if (weather.retryTimer > 0) weather.retryTimer--;
    if ((time(NULL) - weather.timeStamp) >
        (conf.weatherUpdateRate < 15 ? conf.weatherUpdateRate * 3600
                                     : conf.weatherUpdateRate * 60)) {
      if (DEBUG)
        APP_LOG(APP_LOG_LEVEL_DEBUG,
                "Weather Weather Update:  %lu > %d, try %d, timer %d",
                (time(NULL) - weather.timeStamp),
                (conf.weatherUpdateRate < 15 ? conf.weatherUpdateRate * 3600
                                             : conf.weatherUpdateRate * 60),
                weather.retryCount, weather.retryTimer);
      if (weather.retryTimer == 0) get_weather();
    }

    strftime(s_bufferHour, sizeof(s_bufferHour),
             clock_is_24h_style() ? (conf.showZero ? "%H:%M" : "%k:%M")
                                  : (conf.showZero ? "%I:%M" : "%l:%M"),
             tick_time);
    layer_set_hidden(
        bitmap_layer_get_layer(s_layer_pm),
        (clock_is_24h_style() ? true
                              : (tick_time->tm_hour >= 12 ? false : true)));
    text_layer_set_text(s_layer_hour, s_bufferHour);
    update_fourSlot(false);
  }
}
