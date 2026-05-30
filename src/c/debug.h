#pragma once

#define DEBUG 0

#if DEBUG
#define DEBUG_LOG(fmt, ...) APP_LOG(APP_LOG_LEVEL_DEBUG, fmt, __VA_ARGS__)
#else
#define DEBUG_LOG(fmt, ...)
#endif
