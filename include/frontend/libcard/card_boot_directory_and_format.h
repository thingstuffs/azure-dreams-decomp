#ifndef FRONTEND_LIBCARD_CARD_BOOT_DIRECTORY_AND_FORMAT_H
#define FRONTEND_LIBCARD_CARD_BOOT_DIRECTORY_AND_FORMAT_H
/* Card directory operations. */

#include "common.h"
#include "frontend/libcard/boot_card_server_state.h"
#include "sdk/libetc.h"

extern s32 firstfile2(char *, MainCardDirectoryEntry *);
extern MainCardDirectoryEntry *nextfile(MainCardDirectoryEntry *);
extern void format(const char *device);

#endif
