#pragma once

#include <initializer_list>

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
inline constexpr auto kLeftSide = kBounds.CropLeft(3).TakeLeft(23);
inline constexpr auto kRightSide = kBounds.CropRight(3).TakeRight(23);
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

inline constexpr auto kSplit4 =
    kTopArea.TakeRight(kSplit3[3].size.w).VSplit<20, 2, Fixed(kLineWidth)>();
inline constexpr auto kToggles = kSplit4[0];
inline constexpr auto kTogglesLine = kTopArea.TakeRight(kSplit3[3].size.w)
                                         .TakeBottom(kLineWidth)
                                         .GrowRight(PBL_IF_RECT_ELSE(0, 12))
                                         .GrowLeft(5);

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

namespace time {
namespace smaller {
inline constexpr auto kHourMinute =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::regular_size>()
        .CropLeft(18)
        .CropRight(18);
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<7, 10, 83>()[1].VSplit<7, 11, 17>()[1];
}  // namespace smaller
namespace larger {
inline constexpr auto kHourMinute =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::large_size>()
        .CropLeft(4);
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<8, 10, 114>()[1].VSplit<7, 11, 24>()[1];
}  // namespace larger
namespace smaller_with_seconds {
inline constexpr auto kSplit =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::regular_size>()
        .HSplit<103, 33>();
inline constexpr auto kHourMinute = kSplit[0];
inline constexpr auto kSeconds =
    kSplit[1].TakeBottom(platform::font::time::small_size);
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<10, 10, 83>()[1].VSplit<7, 11, 17>()[1];
}  // namespace smaller_with_seconds
}  // namespace time

namespace info {
namespace top {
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
}  // namespace top

namespace bottom {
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
}  // namespace bottom
}  // namespace info

}  // namespace screen

namespace bitmap {

namespace labels {
enum ID {
  Next,
  Prev,
  Light,
};

inline constexpr auto kResourceID = RESOURCE_ID_IMAGE_BUTTON_LABELS;
inline constexpr auto kBounds = Rect(0, 0, 10, 44);

inline constexpr auto kSplit = kBounds.VSplit<1, 1>();

inline constexpr std::initializer_list<std::pair<ID, Rect>> kSpec = {
    {Next, kSplit[0].HSplit<1, 1>()[0]},
    {Prev, kSplit[1].HSplit<1, 1>()[0]},
    {Light, kSplit[1].HSplit<1, 1>()[1]},
};
}  // namespace labels

namespace background {
enum ID {
#if PBL_RECT
  BottomRight,
  BottomLeft,
  TopRight,
  TopLeft,
#endif

  InfoSlot,

#if PBL_ROUND
  RoundSideLeft,
  RoundSideRight,
#endif
};

inline constexpr auto kResourceID = RESOURCE_ID_IMAGE_BG_TINY;

#if PBL_RECT && PBL_DISPLAY_HEIGHT > 200  // Pebble Time 2
inline constexpr auto kBounds = Rect(0, 0, 123, 33);
#elif PBL_ROUND && PBL_DISPLAY_HEIGHT <= 200  // Pebble Time Round
inline constexpr auto kBounds = Rect(0, 0, 74, 140);
inline constexpr auto kSideHeight = kBounds.size.h - 24;
#else
inline constexpr auto kBounds = Rect(0, 0, 94, 24);
#endif

#if PBL_RECT
inline constexpr auto kSplit = kBounds.NewWithSize({20, 20}).VSplit<1, 1>();
#endif

inline constexpr std::initializer_list<std::pair<ID, Rect>> kSpec = {
#if PBL_RECT
    {BottomRight, kSplit[0].HSplit<1, 1>()[0]},
    {BottomLeft, kSplit[0].HSplit<1, 1>()[1]},
    {TopRight, kSplit[1].HSplit<1, 1>()[0]},
    {TopLeft, kSplit[1].HSplit<1, 1>()[1]},

    {InfoSlot, kBounds.CropLeft(20)},
#endif

#if PBL_ROUND
    {InfoSlot, kBounds.TakeTop(24)},
    {RoundSideLeft, kBounds.CropTop(24).TakeLeft(46).HSplit<1, 1>()[0]},
    {RoundSideRight, kBounds.CropTop(24).TakeLeft(46).HSplit<1, 1>()[1]},
#endif
};

}  // namespace background

namespace branding {

enum ID {
  Pebble = 1,
  PebbleBold,
  Casio,

  SevenDayBattery,
  Smartwatch,
  AlarmChrono,
  NotAniWatch,
  WaterResist,

  BottomWaterResistBold,
  BottomWaterResist,
  BottomSevenDayBattery,
};

inline constexpr auto kResourceID = RESOURCE_ID_IMAGE_SHEET_BRANDING;
inline constexpr auto kBounds = Rect(0, 0, 128, 84);

inline constexpr auto kTopLeft = kBounds.TakeTop(16 * 3).TakeLeft(52);
inline constexpr auto kTopRight = kBounds.TakeTop(9 * 5).CropLeft(52);
inline constexpr auto kBottom = kBounds.CropTop(48);

inline constexpr std::initializer_list<std::pair<ID, Rect>> kSpec = {
    {Pebble, kTopLeft.VSplit<1, 1, 1>()[0]},
    {PebbleBold, kTopLeft.VSplit<1, 1, 1>()[1]},
    {Casio, kTopLeft.VSplit<1, 1, 1>()[2]},

    {SevenDayBattery, kTopRight.SetHeight(9).Translate(0, 9 * 0).TakeRight(56)},
    {Smartwatch, kTopRight.SetHeight(9).Translate(0, 9 * 1).TakeRight(66)},
    {AlarmChrono, kTopRight.SetHeight(9).Translate(0, 9 * 2).TakeRight(72)},
    {NotAniWatch, kTopRight.SetHeight(9).Translate(0, 9 * 3).TakeRight(63)},
    {WaterResist, kTopRight.SetHeight(9).Translate(0, 9 * 4).TakeRight(75)},

    {BottomWaterResistBold, kBottom.VSplit<1, 1, 1>()[0]},
    {BottomWaterResist, kBottom.VSplit<1, 1, 1>()[1]},
    {BottomSevenDayBattery, kBottom.VSplit<1, 1, 1>()[2]},
};

}  // namespace branding

namespace toggles {
enum ID {
  Labels,
  LabelsBold,
  Enabled,
  Battery,
  Charge,
  PMIndicator,
};

inline constexpr auto kResourceID = RESOURCE_ID_IMAGE_SHEET_TOGGLES;
inline constexpr auto kBounds = Rect(0, 0, 64, 20);

inline constexpr auto kSplit =
    kBounds.HSplit<Fixed(23), Fixed(23), Fixed(17)>();
inline constexpr auto kSplit2 =
    kSplit[2].VSplit<Fixed(4), Fixed(4), Fixed(4), Fixed(7)>();

inline constexpr std::initializer_list<std::pair<ID, Rect>> kSpec = {
    {Labels, kSplit[0]},   {LabelsBold, kSplit[1]},
    {Enabled, kSplit2[0]}, {Battery, kSplit2[1]},
    {Charge, kSplit2[2]},  {PMIndicator, kSplit2[3].TakeLeft(6)},
};

}  // namespace toggles
}  // namespace bitmap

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

#undef DUMP
#endif
}
