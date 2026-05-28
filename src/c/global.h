#pragma once

extern "C" {
#include <pebble.h>
}

// Persistent storage key
#define VERSION 81
#define SETTINGS_KEY 1
#define WEATHER_KEY 2

// Draws are referenced to these if the layout changes.
#if defined(PBL_RECT)
#define SCREENTOP 29
#define SCREENLEFT 4
#else
#define SCREENTOP 35
#define SCREENLEFT 22
#endif

extern bool s_jsReady;

extern HealthValue bpmOld;
extern HealthValue bpmValue;
extern HealthValue stepsValue;
extern char hrArrow;

extern AppTimer *s_vibe_timer;
extern unsigned char tapDuration;
extern bool tapTrigger;
extern bool vibeTrigger;

extern bool bluetoothState;
extern bool bluetoothStateOld;
extern bool quietTimeState;

extern unsigned char batteryLevel;
extern unsigned char batteryCharge;

// Static Buffers (One larger than max size to account for end char)
extern char s_bufferHour[6];
extern char s_bufferSecond[3];
extern char s_bufferFourData[5];
extern char s_bufferInfoLeft[9];
extern char s_bufferInfoRight[9];
extern char s_bufferBottomLeft[9];
extern char s_bufferBottomRight[9];
extern char s_bufferBottom[17];
extern char s_bufferWeatherTop[64];
extern char s_bufferWeatherBottom[64];

void handle_battery(BatteryChargeState charge_state);
void handle_bluetooth(bool connected);
void handle_tap(AccelAxisType axis, int32_t direction);
void handle_health(HealthEventType event, void *context);
void tick_handler(struct tm *tick_time, TimeUnits units_changed);
void timeInit();

char *getSlotData(char *inBuf, bool tap);

void init();
void vibes_pwm(int8_t strength, uint16_t duration, bool twice);
void vibrate(int8_t style);
char *upcase(char *str);
void editTextLayer(TextLayer *layer, GRect location, GColor colour,
                   GColor background, GFont font, GTextAlignment alignment);
char *getDateString(bool four, unsigned char mode);
