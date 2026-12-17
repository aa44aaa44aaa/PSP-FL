#ifndef PSPFL_SYRUM_HOST_H
#define PSPFL_SYRUM_HOST_H
#include "engine.h"
int syrum_host_start(uint32_t rate);
void syrum_host_set_rate(uint32_t rate);
void syrum_host_attach(const void *mixer);
void syrum_host_sync(Project *p);
void syrum_host_default_patch(Project *p);
void syrum_host_overload(void);
int syrum_host_ready(void);
int syrum_host_wave(int16_t *out, int n);
void syrum_host_edit(int on);
#endif
