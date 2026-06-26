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
inline constexpr auto kSplit1 = kWorkArea.VSplit<34, AllRemaining(), 34>();
#else
inline constexpr auto kSplit1 = kWorkArea.VSplit<25, AllRemaining(), 25>();
#endif
inline constexpr auto &kTopSection = kSplit1[0], &kScreenArea = kSplit1[1],
                      &kBottomSection = kSplit1[2];

namespace screen {

inline constexpr auto kBounds = ::kScreenArea.MoveTo({0, 0});
inline constexpr auto kLcdArea = kBounds
#ifdef PBL_ROUND
                                     .Inset(GEdgeInsets(0, 18))
#endif
                                     .Crop(4);

inline constexpr auto kSplit2 =
    kLcdArea.VSplit<Parts(27), Fixed(2), Parts(16), Parts(45), Fixed(6),
                    Parts(14)>();
inline constexpr auto &kTopArea = kSplit2[0], &kTopInfoBar = kSplit2[2],
                      &kTimeArea = kSplit2[3], &kBottomInfoBar = kSplit2[5];
inline constexpr auto kBottomLine = kSplit2[4].TakeTop(2);

inline constexpr auto kSplit3 = kTopArea.HSplit<Parts(85), Parts(51)>();
inline constexpr auto &kFourCharSlot = kSplit3[0];
inline constexpr auto kFourCharSlotBG =
    kSplit3[0].CropLeft(3).CropRight(8).CropTop(3);
inline constexpr auto kFourCharSlotText =
    kFourCharSlotBG.TakeVMiddle<platform::font::four_char_slot_size>()
        .CropLeft(6)
        .CropRight(4)
        .GrowTop(platform::font::four_char_slot_v_offset);

inline constexpr auto kSplit4 =
    kSplit3[1].VSplit<Parts(3), Parts(20), Parts(2), Fixed(2)>();
inline constexpr auto kToggles = kSplit4[1];
inline constexpr auto kTogglesLine =
    kSplit3[1].TakeBottom(2).GrowRight(PBL_IF_RECT_ELSE(0, 12)).GrowLeft(5);

namespace time {
namespace smaller {
inline constexpr auto kHourMinute =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::regular_size>()
        .CropLeft(18)
        .CropRight(18);
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<Parts(7), Parts(10), Parts(83)>()[1]
        .VSplit<Parts(7), Parts(11), Parts(17)>()[1];
}  // namespace smaller
namespace larger {
inline constexpr auto kHourMinute =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::large_size>()
        .CropLeft(4);
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<Parts(8), Parts(10), Parts(114)>()[1]
        .VSplit<Parts(7), Parts(11), Parts(24)>()[1];
}  // namespace larger
namespace smaller_with_seconds {
inline constexpr auto kSplit =
    kTimeArea.CropBottom(3)
        .TakeVMiddle<platform::font::time::regular_size>()
        .HSplit<Parts(103), Parts(33)>();
inline constexpr auto kHourMinute = kSplit[0];
inline constexpr auto kSeconds =
    kSplit[1].TakeBottom(platform::font::time::small_size);
inline constexpr auto kPMIndicator =
    kHourMinute.HSplit<Parts(10), Parts(10), Parts(83)>()[1]
        .VSplit<Parts(7), Parts(11), Parts(17)>()[1];
}  // namespace smaller_with_seconds
}  // namespace time

namespace info {
namespace top {
inline constexpr auto kSplit = kTopInfoBar.Crop(1).HSplit<Parts(1), Parts(1)>();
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
namespace smaller {
inline constexpr auto kJoined =
    kBottomInfoBar.CropLeft(6).CropRight(6).GrowTop(2).Translate(0, 1).GrowTop(
        platform::font::info::small_v_offset);
inline constexpr auto kSplit = kJoined.HSplit<Parts(1), Parts(1)>();
inline constexpr auto &kLeft = kSplit[0], &kRight = kSplit[1];
}  // namespace smaller
namespace larger {
inline constexpr auto kJoined =
    kBottomInfoBar.CropLeft(6).CropRight(6).GrowTop(2).GrowTop(
        platform::font::info::large_v_offset);
inline constexpr auto kSplit = kJoined.HSplit<Parts(1), Parts(1)>();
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

inline constexpr auto kSplit = kBounds.VSplit<Parts(1), Parts(1)>();

inline constexpr std::initializer_list<std::pair<ID, Rect>> kSpec = {
    {Next, kSplit[0].HSplit<Parts(1), Parts(1)>()[0]},
    {Prev, kSplit[1].HSplit<Parts(1), Parts(1)>()[0]},
    {Light, kSplit[1].HSplit<Parts(1), Parts(1)>()[1]},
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
  RoundSide,
#endif
};

inline constexpr auto kResourceID = RESOURCE_ID_IMAGE_BG_TINY;

#if PBL_RECT && PBL_DISPLAY_HEIGHT > 200  // Pebble Time 2
inline constexpr auto kBounds = Rect(0, 0, 129, 39);
#elif PBL_ROUND && PBL_DISPLAY_HEIGHT <= 200  // Pebble Time Round
inline constexpr auto kBounds = Rect(0, 0, 128, 47);
#else
inline constexpr auto kBounds = Rect(0, 0, 94, 24);
#endif

#if PBL_RECT
inline constexpr auto kSplit =
    kBounds.NewWithSize({20, 20}).VSplit<Parts(1), Parts(1)>();
#endif

inline constexpr std::initializer_list<std::pair<ID, Rect>> kSpec = {
#if PBL_RECT
    {BottomRight, kSplit[0].HSplit<Parts(1), Parts(1)>()[0]},
    {BottomLeft, kSplit[0].HSplit<Parts(1), Parts(1)>()[1]},
    {TopRight, kSplit[1].HSplit<Parts(1), Parts(1)>()[0]},
    {TopLeft, kSplit[1].HSplit<Parts(1), Parts(1)>()[1]},

    {InfoSlot, kBounds.CropLeft(20)},
#endif

#if PBL_ROUND
    {RoundSide, kBounds.TakeTop(23)},
    {InfoSlot, kBounds.CropTop(23).TakeLeft(74)},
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
    {Pebble, kTopLeft.VSplit<Parts(1), Parts(1), Parts(1)>()[0]},
    {PebbleBold, kTopLeft.VSplit<Parts(1), Parts(1), Parts(1)>()[1]},
    {Casio, kTopLeft.VSplit<Parts(1), Parts(1), Parts(1)>()[2]},

    {SevenDayBattery, kTopRight.SetHeight(9).Translate(0, 9 * 0).TakeRight(56)},
    {Smartwatch, kTopRight.SetHeight(9).Translate(0, 9 * 1).TakeRight(66)},
    {AlarmChrono, kTopRight.SetHeight(9).Translate(0, 9 * 2).TakeRight(72)},
    {NotAniWatch, kTopRight.SetHeight(9).Translate(0, 9 * 3).TakeRight(63)},
    {WaterResist, kTopRight.SetHeight(9).Translate(0, 9 * 4).TakeRight(75)},

    {BottomWaterResistBold, kBottom.VSplit<Parts(1), Parts(1), Parts(1)>()[0]},
    {BottomWaterResist, kBottom.VSplit<Parts(1), Parts(1), Parts(1)>()[1]},
    {BottomSevenDayBattery, kBottom.VSplit<Parts(1), Parts(1), Parts(1)>()[2]},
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
