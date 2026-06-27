#pragma once

#if !defined(DEBUG)
#define DEBUG 0
#endif

#if DEBUG
#define IF_DEBUG(a, b) (a)
#else
#define IF_DEBUG(a, b) (b)
#endif

// Nothing personal against aplite, but the added debug logging no longer fits
// into binary size limit, even with -flto.
#if DEBUG && !defined(PBL_PLATFORM_APLITE)
#define DEBUG_LOG(...) APP_LOG(APP_LOG_LEVEL_DEBUG, __VA_ARGS__)
#else
#define DEBUG_LOG(...)
#endif
