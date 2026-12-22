/* Stand-in declarations for the Psy-Q SDK library libc. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBC_H
#define SDK_LIBC_H

#include "common.h"

#include "sdk/abs.h"
#include "sdk/memory.h"
#include "sdk/strcpy.h"
char * strcat(char *, const char *);
char * func_80069E88(char *, const char *, s32);
s32 strlen(const char *);
s32 func_80069EF8(void);
s32 printf(const char *, ...);
s32 puts(const char *);
#include "sdk/rand.h"
void srand(u32);
s32 strcmp(const char *, const char *);
char * strncat(char *, const char *, s32);
s32 strncmp(const char *, const char *, s32);
char * strncpy(char *, const char *, s32);

/* Functions and data declared for other files. */
char * rindex(char *, s32);

#endif
