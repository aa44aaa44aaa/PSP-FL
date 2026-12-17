#pragma once
#include "nds/ndstypes.h"
#include "plat.h"
#define BUS_CLOCK 33513982
typedef enum { ClockDivider_1 = 0, ClockDivider_64, ClockDivider_256, ClockDivider_1024 } ClockDivider;
static inline bool isDSiMode(void) { return true; }
static inline void soundEnable(void) {}
static inline void DC_FlushRange(const void *b, u32 n) { (void)b; (void)n; }
static inline void timerStart(int t, ClockDivider d, u16 ticks, void (*cb)(void)) { (void)t; (void)d; (void)ticks; (void)cb; }
static inline u16 timerTick(int t)
{
    uint64_t us = plat_us();
    return (u16)(t == 3 ? us * 523656u / 1000000u : us * 32728u / 1000000u);
}
static inline int enterCriticalSection(void) { plat_lock(); return 1; }
static inline void leaveCriticalSection(int o) { (void)o; plat_unlock(); }
