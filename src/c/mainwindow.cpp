#include "mainwindow.h"

#include "buffer.h"
#include "buffered_text_layer.h"
#include "dataprovider.h"
#include "debug.h"
#include "eventmonitor.h"
#include "global.h"
#include "rect.h"
#include "settings.h"
#include "tapmonitor.h"
#include "vibes.h"
#include "weather.h"

// Hardcode the old screen sizes for now.
// Note that even on the round 180x180 screen most things were drawn
// with the same width/height, just shifted to a different top left corner
// point.
const GSize kDisplay = {144, 168};
// const GSize kDisplay = {PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT};

const Rect kScreen(SCREENLEFT, SCREENTOP, kDisplay.w - 8, 110);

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

bool tapTrigger = false;

struct LayerData {
  MainWindow *window;
  void (MainWindow::*proc)(Layer *, GContext *);
};

MainWindow::MainWindow(Settings &settings, DataProvider &provider,
                       TapMonitor &tm, EventMonitor &em, Vibes &vibes)
    : settings_(settings),
      tm_(tm),
      em_(em),
      vibes_(vibes),
      top_branding_(InfoSlot::TopBranding, provider, settings, tm),
      bottom_branding_(InfoSlot::BottomBranding, provider, settings, tm),
      four_char_slot_(InfoSlot::FourChar, provider, settings, tm),
      top_left_slot_(InfoSlot::TopLeft, provider, settings, tm),
      top_right_slot_(InfoSlot::TopRight, provider, settings, tm),
      bottom_left_slot_(InfoSlot::BottomLeft, provider, settings, tm),
      bottom_right_slot_(InfoSlot::BottomRight, provider, settings, tm),
      bottom_joined_slot_(InfoSlot::BottomJoined, provider, settings, tm),
      s_layer_hour(6),
      s_layer_second(3),
      s_layer_4char(5),
      s_layer_infobar_right(9),
      s_layer_infobar_left(9),
      s_layer_bottombar(17),
      s_layer_bottombar_left(9),
      s_layer_bottombar_right(9),
      s_layer_weatherTop(64),
      s_layer_weatherBottom(64),
      s_font_hour(resource_get_handle(RESOURCE_ID_FONT_HOUR_35)),
      s_font_second(resource_get_handle(RESOURCE_ID_FONT_SECOND_25)),
      s_font_hour_big(resource_get_handle(RESOURCE_ID_FONT_HOUR_BIG_42)),
      s_font_4char(resource_get_handle(RESOURCE_ID_FONT_FOURCHAR_16)),
      s_font_infobig(resource_get_handle(RESOURCE_ID_FONT_INFO_BIG_16)),
      s_font_infosmall(resource_get_handle(RESOURCE_ID_FONT_INFO_SMALL_16)),
      s_font_bat(resource_get_handle(RESOURCE_ID_FONT_BAT_16)) {
  window_ = window_create();
  window_set_user_data(window_, reinterpret_cast<void *>(this));
  WindowHandlers handlers = {};
  handlers.load = MainWindow::HandleLoad;
  handlers.unload = MainWindow::HandleUnload;
  window_set_window_handlers(window_, handlers);

  top_branding_.SetLayer(&s_layer_weatherTop);
  bottom_branding_.SetLayer(&s_layer_weatherBottom);
  four_char_slot_.SetLayer(&s_layer_4char);
  top_left_slot_.SetLayer(&s_layer_infobar_left);
  top_right_slot_.SetLayer(&s_layer_infobar_right);
  bottom_left_slot_.SetLayer(&s_layer_bottombar_left);
  bottom_right_slot_.SetLayer(&s_layer_bottombar_right);
  bottom_joined_slot_.SetLayer(&s_layer_bottombar);

  bt_connected_ = connection_service_peek_pebble_app_connection();

  em_.Subscribe(static_cast<EventMonitor::BatterySubscriber *>(this));
  em_.Subscribe(static_cast<EventMonitor::BTConnSubscriber *>(this));
}

MainWindow::~MainWindow() {
  em_.Unsubscribe(static_cast<EventMonitor::BatterySubscriber *>(this));
  em_.Unsubscribe(static_cast<EventMonitor::BTConnSubscriber *>(this));
  em_.Unsubscribe(static_cast<EventMonitor::TimeSubscriber *>(this));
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

// Helper function for vertical text alignment of weather boxes.
void vertical_alignment(BufferedTextLayer *layer, DataSource src,
                        GRect full_frame) {
  int want_lines = 2;
  const auto len = layer->text().strnlen();

  // TODO: if len >= 22 && len < 32, the following switch statement will set
  // want_lines anyway.
  if (len < 22 && src == DataSource::Location) {
    want_lines = 1;
  }
  if (len < 32) {
    switch (src) {
      case DataSource::Location:
      case DataSource::Temperatures:
      case DataSource::CurrentWeather:
      case DataSource::ForecastWeather:
      case DataSource::SunriseSunsetTimes:
      case DataSource::LocationAndSunriseSunsetTimes:
        want_lines = 1;
      default:
        break;
    }
  }

  Rect frame = full_frame;
  if (want_lines == 1) {
    frame.size.h /= 2;
    frame.origin.y +=
        frame.size.h / 2;  // Move down by a *quarter* of the original height
  }
  layer_set_frame(*layer, frame);
}

void MainWindow::OnLoad() {
  DEBUG_LOG("Main Window Load - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());

  window_set_background_color(window_, settings_.data().bgColor);

  // Get information about the Window
  Layer *window_layer = window_get_root_layer(window_);
  GRect bounds = layer_get_bounds(window_layer);

  DEBUG_LOG("Load Bitmap Sheets - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());

  // Load Bitmaps
  s_bitmap_background = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BG_TINY);
  s_bitmap_sheet_branding =
      gbitmap_create_with_resource(RESOURCE_ID_IMAGE_SHEET_BRANDING);
  s_bitmap_sheet_toggles =
      gbitmap_create_with_resource(RESOURCE_ID_IMAGE_SHEET_TOGGLES);
  s_bitmap_brand_labels =
      gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BUTTON_LABELS);

  DEBUG_LOG("Creating bitmaps - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());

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
      GRect(0,
            (settings_.data().brandingLogo > 0
                 ? (settings_.data().brandingLogo - 1) * 16
                 : 0),
            52, 16));
  s_bitmap_brand_top = gbitmap_create_as_sub_bitmap(
      s_bitmap_sheet_branding,
      GRect(52,
            (settings_.data().brandingTop > 0
                 ? (settings_.data().brandingTop - 1) * 9
                 : 0),
            76, 9));
  s_bitmap_brand_bottom = gbitmap_create_as_sub_bitmap(
      s_bitmap_sheet_branding,
      GRect(0,
            (settings_.data().brandingBottom > 0
                 ? ((settings_.data().brandingBottom - 1) * 12) + 48
                 : 0),
            128, 12));
  s_bitmap_toggle_enabled =
      gbitmap_create_as_sub_bitmap(s_bitmap_sheet_toggles, GRect(46, 0, 17, 4));
  s_bitmap_toggle_battery =
      gbitmap_create_as_sub_bitmap(s_bitmap_sheet_toggles, GRect(46, 4, 17, 4));
  s_bitmap_toggle_charge =
      gbitmap_create_as_sub_bitmap(s_bitmap_sheet_toggles, GRect(46, 8, 17, 4));
  s_bitmap_toggle_label = gbitmap_create_as_sub_bitmap(
      s_bitmap_sheet_toggles,
      GRect((settings_.data().toggleBold == true ? 23 : 0), 0, 23, 20));
  s_bitmap_toggle_pm =
      gbitmap_create_as_sub_bitmap(s_bitmap_sheet_toggles, GRect(46, 12, 6, 7));

  DEBUG_LOG("Setting Bitmap Palettes - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());

  auto cornerPalette = gbitmap_get_palette(s_bitmap_background);
  cornerPalette[0] = settings_.data().displayBorderColor;
  cornerPalette[1] = settings_.data().bgColor;
  cornerPalette[2] = settings_.data().displayColor;
  cornerPalette[3] = settings_.data().displayColor;

  auto brandingPalette = gbitmap_get_palette(s_bitmap_sheet_branding);
  brandingPalette[0] = settings_.data().bgBrandColor;
  brandingPalette[1] = settings_.data().bgColor;

  auto brandingPalette2 = gbitmap_get_palette(s_bitmap_brand_labels);
  brandingPalette2[0] = settings_.data().bgBrandColor;
  brandingPalette2[1] = settings_.data().bgColor;

  auto togglePalette = gbitmap_get_palette(s_bitmap_sheet_toggles);
  togglePalette[0] = settings_.data().displayTextColor;
  togglePalette[1] = settings_.data().displayColor;

  DEBUG_LOG("Creating layers - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());

  // Create background Layer
  s_layer_background = layer_create_with_data(bounds, sizeof(LayerData));
  {
    auto data =
        reinterpret_cast<LayerData *>(layer_get_data(s_layer_background));
    data->window = this;
    data->proc = &MainWindow::DrawBackgroundLayer;
  }
  layer_set_update_proc(s_layer_background, layer_update_proc);
  layer_add_child(window_get_root_layer(window_), s_layer_background);

  // Create Toggles Layer
  s_layer_toggle = layer_create_with_data(
      GRect(SCREENLEFT + 85, SCREENTOP + 3, 55, 22), sizeof(LayerData));
  {
    auto data = reinterpret_cast<LayerData *>(layer_get_data(s_layer_toggle));
    data->window = this;
    data->proc = &MainWindow::DrawTogglesLayer;
  }
  layer_set_update_proc(s_layer_toggle, layer_update_proc);
  layer_add_child(window_get_root_layer(window_), s_layer_toggle);

  // Create AM/PM toggle Layers
  s_layer_pm =
      bitmap_layer_create(GRect(SCREENLEFT + 13, SCREENTOP + 55, 10, 11));
  bitmap_layer_set_compositing_mode(s_layer_pm, GCompOpSet);
  bitmap_layer_set_bitmap(s_layer_pm, s_bitmap_toggle_pm);
  layer_set_hidden(bitmap_layer_get_layer(s_layer_pm), true);

  DEBUG_LOG("Configuring Layers - heap used %d", (int)heap_bytes_used());

  // Configure Main Time Layers
  if (settings_.data().mainTimeStyle == 1) {
    editTextLayer(
        s_layer_hour,
        GRect(kScreen.left() + 18, kScreen.top() + 48, kScreen.size.w - 36, 70),
        settings_.data().displayTextColor, GColorClear, s_font_hour,
        GTextAlignmentRight);
    layer_set_frame(bitmap_layer_get_layer(s_layer_pm),
                    GRect(kScreen.left() + 25, kScreen.top() + 55, 10, 11));
  } else if (settings_.data().mainTimeStyle == 2) {
    editTextLayer(
        s_layer_hour,
        GRect(kScreen.left() - 8, kScreen.top() + 45, kDisplay.w, 100),
        settings_.data().displayTextColor, GColorClear, s_font_hour_big,
        GTextAlignmentRight);
    layer_set_frame(bitmap_layer_get_layer(s_layer_pm),
                    GRect(SCREENLEFT + 12, SCREENTOP + 52, 10, 11));
  } else if (settings_.data().mainTimeStyle == 3) {
    editTextLayer(s_layer_hour,
                  GRect(kScreen.left() + 3, kScreen.top() + 48, 100, 70),
                  settings_.data().displayTextColor, GColorClear, s_font_hour,
                  GTextAlignmentRight);
    editTextLayer(s_layer_second,
                  GRect(SCREENLEFT + 96, SCREENTOP + 58, 40, 40),
                  settings_.data().displayTextColor, GColorClear, s_font_second,
                  GTextAlignmentRight);
    layer_set_frame(bitmap_layer_get_layer(s_layer_pm),
                    GRect(SCREENLEFT + 10, SCREENTOP + 55, 10, 11));
  }

  // Four Char Layer
  if (settings_.data().fourData != RegularDataSource::Disabled ||
      settings_.data().fourDataTap != RegularDataSource::Disabled)
    editTextLayer(s_layer_4char, Rect(kScreen.origin, 64, 20).Translate(9, 4),
                  settings_.data().displayTextColor, GColorClear, s_font_4char,
                  GTextAlignmentRight);

  // Top Infobar
  {
    const uint16_t hcrop = 5;
    auto bar = GRect(SCREENLEFT - 4 + hcrop, SCREENTOP + 25,
                     kDisplay.w - hcrop * 2, 20);
    auto halfWidth = bar.size.w / 2;

    auto left = bar;
    left.size.w = halfWidth;

    auto right = left;
    right.origin.x = bar.origin.x + bar.size.w - right.size.w;

    if (settings_.data().infoLeftStyle == 1) left.origin.y++;
    if (settings_.data().infoRightStyle == 1) right.origin.y++;

    if (settings_.data().infoLeftStyle != 0) {
      GFont font = (settings_.data().infoLeftStyle == 1) ? s_font_infosmall
                                                         : s_font_infobig;

      editTextLayer(s_layer_infobar_left, left,
                    settings_.data().displayTextColor, GColorClear, font,
                    GTextAlignmentCenter);
    }
    if (settings_.data().infoRightStyle != 0) {
      GFont font = (settings_.data().infoRightStyle == 1) ? s_font_infosmall
                                                          : s_font_infobig;

      editTextLayer(s_layer_infobar_right, right,
                    settings_.data().displayTextColor, GColorClear, font,
                    GTextAlignmentCenter);
    }
  }

  // Bottom Infobar
  {
    const int kBottomSlotGap = 0;
    const uint16_t hcrop = 10;
    auto bar = GRect(SCREENLEFT - 4 + hcrop, SCREENTOP + 90,
                     kDisplay.w - hcrop * 2, 20);
    if (settings_.data().bottomStyle == 1) bar.origin.y++;
    uint16_t halfWidth = (bar.size.w - kBottomSlotGap) / 2;

    auto left = bar;
    left.size.w = halfWidth;

    auto right = left;
    right.origin.x = bar.origin.x + bar.size.w - right.size.w;

    GFont font =
        (settings_.data().bottomStyle == 1) ? s_font_infosmall : s_font_infobig;

    editTextLayer(s_layer_bottombar, bar, settings_.data().displayTextColor,
                  GColorClear, font, GTextAlignmentCenter);
    editTextLayer(s_layer_bottombar_left, left,
                  settings_.data().displayTextColor, GColorClear, font,
                  GTextAlignmentCenter);
    editTextLayer(s_layer_bottombar_right, right,
                  settings_.data().displayTextColor, GColorClear, font,
                  GTextAlignmentCenter);
  }

  // Weather Box layer
  editTextLayer(
      s_layer_weatherTop, GRect(SCREENLEFT - 4, SCREENTOP - 29 - 4, 144, 28),
      settings_.data().bgTextColor, GColorClear,
      fonts_get_system_font(FONT_KEY_GOTHIC_14), GTextAlignmentCenter);
  editTextLayer(s_layer_weatherBottom,
                GRect(SCREENLEFT - 4, SCREENTOP - 29 + 139, 144, 28),
                settings_.data().bgTextColor, GColorClear,
                fonts_get_system_font(FONT_KEY_GOTHIC_14),
                GTextAlignmentCenter);
  text_layer_set_overflow_mode(s_layer_weatherTop, GTextOverflowModeWordWrap);
  text_layer_set_overflow_mode(s_layer_weatherBottom,
                               GTextOverflowModeWordWrap);
  top_branding_.SetUpdateCallback([](BufferedTextLayer *layer, DataSource src) {
    vertical_alignment(layer, src,
                       GRect(SCREENLEFT - 4, SCREENTOP - 29 - 4, 144, 28));
  });
  bottom_branding_.SetUpdateCallback(
      [](BufferedTextLayer *layer, DataSource src) {
        vertical_alignment(
            layer, src, GRect(SCREENLEFT - 4, SCREENTOP - 29 + 139, 144, 28));
      });

  DEBUG_LOG("Hiding Layers - heap used %d", (int)heap_bytes_used());

  // Sets the layer hidden or visible based on config
  layer_set_hidden(text_layer_get_layer(s_layer_hour),
                   settings_.data().mainTimeStyle == 0 ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_second),
                   settings_.data().mainTimeStyle != 3 ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_4char),
                   (settings_.data().fourData == RegularDataSource::Disabled &&
                    settings_.data().fourDataTap == RegularDataSource::Disabled)
                       ? true
                       : false);
  layer_set_hidden(text_layer_get_layer(s_layer_infobar_left),
                   settings_.data().infoLeftStyle == 0 ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_infobar_right),
                   settings_.data().infoRightStyle == 0 ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar), true);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar_left),
                   settings_.data().bottomStyle == 0 ? true : false);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar_right),
                   settings_.data().bottomStyle == 0 ? true : false);

  // Marks bg and toggle layer dirty to force a redraw
  layer_mark_dirty(s_layer_background);
  layer_mark_dirty(s_layer_toggle);

  DEBUG_LOG("Adding layers to window - heap used %d", (int)heap_bytes_used());

  // Add text layers
  layer_add_child(window_layer, text_layer_get_layer(s_layer_hour));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_second));
  layer_add_child(window_layer, bitmap_layer_get_layer(s_layer_pm));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_4char));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_infobar_left));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_infobar_right));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_bottombar));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_bottombar_left));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_bottombar_right));

  layer_add_child(window_layer, text_layer_get_layer(s_layer_weatherTop));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_weatherBottom));

  DEBUG_LOG("Handlers - heap used %d", (int)heap_bytes_used());

  // TAp handler
  tm_.Subscribe(this);

  DEBUG_LOG("Main Window Loaded - heap used %d", (int)heap_bytes_used());

  if (settings_.data().mainTimeStyle == 3)
    em_.Subscribe(this, SECOND_UNIT);
  else
    em_.Subscribe(this, MINUTE_UNIT);

  TimeTick(em_.GetTime(), SECOND_UNIT | MINUTE_UNIT);
}

void MainWindow::TapStateChanged(bool state) {
  tapTrigger = state;
  auto cfg = settings_.SlotConfig(InfoSlot::BottomJoined);
  bool showJoined = false;
  if (state && cfg.Tap != DataSource::Disabled) showJoined = true;
  if (!state && cfg.Normal != DataSource::Disabled) showJoined = true;
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar), !showJoined);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar_left), showJoined);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar_right), showJoined);
}

void MainWindow::BatteryStateChanged(BatteryState) {
  layer_mark_dirty(s_layer_toggle);
}

void MainWindow::BTConnStateChanged(bool connected) {
  if (connected == bt_connected_) {
    return;
  }
  if (!connected) {
    vibes_.Do(Vibes::Pattern(settings_.data().btDCVibe));
  } else if (connected) {
    vibes_.Do(Vibes::Pattern(settings_.data().btConVibe));
  }
  bt_connected_ = connected;
  layer_mark_dirty(s_layer_toggle);
}

void MainWindow::layer_update_proc(Layer *layer, GContext *ctx) {
  auto data = reinterpret_cast<LayerData *>(layer_get_data(layer));
  (data->window->*(data->proc))(layer, ctx);
}

void MainWindow::OnUnload() {
  // Service unload
  tm_.Unsubscribe(this);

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
}

// Builds the background layer
void MainWindow::DrawBackgroundLayer(Layer *layer, GContext *ctx) {
  DEBUG_LOG("background_update_proc");

  // Draw the BG bitmap
  // graphics_context_set_compositing_mode(ctx, GCompOpAssign);

  // graphics_context_set_fill_color(ctx, settings_.data().bgColor);
  // graphics_fill_rect(ctx, GRect(0, 0, 180, 180), 0, 0);

  // Draw the display box
  graphics_context_set_fill_color(ctx, settings_.data().displayColor);
  graphics_fill_rect(ctx, kScreen.Grow(3), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, settings_.data().displayBorderColor);
  graphics_fill_rect(ctx, kScreen.Grow(2), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, settings_.data().displayColor);
  graphics_fill_rect(ctx, kScreen, 0, GCornerNone);

  // Draw the corners
  graphics_context_set_fill_color(ctx, settings_.data().bgColor);
#if defined(PBL_RECT)
  const Rect corners = kScreen.Grow(4);

  gbitmap_set_bounds(s_bitmap_background, GRect(10, 10, 10, 10));
  graphics_draw_bitmap_in_rect(ctx, s_bitmap_background,
                               GRect(corners.left(), corners.top(), 10, 10));
  gbitmap_set_bounds(s_bitmap_background, GRect(0, 10, 10, 10));
  graphics_draw_bitmap_in_rect(
      ctx, s_bitmap_background,
      GRect(corners.right() - 10, corners.top(), 10, 10));
  gbitmap_set_bounds(s_bitmap_background, GRect(10, 0, 10, 10));
  graphics_draw_bitmap_in_rect(
      ctx, s_bitmap_background,
      GRect(corners.left(), corners.bottom() - 10, 10, 10));
  gbitmap_set_bounds(s_bitmap_background, GRect(0, 0, 10, 10));
  graphics_draw_bitmap_in_rect(
      ctx, s_bitmap_background,
      GRect(corners.right() - 10, corners.bottom() - 10, 10, 10));
#else
  graphics_draw_rotated_bitmap(ctx, s_bitmap_background, GPoint(0, 0),
                               DEG_TO_TRIGANGLE(90),
                               GPoint(SCREENLEFT + 154, SCREENTOP - 9));
  graphics_draw_rotated_bitmap(ctx, s_bitmap_background, GPoint(128, 23),
                               DEG_TO_TRIGANGLE(270),
                               GPoint(SCREENLEFT + 4, SCREENTOP - 10));
#endif

  // Show the W800 border...
  if (settings_.data().brandingStyle == 1) {
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_brand_bg,
        GRect(SCREENLEFT + 3, SCREENTOP + 3,
              gbitmap_get_bounds(s_bitmap_brand_bg).size.w,
              gbitmap_get_bounds(s_bitmap_brand_bg).size.h));
  } else if (settings_.data().brandingStyle == 2) {
    // ..or draw the UI Lines for W86
    graphics_context_set_fill_color(ctx, settings_.data().displayBorderColor);
    graphics_fill_rect(ctx, GRect(SCREENLEFT, SCREENTOP + 25, 75, 2), 0,
                       GCornerNone);
    graphics_fill_rect(ctx, GRect(SCREENLEFT + 75, SCREENTOP + 25, 1, 1), 0,
                       GCornerNone);
    graphics_fill_rect(ctx, GRect(SCREENLEFT + 76, SCREENTOP, 1, 25), 0,
                       GCornerNone);
  }

  if (settings_.data().brandingStyle != 0 &&
      settings_.data().brandingStyle != 3) {
    // Draw Toggle line
    graphics_context_set_fill_color(ctx, settings_.data().displayBorderColor);
    graphics_fill_rect(
        ctx,
        GRect(SCREENLEFT + 79, SCREENTOP + 26, PBL_IF_RECT_ELSE(57, 68), 1), 0,
        GCornerNone);
    graphics_fill_rect(
        ctx,
        GRect(SCREENLEFT + 80, SCREENTOP + 25, PBL_IF_RECT_ELSE(56, 68), 1), 0,
        GCornerNone);
  }

  if (settings_.data().brandingStyle != 0 &&
      settings_.data().brandingStyle != 2 &&
      settings_.data().brandingStyle != 4) {
    // Draw Bottom Line
    graphics_context_set_fill_color(ctx, settings_.data().displayBorderColor);
    graphics_fill_rect(
        ctx,
        GRect(PBL_IF_RECT_ELSE(kScreen.left(), SCREENLEFT - 8),
              kScreen.top() + 90,
              PBL_IF_RECT_ELSE(kScreen.right(), 180 - (SCREENLEFT - 9) * 2), 2),
        0, GCornerNone);
  }

  // If weather box is empty, draw the branding.
  if ((!tapTrigger &&
       settings_.data().weatherBoxTop == WeatherDataSource::Disabled) ||
      (tapTrigger &&
       settings_.data().weatherBoxTopTap == WeatherDataSource::Disabled)) {
#if defined(PBL_RECT)
    if (settings_.data().brandingTop != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_top,
          GRect(SCREENLEFT + 56, SCREENTOP - 20,
                gbitmap_get_bounds(s_bitmap_brand_top).size.w,
                gbitmap_get_bounds(s_bitmap_brand_top).size.h));
    if (settings_.data().brandingLogo != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_logo,
          GRect(SCREENLEFT + 4, SCREENTOP - 23,
                gbitmap_get_bounds(s_bitmap_brand_logo).size.w,
                gbitmap_get_bounds(s_bitmap_brand_logo).size.h));
#else
    if (settings_.data().brandingLogo != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_logo,
          GRect(90 - (gbitmap_get_bounds(s_bitmap_brand_logo).size.w / 2), 9,
                gbitmap_get_bounds(s_bitmap_brand_logo).size.w,
                gbitmap_get_bounds(s_bitmap_brand_logo).size.h));
    if (settings_.data().brandingTop != 0)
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
  if ((!tapTrigger &&
       settings_.data().weatherBoxBottom == WeatherDataSource::Disabled) ||
      (tapTrigger &&
       settings_.data().weatherBoxBottomTap == WeatherDataSource::Disabled)) {
    if (settings_.data().brandingBottom != 0)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_bottom,
          GRect(SCREENLEFT + 4, SCREENTOP + 121,
                gbitmap_get_bounds(s_bitmap_brand_bottom).size.w,
                gbitmap_get_bounds(s_bitmap_brand_bottom).size.h));
  }
#endif

// NExt/Prev/Light labels
#if defined(PBL_RECT)
  if (settings_.data().brandingLabel != 0) {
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
void MainWindow::DrawTogglesLayer(Layer *layer, GContext *ctx) {
  DEBUG_LOG("toggle_update_proc");

  // Draw the labels
  graphics_draw_bitmap_in_rect(
      ctx, s_bitmap_toggle_label,
      GRect(0, 0, gbitmap_get_bounds(s_bitmap_toggle_label).size.w,
            gbitmap_get_bounds(s_bitmap_toggle_label).size.h));

  // Battery
  auto battery = em_.GetBatteryState();
  if (settings_.data().batteryStyle == 1) {
    // Full bar
    if (battery.level >= 1 || battery.status == BatteryState::Charging) {
      graphics_context_set_fill_color(ctx, settings_.data().displayTextColor);
      graphics_context_set_stroke_color(ctx, settings_.data().displayTextColor);
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_toggle_charge,
          GRect(28, 0, gbitmap_get_bounds(s_bitmap_toggle_charge).size.w,
                gbitmap_get_bounds(s_bitmap_toggle_charge).size.h));
      graphics_fill_rect(
          ctx, GRect(30, 1, (battery.level == 10 ? 13 : battery.level + 2), 2),
          0, GCornerNone);
      if (battery.status != BatteryState::Charging) {
        graphics_fill_rect(
            ctx,
            GRect(31, 0, (battery.level == 10 ? 13 : battery.level + 2), 1), 0,
            GCornerNone);
        graphics_fill_rect(
            ctx,
            GRect(29, 3, (battery.level == 10 ? 13 : battery.level + 2), 1), 0,
            GCornerNone);
      }
    }
  } else if (settings_.data().batteryStyle == 2) {
    // Text
    char batBuf[8];
    if (battery.level >= 1 || battery.status == BatteryState::Charging) {
      snprintf(batBuf, sizeof(batBuf),
               battery.status == BatteryState::Charging ? "%d!" : "%d",
               battery.level * 10);
    } else {
      snprintf(batBuf, sizeof(batBuf), "!!!");
    }
    graphics_context_set_text_color(ctx, settings_.data().displayTextColor);
    graphics_draw_text(ctx, batBuf, s_font_bat, GRect(26, -11, 16, 16),
                       GTextOverflowModeWordWrap, GTextAlignmentRight, NULL);
  } else {
    if (battery.level >= 1 || battery.status == BatteryState::Charging) {
      // Toggle button
      graphics_context_set_fill_color(ctx, settings_.data().displayTextColor);
      graphics_context_set_stroke_color(ctx, settings_.data().displayTextColor);
      graphics_draw_bitmap_in_rect(
          ctx,
          (battery.status == BatteryState::Charging ? s_bitmap_toggle_charge
                                                    : s_bitmap_toggle_battery),
          GRect(28, 0, gbitmap_get_bounds(s_bitmap_toggle_charge).size.w,
                gbitmap_get_bounds(s_bitmap_toggle_charge).size.h));
      graphics_fill_rect(
          ctx, GRect(30, 1, (battery.level == 10 ? 13 : battery.level + 2), 1),
          0, GCornerNone);
      graphics_fill_rect(
          ctx, GRect(29, 2, (battery.level == 10 ? 13 : battery.level + 2), 1),
          0, GCornerNone);
    }
  }

  // BT
  if (bt_connected_)
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_toggle_enabled,
        GRect(28, 7, gbitmap_get_bounds(s_bitmap_toggle_enabled).size.w,
              gbitmap_get_bounds(s_bitmap_toggle_enabled).size.h));

  // QT
  if (quiet_time_is_active())
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_toggle_enabled,
        GRect(28, 14, gbitmap_get_bounds(s_bitmap_toggle_enabled).size.w,
              gbitmap_get_bounds(s_bitmap_toggle_enabled).size.h));
}

static inline const char *TimeFormat(bool show_zero) {
  if (clock_is_24h_style()) {
    if (show_zero)
      return "%H:%M";
    else
      return "%k:%M";
  } else {
    if (show_zero)
      return "%I:%M";
    else
      return "%l:%M";
  }
}

// Time update function
void MainWindow::TimeTick(struct tm *tick_time, TimeUnits units_changed) {
  // Hourly Vibration
  if (units_changed & HOUR_UNIT) {
    vibes_.Do(Vibes::Pattern(settings_.data().hourVibe));
  }

  char tmp[8] = {0};
  auto buf = BufferView(tmp, sizeof(tmp));

  // Time, Seconds
  if (settings_.data().mainTimeStyle == 3 && (units_changed & SECOND_UNIT)) {
    buf.strftime("%S", tick_time);
    s_layer_second.UpdateText(buf);
  }

  // Time, Minutes/Hours
  if (units_changed & MINUTE_UNIT) {
    buf.strftime(TimeFormat(settings_.data().showZero), tick_time);
    s_layer_hour.UpdateText(buf);

    bool pm_hidden = true;
    if (!clock_is_24h_style() && tick_time->tm_hour >= 12) {
      pm_hidden = false;
    }
    layer_set_hidden(bitmap_layer_get_layer(s_layer_pm), pm_hidden);
  }
}
