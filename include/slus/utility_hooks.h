#ifndef INCLUDE_SLUS_UTILITY_HOOKS_H
#define INCLUDE_SLUS_UTILITY_HOOKS_H

#include "common.h"

s32 return_zero_variadic(const char *format, ...);
void zero_words(void *dst, s32 count);

#endif
