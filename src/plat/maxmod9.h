#pragma once
#include "nds.h"
typedef uint32_t mm_word;
typedef void *mm_addr;
typedef enum { MM_STREAM_16BIT_STEREO = 3 } mm_stream_formats;
typedef enum { MM_TIMER0 = 0 } mm_stream_timer;
typedef mm_word (*mm_stream_func)(mm_word length, mm_addr dest, mm_stream_formats format);
typedef struct {
    mm_word sampling_rate, buffer_length;
    mm_stream_func callback;
    mm_word format, timer;
    bool manual;
} mm_stream;
typedef struct { mm_word mod_count, samp_count, mem_bank, fifo_channel; } mm_ds_system;
#define FIFO_MAXMOD 3
static mm_stream_func s_mmcb;
static void mm_tramp(int16_t *out, uint32_t n) { s_mmcb(n, out, MM_STREAM_16BIT_STEREO); }
static inline bool mmInit(mm_ds_system *s) { (void)s; return true; }
static inline void mmStreamOpen(mm_stream *s) { s_mmcb = s->callback; plat_audio_open(s->sampling_rate, s->buffer_length, mm_tramp); }
static inline void mmStreamClose(void) { plat_audio_close(); }
