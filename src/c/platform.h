#pragma once

#include "pebble.h"

namespace platform {
namespace font {

namespace time {
#if PBL_DISPLAY_HEIGHT > 200
static const auto large = RESOURCE_ID_FONT_HOUR_BIG_64;
static const auto regular = RESOURCE_ID_FONT_HOUR_50;
static const auto small = RESOURCE_ID_FONT_SECOND_32;
#else
static const auto large = RESOURCE_ID_FONT_HOUR_BIG_42;
static const auto regular = RESOURCE_ID_FONT_HOUR_35;
static const auto small = RESOURCE_ID_FONT_SECOND_25;
#endif
}  // namespace time

namespace info {
#if PBL_DISPLAY_HEIGHT > 200
static const auto large = RESOURCE_ID_FONT_INFO_BIG_16;
static const auto small = RESOURCE_ID_FONT_INFO_SMALL_16;
#else
static const auto large = RESOURCE_ID_FONT_INFO_BIG_16;
static const auto small = RESOURCE_ID_FONT_INFO_SMALL_16;
#endif
}  // namespace info

#if PBL_DISPLAY_HEIGHT > 200
static const auto battery = RESOURCE_ID_FONT_BAT_16;
static const auto four_char_slot = RESOURCE_ID_FONT_FOURCHAR_16;
#else
static const auto battery = RESOURCE_ID_FONT_BAT_16;
static const auto four_char_slot = RESOURCE_ID_FONT_FOURCHAR_16;
#endif

}  // namespace font
}  // namespace platform
