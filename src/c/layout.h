#pragma once

#include "rect.h"

inline constexpr GSize kDisplay = {PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT};

inline constexpr Rect kWorkArea = Rect(0, 0, kDisplay)
#ifdef PBL_ROUND
                                      .Inset(GEdgeInsets(6, 0))
#endif
    ;

inline constexpr auto kSplit1 = kWorkArea.VSplit<25, AllRemaining(), 25>();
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
    kLcdArea.VSplit<Parts(25), Parts(20), Parts(45), Fixed(2), Parts(18)>();
inline constexpr auto &kTopArea = kSplit2[0], &kTopInfoBar = kSplit2[1],
                      &kTimeArea = kSplit2[2], &kBottomLine = kSplit2[3],
                      &kBottomInfoBar = kSplit2[4];

inline constexpr auto kSplit3 = kTopArea.HSplit<Parts(85), Parts(51)>();
inline constexpr auto &kFourCharSlot = kSplit3[0];
inline constexpr auto kFourCharSlotBG =
    kSplit3[0].CropLeft(3).CropRight(8).CropTop(3).GrowBottom(2);
inline constexpr auto kFourCharSlotText =
    kFourCharSlotBG.CropLeft(6).CropRight(4).CropTop(1).CropBottom(3);
inline constexpr auto kToggles = kSplit3[1].CropTop(3);

}  // namespace screen
