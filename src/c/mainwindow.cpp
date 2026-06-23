#include "mainwindow.h"

#include "buffered_text_layer.h"
#include "c/settings_defs.h"
#include "dataprovider.h"
#include "debug.h"
#include "eventmonitor.h"
#include "global.h"
#include "rect.h"
#include "settings.h"
#include "tapmonitor.h"
#include "vibes.h"

// Hardcode the old screen sizes for now.
// Note that even on the round 180x180 screen most things were drawn
// with the same width/height, just shifted to a different top left corner
// point.
// const GSize kDisplay = {144, 168};
const GSize kDisplay = {PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT};

#ifdef PBL_RECT
static const Rect kWorkArea = Rect(0, 0, kDisplay);
#elif defined(PBL_ROUND)
static const Rect kWorkArea =
    Rect(0, 0, PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT).Inset(GEdgeInsets(6, 0));
#endif

const auto [kTopSection, kScreenArea, kBottomSection] =
    kWorkArea.VSplit<25, -1, 25>();

namespace screen {
static const auto screenArea = kScreenArea.MoveTo({0, 0});
static const auto lcdArea = screenArea
#ifdef PBL_ROUND
                                .Inset(GEdgeInsets(0, 18))
#endif
                                .Crop(4);
constexpr auto multiplier =
#if PBL_DISPLAY_HEIGHT > 200
    1.5
#else
    1
#endif
    ;
const auto [topArea, topInfoBar, timeArea, bottomLine, bottomInfoBar] =
    lcdArea.VSplit<int(25 * multiplier), int(20 * multiplier), -1, 2,
                   int(18 * multiplier)>();

const auto [fourCharSlot, toggles] = topArea.HSplit<-1, 51>();
}  // namespace screen

const Rect kScreen(SCREENLEFT, SCREENTOP, kDisplay.w - 8, 110);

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
      top_weatherbox_(InfoSlot::TopBranding, provider, settings, tm),
      bottom_weatherbox_(InfoSlot::BottomBranding, provider, settings, tm),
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
      s_font_bat(resource_get_handle(RESOURCE_ID_FONT_BAT_16)),
      s_bitmap_background(RESOURCE_ID_IMAGE_BG_TINY),
      s_bitmap_sheet_branding(RESOURCE_ID_IMAGE_SHEET_BRANDING),
      s_bitmap_sheet_toggles(RESOURCE_ID_IMAGE_SHEET_TOGGLES),
      s_bitmap_brand_labels(RESOURCE_ID_IMAGE_BUTTON_LABELS),
      s_bitmap_brand_bg(
          s_bitmap_background,
          PBL_IF_RECT_ELSE(GRect(20, 0, 74, 24), GRect(0, 23, 74, 24))),
      s_bitmap_brand_logo(
          s_bitmap_sheet_branding,
          GRect(0,
                (settings_.data().brandingLogo != TopLogo::None
                     ? (int(settings_.data().brandingLogo) - 1) * 16
                     : 0),
                52, 16)),
      s_bitmap_brand_top(
          s_bitmap_sheet_branding,
          GRect(52,
                (settings_.data().brandingTop != TopSlogan::None
                     ? (int(settings_.data().brandingTop) - 1) * 9
                     : 0),
                76, 9)),
      s_bitmap_brand_bottom(
          s_bitmap_sheet_branding,
          GRect(0,
                (settings_.data().brandingBottom != BottomSlogan::None
                     ? ((int(settings_.data().brandingBottom) - 1) * 12) + 48
                     : 0),
                128, 12)),
      s_bitmap_toggle_enabled(s_bitmap_sheet_toggles, GRect(46, 0, 17, 4)),
      s_bitmap_toggle_battery(s_bitmap_sheet_toggles, GRect(46, 4, 17, 4)),
      s_bitmap_toggle_charge(s_bitmap_sheet_toggles, GRect(46, 8, 17, 4)),
      s_bitmap_toggle_label(
          s_bitmap_sheet_toggles,
          GRect((settings_.data().toggleBold == true ? 23 : 0), 0, 23, 20)),
      s_bitmap_toggle_pm(s_bitmap_sheet_toggles, GRect(46, 12, 6, 7)),
      label_light(s_bitmap_brand_labels, Rect(5, 22, 5, 22)),
      label_next(s_bitmap_brand_labels, Rect(0, 0, 5, 22)),
      label_prev(s_bitmap_brand_labels, Rect(0, 22, 5, 22)),
      s_layer_pm(GRect(SCREENLEFT + 13, SCREENTOP + 55, 10, 11)),
      s_layer_background(Rect(0, 0, PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT)
                             .Dump("s_layer_background"),
                         sizeof(LayerData)),
      layer_screen_(kScreenArea.Dump("layer_screen"), sizeof(LayerData)),
      s_layer_toggle(Rect(SCREENLEFT + 85, SCREENTOP + 3, 55, 22)
                         .RelativeTo(kScreenArea)
                         .Dump("s_layer_toggle"),
                     sizeof(LayerData)) {
  window_ = window_create();
  window_set_user_data(window_, reinterpret_cast<void *>(this));
  WindowHandlers handlers = {};
  handlers.load = MainWindow::HandleLoad;
  handlers.unload = MainWindow::HandleUnload;
  window_set_window_handlers(window_, handlers);

  top_weatherbox_.SetLayer(&s_layer_weatherTop);
  bottom_weatherbox_.SetLayer(&s_layer_weatherBottom);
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

#if !defined(PBL_RECT)
  gbitmap_set_bounds(s_bitmap_background, GRect(0, 0, 128, 23));
#endif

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
  {
    auto data =
        reinterpret_cast<LayerData *>(layer_get_data(s_layer_background));
    data->window = this;
    data->proc = &MainWindow::DrawBackgroundLayer;
  }
  layer_set_update_proc(s_layer_background, layer_update_proc);
  layer_add_child(window_get_root_layer(window_), s_layer_background);

  // Create screen layer
  {
    auto data = reinterpret_cast<LayerData *>(layer_get_data(layer_screen_));
    data->window = this;
    data->proc = &MainWindow::DrawScreenLayer;
  }
  layer_set_update_proc(layer_screen_, layer_update_proc);
  layer_add_child(s_layer_background, layer_screen_);

  // Create Toggles Layer
  {
    auto data = reinterpret_cast<LayerData *>(layer_get_data(s_layer_toggle));
    data->window = this;
    data->proc = &MainWindow::DrawTogglesLayer;
  }
  layer_set_update_proc(s_layer_toggle, layer_update_proc);
  layer_add_child(layer_screen_, s_layer_toggle);

  // Create AM/PM toggle Layers
  bitmap_layer_set_compositing_mode(s_layer_pm, GCompOpSet);
  bitmap_layer_set_bitmap(s_layer_pm, s_bitmap_toggle_pm);
  layer_set_hidden(bitmap_layer_get_layer(s_layer_pm), true);

  DEBUG_LOG("Configuring Layers - heap used %d", (int)heap_bytes_used());

  ConfigureScreenLayer();

  // Weather Box layer
  s_layer_weatherTop.Configure(
      kTopSection.CropBottom(1).GrowTop(4).Dump("s_layer_weatherTop"),
      settings_.data().bgTextColor, GColorClear,
      fonts_get_system_font(FONT_KEY_GOTHIC_14), GTextAlignmentCenter);
  s_layer_weatherBottom.Configure(
      kBottomSection.CropBottom(1).GrowTop(4).Dump("s_layer_weatherBottom"),
      settings_.data().bgTextColor, GColorClear,
      fonts_get_system_font(FONT_KEY_GOTHIC_14), GTextAlignmentCenter);
  text_layer_set_overflow_mode(s_layer_weatherTop, GTextOverflowModeWordWrap);
  text_layer_set_overflow_mode(s_layer_weatherBottom,
                               GTextOverflowModeWordWrap);
  top_weatherbox_.SetUpdateCallback(
      [](BufferedTextLayer *layer, DataSource src) {
        vertical_alignment(layer, src,
                           GRect(SCREENLEFT - 4, SCREENTOP - 29 - 4, 144, 28));
      });
  bottom_weatherbox_.SetUpdateCallback(
      [](BufferedTextLayer *layer, DataSource src) {
        vertical_alignment(
            layer, src, GRect(SCREENLEFT - 4, SCREENTOP - 29 + 139, 144, 28));
      });

  // Marks bg and toggle layer dirty to force a redraw
  layer_mark_dirty(s_layer_background);
  layer_mark_dirty(s_layer_toggle);

  DEBUG_LOG("Adding layers to window - heap used %d", (int)heap_bytes_used());

  Layer *window_layer = window_get_root_layer(window_);

  // Add text layers
  layer_add_child(window_layer, text_layer_get_layer(s_layer_weatherTop));
  layer_add_child(window_layer, text_layer_get_layer(s_layer_weatherBottom));

  DEBUG_LOG("Handlers - heap used %d", (int)heap_bytes_used());

  // TAp handler
  tm_.Subscribe(this);

  DEBUG_LOG("Main Window Loaded - heap used %d", (int)heap_bytes_used());

  if (settings_.data().mainTimeStyle.WantSeconds())
    em_.Subscribe(this, SECOND_UNIT);
  else
    em_.Subscribe(this, MINUTE_UNIT);

  TimeTick(em_.GetTime(), SECOND_UNIT | MINUTE_UNIT);
}

void MainWindow::ConfigureScreenLayer() {
  using namespace screen;
  // Four Char Layer
  if (settings_.data().fourData != RegularDataSource::Disabled ||
      settings_.data().fourDataTap != RegularDataSource::Disabled)
    s_layer_4char.Configure(
        fourCharSlot.NewWithSize({64, 20}).Translate(9, 4).Dump(
            "s_layer_4char"),
        settings_.data().displayTextColor, GColorClear, s_font_4char,
        GTextAlignmentRight);

  // Toggles
  layer_set_frame(
      s_layer_toggle,
      toggles.NewWithSize({51, 22}).Translate(0, 3).Dump("s_layer_toggle"));

  // Top Infobar
  {
    const auto bar = topInfoBar.CropLeft(1).CropRight(1).CropBottom(1);
    auto [left, right] = bar.HSplit<-1, -1>();

    if (settings_.data().infoLeftStyle == InfoSlotConfig::StyleSmaller)
      left = left.CropTop(1);
    if (settings_.data().infoRightStyle == InfoSlotConfig::StyleSmaller)
      right = right.CropTop(1);

    if (settings_.data().infoLeftStyle != InfoSlotConfig::StyleHidden) {
      GFont font =
          (settings_.data().infoLeftStyle == InfoSlotConfig::StyleSmaller)
              ? s_font_infosmall
              : s_font_infobig;

      s_layer_infobar_left.Configure(left.Dump("s_layer_infobar_left"),
                                     settings_.data().displayTextColor,
                                     GColorClear, font, GTextAlignmentCenter);
    }
    if (settings_.data().infoRightStyle != InfoSlotConfig::StyleHidden) {
      GFont font =
          (settings_.data().infoRightStyle == InfoSlotConfig::StyleSmaller)
              ? s_font_infosmall
              : s_font_infobig;

      s_layer_infobar_right.Configure(right.Dump("s_layer_infobar_right"),
                                      settings_.data().displayTextColor,
                                      GColorClear, font, GTextAlignmentCenter);
    }
  }

  Rect time_location = timeArea.CropLeft(4);
  switch (settings_.data().mainTimeStyle) {
    case MainTimeStyle::Smaller:
      // TODO: align with the old version
      time_location = time_location.CropLeft(14).CropRight(18).CropTop(3);
      break;
    case MainTimeStyle::Larger:
      break;
    case MainTimeStyle::SmallerWithSeconds:
      // TODO: align with the old version
      time_location = timeArea.CropRight(32).CropTop(3).Translate(-1, 0);
      break;
  }

  // Configure Main Time Layers
  if (settings_.data().mainTimeStyle == MainTimeStyle::Smaller) {
    s_layer_hour.Configure(time_location.Dump("s_layer_hour"),
                           settings_.data().displayTextColor, GColorClear,
                           s_font_hour, GTextAlignmentRight);
    layer_set_frame(
        bitmap_layer_get_layer(s_layer_pm),
        timeArea.NewWithSize({10, 11}).Translate(25, 10).Dump("s_layer_pm"));
  } else if (settings_.data().mainTimeStyle == MainTimeStyle::Larger) {
    s_layer_hour.Configure(time_location.Dump("s_layer_hour"),
                           settings_.data().displayTextColor, GColorClear,
                           s_font_hour_big, GTextAlignmentRight);
    layer_set_frame(
        bitmap_layer_get_layer(s_layer_pm),
        timeArea.NewWithSize({10, 11}).Translate(12, 7).Dump("s_layer_pm"));
  } else if (settings_.data().mainTimeStyle ==
             MainTimeStyle::SmallerWithSeconds) {
    s_layer_hour.Configure(time_location.Dump("s_layer_hour"),
                           settings_.data().displayTextColor, GColorClear,
                           s_font_hour, GTextAlignmentRight);
    s_layer_second.Configure(
        timeArea.NewWithSize({40, 40}).Translate(96, 13).Dump("s_layer_second"),
        settings_.data().displayTextColor, GColorClear, s_font_second,
        GTextAlignmentRight);
    layer_set_frame(
        bitmap_layer_get_layer(s_layer_pm),
        timeArea.NewWithSize({10, 11}).Translate(10, 10).Dump("s_layer_pm"));
  }

  // Bottom Infobar
  {
    const auto bar =
        bottomInfoBar.CropLeft(6).CropRight(6).GrowTop(2).Translate(
            0, settings_.data().bottomStyle == InfoSlotConfig::StyleSmaller
                   ? 1
                   : 0);
    const auto [left, right] = bar.HSplit<-1, -1>();

    GFont font =
        (settings_.data().bottomStyle == 1) ? s_font_infosmall : s_font_infobig;

    s_layer_bottombar.Configure(bar.Dump("s_layer_bottombar"),
                                settings_.data().displayTextColor, GColorClear,
                                font, GTextAlignmentCenter);
    s_layer_bottombar_left.Configure(left.Dump("s_layer_bottombar_left"),
                                     settings_.data().displayTextColor,
                                     GColorClear, font, GTextAlignmentCenter);
    s_layer_bottombar_right.Configure(right.Dump("s_layer_bottombar_right"),
                                      settings_.data().displayTextColor,
                                      GColorClear, font, GTextAlignmentCenter);
  }

  DEBUG_LOG("Hiding Layers - heap used %d", (int)heap_bytes_used());

  // Sets the layer hidden or visible based on config
  layer_set_hidden(text_layer_get_layer(s_layer_second),
                   !settings_.data().mainTimeStyle.WantSeconds());
  layer_set_hidden(
      text_layer_get_layer(s_layer_4char),
      (settings_.data().fourData == RegularDataSource::Disabled &&
       settings_.data().fourDataTap == RegularDataSource::Disabled));
  layer_set_hidden(
      text_layer_get_layer(s_layer_infobar_left),
      settings_.data().infoLeftStyle == InfoSlotConfig::StyleHidden);
  layer_set_hidden(
      text_layer_get_layer(s_layer_infobar_right),
      settings_.data().infoRightStyle == InfoSlotConfig::StyleHidden);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar), true);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar_left),
                   settings_.data().bottomStyle == InfoSlotConfig::StyleHidden);
  layer_set_hidden(text_layer_get_layer(s_layer_bottombar_right),
                   settings_.data().bottomStyle == InfoSlotConfig::StyleHidden);
  TapStateChanged(false);  // makes either joined or two separate bottom slots
                           // visible, depending on the settings.

  // Add text layers
  layer_add_child(layer_screen_, text_layer_get_layer(s_layer_hour));
  layer_add_child(layer_screen_, text_layer_get_layer(s_layer_second));
  layer_add_child(layer_screen_, bitmap_layer_get_layer(s_layer_pm));
  layer_add_child(layer_screen_, text_layer_get_layer(s_layer_4char));
  layer_add_child(layer_screen_, text_layer_get_layer(s_layer_infobar_left));
  layer_add_child(layer_screen_, text_layer_get_layer(s_layer_infobar_right));
  layer_add_child(layer_screen_, text_layer_get_layer(s_layer_bottombar));
  layer_add_child(layer_screen_, text_layer_get_layer(s_layer_bottombar_left));
  layer_add_child(layer_screen_, text_layer_get_layer(s_layer_bottombar_right));
}

void MainWindow::TapStateChanged(bool state) {
  auto cfg = settings_.SlotConfig(InfoSlot::BottomJoined);
  bool showJoined = false;
  if (cfg.Style != InfoSlotConfig::StyleHidden) {
    if (state && cfg.Tap != DataSource::Disabled) showJoined = true;
    if (!state && cfg.Normal != DataSource::Disabled) showJoined = true;
    layer_set_hidden(text_layer_get_layer(s_layer_bottombar), !showJoined);
    layer_set_hidden(text_layer_get_layer(s_layer_bottombar_left), showJoined);
    layer_set_hidden(text_layer_get_layer(s_layer_bottombar_right), showJoined);
  }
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
}

// Builds the background layer
void MainWindow::DrawBackgroundLayer(Layer *layer, GContext *ctx) {
  DEBUG_LOG("background_update_proc");

  // Draw the BG bitmap
  // graphics_context_set_compositing_mode(ctx, GCompOpAssign);

  // graphics_context_set_fill_color(ctx, settings_.data().bgColor);
  // graphics_fill_rect(ctx, GRect(0, 0, 180, 180), 0, 0);

  // If weather box is empty, draw the branding.
  if (top_weatherbox_.disabled()) {
#if defined(PBL_RECT)
    static const auto top_branding = kTopSection.CropLeft(8).CropRight(8);
    if (settings_.data().brandingTop != TopSlogan::None)
      graphics_draw_bitmap_in_rect(ctx, s_bitmap_brand_top,
                                   Rect(gbitmap_get_bounds(s_bitmap_brand_top))
                                       .Align(top_branding, GAlignRight)
                                       .Translate(0, 1)
                                       .Dump("s_bitmap_brand_top"));
    if (settings_.data().brandingLogo != TopLogo::None)
      graphics_draw_bitmap_in_rect(ctx, s_bitmap_brand_logo,
                                   Rect(gbitmap_get_bounds(s_bitmap_brand_logo))
                                       .Align(top_branding, GAlignLeft)
                                       .Translate(0, 2)
                                       .Dump("s_bitmap_brand_logo"));
#else
    if (settings_.data().brandingLogo != TopLogo::None)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_logo,
          Rect(gbitmap_get_bounds(s_bitmap_brand_logo))
              .Align(Rect(0, 9, PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT),
                     GAlignTop)
              .Dump("s_bitmap_brand_logo"));
    if (settings_.data().brandingTop != TopSlogan::None)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_top,
          Rect(gbitmap_get_bounds(s_bitmap_brand_top))
              .Align(Rect(0, 0, PBL_DISPLAY_WIDTH, 168), GAlignBottom)
              .Dump("s_bitmap_brand_top"));
#endif
  }

// Bottom Branding
#if defined(PBL_RECT)
  if (bottom_weatherbox_.disabled()) {
    if (settings_.data().brandingBottom != BottomSlogan::None)
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_brand_bottom,
          Rect(gbitmap_get_bounds(s_bitmap_brand_bottom))
              .Align(kBottomSection.CropTop(1), GAlignCenter)
              .Dump("s_bitmap_brand_bottom"));
  }
#endif

// NExt/Prev/Light labels
#if defined(PBL_RECT)
  if (settings_.data().brandingLabel) {
    const Rect bounds = layer_get_bounds(layer);
    graphics_draw_bitmap_in_rect(ctx, label_light,
                                 Rect(gbitmap_get_bounds(label_light))
                                     .Align(bounds, GAlignTopLeft)
                                     .Translate(0, 1)
                                     .Dump("label_light"));
    graphics_draw_bitmap_in_rect(ctx, label_prev,
                                 Rect(gbitmap_get_bounds(label_prev))
                                     .Align(bounds, GAlignTopRight)
                                     .Translate(0, 2)
                                     .Dump("label_prev"));
    graphics_draw_bitmap_in_rect(ctx, label_next,
                                 Rect(gbitmap_get_bounds(label_prev))
                                     .Align(bounds, GAlignBottomRight)
                                     .Dump("label_next"));
  }
#endif
}

void MainWindow::DrawScreenLayer(Layer *layer, GContext *ctx) {
  const Rect bounds = layer_get_bounds(layer);
  // Draw the display box
  const Rect box = bounds
#ifdef PBL_ROUND
                       .Inset(GEdgeInsets(0, 18))
#endif
      ;
  graphics_context_set_fill_color(ctx, settings_.data().displayColor);
  graphics_fill_rect(ctx, box.Crop(1), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, settings_.data().displayBorderColor);
  graphics_fill_rect(ctx, box.Crop(2), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, settings_.data().displayColor);
  graphics_fill_rect(ctx, box.Crop(4), 0, GCornerNone);

  // Draw the corners
  graphics_context_set_fill_color(ctx, settings_.data().bgColor);
#if defined(PBL_RECT)
  const Rect tile = Rect(10, 10, 10, 10);
  const Rect texture = Rect(0, 0, 20, 20);

  gbitmap_set_bounds(s_bitmap_background,
                     tile.Align(texture, GAlignBottomRight));
  graphics_draw_bitmap_in_rect(ctx, s_bitmap_background,
                               tile.Align(bounds, GAlignTopLeft));

  gbitmap_set_bounds(s_bitmap_background,
                     tile.Align(texture, GAlignBottomLeft));
  graphics_draw_bitmap_in_rect(ctx, s_bitmap_background,
                               tile.Align(bounds, GAlignTopRight));

  gbitmap_set_bounds(s_bitmap_background, tile.Align(texture, GAlignTopRight));
  graphics_draw_bitmap_in_rect(ctx, s_bitmap_background,
                               tile.Align(bounds, GAlignBottomLeft));

  gbitmap_set_bounds(s_bitmap_background, tile.Align(texture, GAlignTopLeft));
  graphics_draw_bitmap_in_rect(ctx, s_bitmap_background,
                               tile.Align(bounds, GAlignBottomRight));
#else
  graphics_draw_rotated_bitmap(ctx, s_bitmap_background, GPoint(0, 0),
                               DEG_TO_TRIGANGLE(90),
                               GPoint(SCREENLEFT + 154 - kScreenArea.origin.x,
                                      SCREENTOP - 9 - kScreenArea.origin.y));
  graphics_draw_rotated_bitmap(ctx, s_bitmap_background, GPoint(128, 23),
                               DEG_TO_TRIGANGLE(270),
                               GPoint(SCREENLEFT + 4 - kScreenArea.origin.x,
                                      SCREENTOP - 10 - kScreenArea.origin.y));
#endif

  // Show the W800 border...
  if (settings_.data().brandingStyle == DisplayStyle::W800) {
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_brand_bg,
        screen::fourCharSlot
            .NewWithSize(gbitmap_get_bounds(s_bitmap_brand_bg).size)
            .Translate(3, 3)
            .Dump("s_bitmap_brand_bg"));
  } else if (settings_.data().brandingStyle == DisplayStyle::W96H) {
    // ..or draw the UI Lines for W86
    graphics_context_set_fill_color(ctx, settings_.data().displayBorderColor);
    graphics_fill_rect(ctx,
                       Rect(SCREENLEFT, SCREENTOP + 25, 75, 2)
                           .RelativeTo(kScreenArea)
                           .Dump("line1"),
                       0, GCornerNone);
    graphics_fill_rect(ctx,
                       Rect(SCREENLEFT + 75, SCREENTOP + 25, 1, 1)
                           .RelativeTo(kScreenArea)
                           .Dump("line2"),
                       0, GCornerNone);
    graphics_fill_rect(ctx,
                       Rect(SCREENLEFT + 76, SCREENTOP, 1, 25)
                           .RelativeTo(kScreenArea)
                           .Dump("line3"),
                       0, GCornerNone);
  }

  if (settings_.data().brandingStyle.WantToggleDivider()) {
    // Draw Toggle line
    graphics_context_set_fill_color(ctx, settings_.data().displayBorderColor);
    graphics_context_set_stroke_color(ctx, settings_.data().displayBorderColor);
    static const auto line =
        screen::toggles.NewWithSize({PBL_IF_RECT_ELSE(56, 68), 2})
            .Translate(-5, screen::toggles.size.h);
    graphics_fill_rect(ctx, line.Dump("toggle_line2"), 0, GCornerNone);
    graphics_draw_pixel(ctx, {line.origin.x - 1, line.origin.y + 1});
  }

  if (settings_.data().brandingStyle.WantBottomDivider()) {
    // Draw Bottom Line
    graphics_context_set_fill_color(ctx, settings_.data().displayBorderColor);
    graphics_fill_rect(ctx,
                       screen::bottomLine
#ifdef PBL_ROUND
                           .GrowLeft(8)
                           .GrowRight(8)
#endif
                           .Dump("bottom_line"),
                       0, GCornerNone);
  }
}

// Builds the toggle layer
void MainWindow::DrawTogglesLayer(Layer *layer, GContext *ctx) {
  DEBUG_LOG("toggle_update_proc");

  // Draw the labels
  graphics_draw_bitmap_in_rect(
      ctx, s_bitmap_toggle_label,
      Rect(0, 0, gbitmap_get_bounds(s_bitmap_toggle_label).size.w,
           gbitmap_get_bounds(s_bitmap_toggle_label).size.h)
          .Dump("s_bitmap_toggle_label"));

  // Battery
  auto battery = em_.GetBatteryState();
  if (settings_.data().batteryStyle == BatteryStyle::FullHeightBar) {
    // Full bar
    if (battery.level >= 1 || battery.status == BatteryState::Charging) {
      graphics_context_set_fill_color(ctx, settings_.data().displayTextColor);
      graphics_context_set_stroke_color(ctx, settings_.data().displayTextColor);
      graphics_draw_bitmap_in_rect(
          ctx, s_bitmap_toggle_charge,
          Rect(28, 0, gbitmap_get_bounds(s_bitmap_toggle_charge).size.w,
               gbitmap_get_bounds(s_bitmap_toggle_charge).size.h)
              .Dump("s_bitmap_toggle_charge"));
      graphics_fill_rect(
          ctx,
          Rect(30, 1, (battery.level == 10 ? 13 : battery.level + 2), 2)
              .Dump("battery level"),
          0, GCornerNone);
      if (battery.status != BatteryState::Charging) {
        graphics_fill_rect(
            ctx,
            Rect(31, 0, (battery.level == 10 ? 13 : battery.level + 2), 1)
                .Dump("battery1"),
            0, GCornerNone);
        graphics_fill_rect(
            ctx,
            Rect(29, 3, (battery.level == 10 ? 13 : battery.level + 2), 1)
                .Dump("battery2"),
            0, GCornerNone);
      }
    }
  } else if (settings_.data().batteryStyle == BatteryStyle::Numbers) {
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
    graphics_draw_text(ctx, batBuf, s_font_bat,
                       Rect(26, -11, 16, 16).Dump("battery_text"),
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
          Rect(28, 0, gbitmap_get_bounds(s_bitmap_toggle_charge).size.w,
               gbitmap_get_bounds(s_bitmap_toggle_charge).size.h)
              .Dump("s_bitmap_toggle_charge"));
      graphics_fill_rect(
          ctx,
          Rect(30, 1, (battery.level == 10 ? 13 : battery.level + 2), 1)
              .Dump("battery1"),
          0, GCornerNone);
      graphics_fill_rect(
          ctx,
          Rect(29, 2, (battery.level == 10 ? 13 : battery.level + 2), 1)
              .Dump("battery2"),
          0, GCornerNone);
    }
  }

  // BT
  if (bt_connected_)
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_toggle_enabled,
        Rect(28, 7, gbitmap_get_bounds(s_bitmap_toggle_enabled).size.w,
             gbitmap_get_bounds(s_bitmap_toggle_enabled).size.h)
            .Dump("bluetooth"));

  // QT
  if (quiet_time_is_active())
    graphics_draw_bitmap_in_rect(
        ctx, s_bitmap_toggle_enabled,
        Rect(28, 14, gbitmap_get_bounds(s_bitmap_toggle_enabled).size.w,
             gbitmap_get_bounds(s_bitmap_toggle_enabled).size.h)
            .Dump("quiet time"));
}

static inline const char *TimeFormat(bool is_24h, bool show_zero) {
  if (is_24h) {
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
  if (settings_.data().mainTimeStyle.WantSeconds() &&
      (units_changed & SECOND_UNIT)) {
    buf.strftime("%S", tick_time);
    s_layer_second.UpdateText(buf);
  }

  // Time, Minutes/Hours
  if (units_changed & MINUTE_UNIT) {
    buf.strftime(TimeFormat(settings_.Is24hFormat(), settings_.data().showZero),
                 tick_time);
    s_layer_hour.UpdateText(buf);

    bool pm_hidden = true;
    if (!settings_.Is24hFormat() && tick_time->tm_hour >= 12) {
      pm_hidden = false;
    }
    layer_set_hidden(bitmap_layer_get_layer(s_layer_pm), pm_hidden);
  }
}
