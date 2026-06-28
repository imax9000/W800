#pragma once

#include <initializer_list>

#include "rect.h"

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
inline constexpr auto kSideWidth = 23;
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
    {RoundSideLeft,
     kBounds.CropTop(24).TakeLeft(kSideWidth * 2).HSplit<1, 1>()[0]},
    {RoundSideRight,
     kBounds.CropTop(24).TakeLeft(kSideWidth * 2).HSplit<1, 1>()[1]},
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
#if PBL_DISPLAY_HEIGHT > 200
inline constexpr auto kBounds = Rect(0, 0, 90, 27);

inline constexpr GSize kLabelsSize = {32, kBounds.size.h};
inline constexpr GSize kToggleSize = {26, 6};
inline constexpr GSize kPMIndicatorSize = {8, 9};
#else
inline constexpr auto kBounds = Rect(0, 0, 64, 20);

inline constexpr GSize kLabelsSize = {23, kBounds.size.h};
inline constexpr GSize kToggleSize = {17, 4};
inline constexpr GSize kPMIndicatorSize = {6, 7};
#endif

inline constexpr auto kSplit =
    kBounds.HSplit<Fixed(kLabelsSize.w), Fixed(kLabelsSize.w),
                   Fixed(kToggleSize.w)>();
inline constexpr auto kSplit2 =
    kSplit[2]
        .VSplit<Fixed(kToggleSize.h), Fixed(kToggleSize.h),
                Fixed(kToggleSize.h), Fixed(kPMIndicatorSize.h)>();

inline constexpr std::initializer_list<std::pair<ID, Rect>> kSpec = {
    {Labels, kSplit[0]},
    {LabelsBold, kSplit[1]},
    {Enabled, kSplit2[0]},
    {Battery, kSplit2[1]},
    {Charge, kSplit2[2]},
    {PMIndicator, kSplit2[3].TakeLeft(kPMIndicatorSize.w)},
};

}  // namespace toggles
}  // namespace bitmap
