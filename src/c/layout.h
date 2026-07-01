#pragma once

#include "bitmaps.h"
#include "debug.h"
#include "platform.h"
#include "rect.h"

inline constexpr GSize kDisplay = {PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT};

inline constexpr Rect kWorkArea = Rect(0, 0, kDisplay)
#ifdef PBL_ROUND
                                      .Inset(GEdgeInsets(6, 0))
#endif
    ;

#if PBL_DISPLAY_HEIGHT > 200
inline constexpr auto kSplit1 =
    kWorkArea.VSplit<Fixed(34), AllRemaining(), Fixed(34)>();
#else
inline constexpr auto kSplit1 =
    kWorkArea.VSplit<Fixed(25), AllRemaining(), Fixed(25)>();
#endif
inline constexpr auto &kTopSection = kSplit1[0], &kScreenArea = kSplit1[1],
                      &kBottomSection = kSplit1[2];

namespace screen {

#if PBL_DISPLAY_HEIGHT > 200
inline constexpr auto kLineWidth = 3;
#else
inline constexpr auto kLineWidth = 2;
#endif

inline constexpr auto kBounds = ::kScreenArea.MoveTo({0, 0});
inline constexpr auto kRect1 = kBounds
#ifdef PBL_ROUND
                                   .Inset(GEdgeInsets(0, 18))
#endif
                                   .Crop(1);
inline constexpr auto kRect2 = kRect1.Crop(1);

#ifdef PBL_ROUND
inline constexpr auto kLeftSide =
    kBounds.CropLeft(3).TakeLeft(bitmap::background::kSideWidth);
inline constexpr auto kRightSide =
    kBounds.CropRight(3).TakeRight(bitmap::background::kSideWidth);
#endif

inline constexpr auto kLcdArea = kRect2.Crop(kLineWidth);

inline constexpr auto kSplit2 =
    kLcdArea.VSplit<3, 24, 2, 16, 45, Fixed(kLineWidth), 18>();
inline constexpr auto &kTopArea = kSplit2[1], &kTopInfoBar = kSplit2[3],
                      &kTimeArea = kSplit2[4], &kBottomLine = kSplit2[5],
                      &kBottomInfoBar = kSplit2[6];

inline constexpr auto kSplit3 =
    kTopArea.HSplit<Fixed(kSplit2[0].size.h), 74, 8, 51>();
inline constexpr auto kFourCharSlot = kSplit3[1];
inline constexpr auto kFourCharSlotBG = kFourCharSlot;
inline constexpr auto kFourCharSlotText =
    kFourCharSlotBG.TakeVMiddle<platform::font::four_char_slot_size>()
        .CropLeft(4)
        .CropRight(4)
        .GrowTop(platform::font::four_char_slot_v_offset);

inline constexpr auto kTopAreaGap = kSplit3[2];

inline constexpr auto kSplit4 =
    kTopArea.TakeRight(kSplit3[3].size.w).VSplit<20, 2, Fixed(kLineWidth)>();
inline constexpr auto kToggles = kSplit4[0];
inline constexpr auto kTogglesLine = kTopArea.TakeRight(kSplit3[3].size.w)
                                         .TakeBottom(kLineWidth)
                                         .GrowRight(PBL_IF_RECT_ELSE(0, 12))
                                         .GrowLeft(kTopAreaGap.size.w - 3);

namespace W96H {
inline constexpr auto kVerticalLine =
    kTopArea.GrowTop(kTopArea.top() - kLcdArea.top())
        .HSplit<76, Fixed(kLineWidth - 1), 59>()[1]
        .CropBottom(kLineWidth);

inline constexpr auto kHorizontalLine =
    kFourCharSlot.TakeBottom(kLineWidth)
        .GrowLeft(kFourCharSlot.left() - kLcdArea.left())
        .SetWidth(kVerticalLine.right() - kLcdArea.left());
}  // namespace W96H

namespace time::smaller {
inline constexpr auto kHourMinute =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::regular_size>()
        .HSplit<18, 100, 18>()[1];
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<7, 10, 83>()[1].VSplit<7, 11, 17>()[1];
}  // namespace time::smaller

namespace time::larger {
inline constexpr auto kHourMinute =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::large_size>()
        .HSplit<4, 128, 4>()[1]
        // Account for empty space to the right of the glyph.
        .GrowRight(4);
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<8, 10, 114>()[1].VSplit<7, 11, 24>()[1];
}  // namespace time::larger

namespace time::smaller_with_seconds {
inline constexpr auto kSplit =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::regular_size>()
        .HSplit<103, 33>();
inline constexpr auto kHourMinute = kSplit[0];
inline constexpr auto kSeconds =
    kSplit[1].TakeBottom(platform::font::time::small_size);
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<10, 10, 83>()[1].VSplit<7, 11, 17>()[1];
}  // namespace time::smaller_with_seconds

namespace info::top {
inline constexpr auto kSplit = kTopInfoBar.Crop(1).HSplit<1, 1>();

namespace smaller {
inline constexpr auto kLeft =
    kSplit[0].GrowTop(platform::font::info::small_v_offset);
inline constexpr auto kRight =
    kSplit[1].GrowTop(platform::font::info::small_v_offset);
}  // namespace smaller

namespace larger {
inline constexpr auto kLeft =
    kSplit[0].GrowTop(1).GrowTop(platform::font::info::large_v_offset);
inline constexpr auto kRight =
    kSplit[1].GrowTop(1).GrowTop(platform::font::info::large_v_offset);
}  // namespace larger
}  // namespace info::top

namespace info::bottom {
inline constexpr auto crop = 2;

namespace smaller {
inline constexpr auto kJoined =
    kBottomInfoBar.TakeVMiddle<platform::font::info::small_size>()
        .CropLeft(crop)
        .CropRight(crop)
        .GrowTop(platform::font::info::small_v_offset);
inline constexpr auto kSplit = kJoined.HSplit<1, 1>();
inline constexpr auto &kLeft = kSplit[0], &kRight = kSplit[1];
}  // namespace smaller

namespace larger {
inline constexpr auto kJoined =
    kBottomInfoBar.TakeVMiddle<platform::font::info::large_size>()
        .CropLeft(crop)
        .CropRight(crop)
        .GrowTop(platform::font::info::large_v_offset);
inline constexpr auto kSplit = kJoined.HSplit<1, 1>();
inline constexpr auto &kLeft = kSplit[0], &kRight = kSplit[1];
}  // namespace larger
}  // namespace info::bottom

namespace toggles {
inline constexpr auto kBounds = kToggles.MoveTo({0, 0});
inline constexpr auto kSplit = kBounds.HSplit<23, 5, 17, 6>();
inline constexpr auto &kLabels = kSplit[0], &kToggles = kSplit[2];

inline constexpr auto kBattery = kToggles.GrowBottom(1).VSplit<1, 1, 1>()[0];
inline constexpr auto kBluetooth = kToggles.GrowBottom(1).VSplit<1, 1, 1>()[1];
inline constexpr auto kQuietTime = kToggles.GrowBottom(1).VSplit<1, 1, 1>()[2];

namespace battery {
inline constexpr auto kMaxStairsteppingOffset = 2;
inline constexpr auto kGauge =
    kBattery.NewWithSize(bitmap::toggles::kToggleSize)
        .CropLeft(kMaxStairsteppingOffset)
        .CropRight(kMaxStairsteppingOffset + 1);
inline constexpr auto kPixelsPerChargeLevel = kGauge.size.w / 10;
inline constexpr auto kMinPixels = kGauge.size.w - kPixelsPerChargeLevel * 10;
}  // namespace battery

namespace battery::toggle_bar {
inline Rect Gauge(uint8_t level) {
  return Rect(0, 0, bitmap::toggles::kToggleSize)
      .CropTop(2)
      .CropBottom(0)
      .CropRight(1)
      .TakeRight(0)
      .GrowLeft(kMinPixels + kPixelsPerChargeLevel * level)
      .GrowLeft(level == 10 ? 1 : 0);
}
}  // namespace battery::toggle_bar

namespace battery::full_height_bar {
inline Rect Gauge(uint8_t level, bool charging) {
  return Rect(0, 0, bitmap::toggles::kToggleSize)
      .CropTop(charging ? 1 : 0)
      .CropBottom(charging ? 1 : 0)
      .CropRight(0)
      .TakeRight(0)
      .GrowLeft(1 + kMinPixels + kPixelsPerChargeLevel * level)
      .GrowLeft(level == 10 ? 1 : 0);
}
}  // namespace battery::full_height_bar

namespace battery::numbers {
inline constexpr auto kText = kBattery.TakeTop(platform::font::battery_size)
                                  .CropRight(3)
                                  .GrowTop(platform::font::battery_v_offset);
}  // namespace battery::numbers
}  // namespace toggles

}  // namespace screen

inline void DumpLayout() {
#if DEBUG
#define DUMP(rect) rect.Dump(#rect)
  DUMP(kWorkArea);
  DUMP(kTopSection);
  DUMP(kBottomSection);
  DUMP(kScreenArea);

  {
    using namespace screen;
    DUMP(kLcdArea);
    DUMP(kTopArea);
    DUMP(kFourCharSlot);
    DUMP(kFourCharSlotBG);
    DUMP(kFourCharSlotText);
    DUMP(kToggles);
    DUMP(kTogglesLine);
    DUMP(kTopInfoBar);
    DUMP(kTimeArea);
    DUMP(kBottomLine);
    DUMP(kBottomInfoBar);
  }

  {
    using namespace screen::time;
    DUMP(smaller::kHourMinute);
    DUMP(smaller::kPMIndicator);
    DUMP(larger::kHourMinute);
    DUMP(larger::kPMIndicator);
    DUMP(smaller_with_seconds::kHourMinute);
    DUMP(smaller_with_seconds::kSeconds);
    DUMP(smaller_with_seconds::kPMIndicator);
  }

  {
    using namespace screen::info;
    DUMP(top::smaller::kLeft);
    DUMP(top::smaller::kRight);
    DUMP(top::larger::kLeft);
    DUMP(top::larger::kRight);
    DUMP(bottom::smaller::kJoined);
    DUMP(bottom::smaller::kLeft);
    DUMP(bottom::smaller::kRight);
    DUMP(bottom::larger::kJoined);
    DUMP(bottom::larger::kLeft);
    DUMP(bottom::larger::kRight);
  }

  {
    using namespace screen::toggles;
    DUMP(kLabels);
    DUMP(kToggles);
    DUMP(kBattery);
    DUMP(kBluetooth);
    DUMP(kQuietTime);
    DUMP(battery::kGauge);
    DEBUG_LOG("battery::kPixelsPerChargeLevel: %d",
              battery::kPixelsPerChargeLevel);
    DEBUG_LOG("battery::kMinPixels: %d", battery::kMinPixels);
  }

#undef DUMP
#endif
}
