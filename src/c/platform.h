#pragma once

#include "pebble.h"

namespace platform {
namespace font {

namespace time {
#if PBL_DISPLAY_HEIGHT > 200
static const auto large = RESOURCE_ID_FONT_HOUR_BIG_58;
static const auto regular = RESOURCE_ID_FONT_HOUR_50;
static const auto small = RESOURCE_ID_FONT_SECOND_32;
inline constexpr auto large_size = 58;
inline constexpr auto regular_size = 50;
inline constexpr auto small_size = 32;
#else
static const auto large = RESOURCE_ID_FONT_HOUR_BIG_42;
static const auto regular = RESOURCE_ID_FONT_HOUR_35;
static const auto small = RESOURCE_ID_FONT_SECOND_25;
inline constexpr auto large_size = 42;
inline constexpr auto regular_size = 35;
inline constexpr auto small_size = 25;
#endif
}  // namespace time

namespace info {
#if PBL_DISPLAY_HEIGHT > 200
static const auto large = RESOURCE_ID_FONT_INFO_BIG_18;
static const auto small = RESOURCE_ID_FONT_INFO_SMALL_16;
inline constexpr auto large_size = 18;
inline constexpr auto small_size = 16;
inline constexpr auto large_v_offset = 0;
inline constexpr auto small_v_offset = 0;
#else
static const auto large = RESOURCE_ID_FONT_INFO_BIG_14;
static const auto small = RESOURCE_ID_FONT_INFO_SMALL_12;
inline constexpr auto large_size = 14;
inline constexpr auto small_size = 12;
inline constexpr auto large_v_offset = 0;
inline constexpr auto small_v_offset = 0;
#endif
}  // namespace info

#if PBL_DISPLAY_HEIGHT > 200
static const auto weather = RESOURCE_ID_FONT_WEATHER_16;
static const auto battery = RESOURCE_ID_FONT_BAT_16;
static const auto four_char_slot = RESOURCE_ID_FONT_FOURCHAR_22;
inline constexpr auto battery_size = 5;
inline constexpr auto four_char_slot_size = 22;
inline constexpr auto four_char_slot_v_offset = 4;
inline constexpr auto battery_v_offset = 11;
#else
static const auto weather = FONT_KEY_GOTHIC_14;
static const auto battery = RESOURCE_ID_FONT_BAT_16;
static const auto four_char_slot = RESOURCE_ID_FONT_FOURCHAR_16;
inline constexpr auto battery_size = 5;
inline constexpr auto four_char_slot_size = 14;
inline constexpr auto four_char_slot_v_offset = 4;
inline constexpr auto battery_v_offset = 11;
#endif

}  // namespace font
}  // namespace platform
