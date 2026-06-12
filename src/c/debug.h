#pragma once

#if !defined(DEBUG)
#define DEBUG 0
#endif

#if DEBUG
#define DEBUG_LOG(...) APP_LOG(APP_LOG_LEVEL_DEBUG, __VA_ARGS__)
#else
#define DEBUG_LOG(...)
#endif
