#include "settings_defs.h"

// This should've been strftime(3) format strings, but Pebble's implementation
// has no way to produce space-padded month number.
static const char kDateFormat[][14] = {
    [0] = "",
    [DateStyle::MonthDay] = "%2d-%2d",
    [DateStyle::MonthPaddedDay] = "%2d-%02d",
    [DateStyle::PaddedMonthDay] = "%02d-%2d",
    [DateStyle::PaddedMonthPaddedDay] = "%02d-%02d",
    [DateStyle::DayMonth] = "%2d-%2d",
    [DateStyle::DayPaddedMonth] = "%2d-%02d",
    [DateStyle::PaddedDayMonth] = "%02d-%2d",
    [DateStyle::PaddedDayPaddedMonth] = "%02d-%02d",
};
static const size_t kNumDateFormats =
    sizeof(kDateFormat) / sizeof(kDateFormat[0]);

static const char kShortDateFormat[kNumDateFormats][13] = {
    [0] = "",
    [DateStyle::MonthDay] = "%2d%2d",
    [DateStyle::MonthPaddedDay] = "%2d%02d",
    [DateStyle::PaddedMonthDay] = "%02d%2d",
    [DateStyle::PaddedMonthPaddedDay] = "%02d%02d",
    [DateStyle::DayMonth] = "%2d%2d",
    [DateStyle::DayPaddedMonth] = "%2d%02d",
    [DateStyle::PaddedDayMonth] = "%02d%2d",
    [DateStyle::PaddedDayPaddedMonth] = "%02d%02d",
};
static const char kDayFormat[kNumDateFormats][5] = {
    [0] = "",
    [DateStyle::MonthDay] = "%2d",
    [DateStyle::MonthPaddedDay] = "%02d",
    [DateStyle::PaddedMonthDay] = "%2d",
    [DateStyle::PaddedMonthPaddedDay] = "%02d",
    [DateStyle::DayMonth] = "%2d",
    [DateStyle::DayPaddedMonth] = "%2d",
    [DateStyle::PaddedDayMonth] = "%02d",
    [DateStyle::PaddedDayPaddedMonth] = "%02d",
};
static const char kMonthFormat[kNumDateFormats][5] = {
    [0] = "",
    [DateStyle::MonthDay] = "%2d",
    [DateStyle::MonthPaddedDay] = "%2d",
    [DateStyle::PaddedMonthDay] = "%02d",
    [DateStyle::PaddedMonthPaddedDay] = "%02d",
    [DateStyle::DayMonth] = "%2d",
    [DateStyle::DayPaddedMonth] = "%02d",
    [DateStyle::PaddedDayMonth] = "%2d",
    [DateStyle::PaddedDayPaddedMonth] = "%02d",
};

void DateStyle::FormatDate(BufferView& buf, struct tm* ts, bool shorter) const {
  if (value > 0 && value < kNumDateFormats) {
    const char* fmt = kDateFormat[value];
    if (shorter) fmt = kShortDateFormat[value];
    switch (value) {
      case MonthDay:
      case MonthPaddedDay:
      case PaddedMonthDay:
      case PaddedMonthPaddedDay:
        snprintf(buf.data(), buf.capacity(), fmt, ts->tm_mon + 1, ts->tm_mday);
        break;
      case DayMonth:
      case DayPaddedMonth:
      case PaddedDayMonth:
      case PaddedDayPaddedMonth:
        snprintf(buf.data(), buf.capacity(), fmt, ts->tm_mday, ts->tm_mon + 1);
        break;
    }
  }
}

void DateStyle::FormatDay(BufferView& buf, struct tm* ts) const {
  if (value > 0 && value < kNumDateFormats) {
    const char* fmt = kDayFormat[value];
    snprintf(buf.data(), buf.capacity(), fmt, ts->tm_mday);
  }
}

void DateStyle::FormatMonth(BufferView& buf, struct tm* ts) const {
  if (value > 0 && value < kNumDateFormats) {
    const char* fmt = kMonthFormat[value];
    snprintf(buf.data(), buf.capacity(), fmt, ts->tm_mon + 1);
  }
}

size_t InfoSlotConfig::StyleType::MaxLength(InfoSlot slot) const {
  switch (slot) {
    case InfoSlot::FourChar:
      return 4;
    case InfoSlot::TopBranding:
    case InfoSlot::BottomBranding:
      return 0;
    case InfoSlot::TopLeft:
    case InfoSlot::TopRight:
    case InfoSlot::BottomLeft:
    case InfoSlot::BottomRight:
      return value == StyleSmaller ? 8 : 6;
    case InfoSlot::BottomJoined:
      return value == StyleSmaller ? 8 * 2 : 6 * 2;
  }
  return 0;
}
