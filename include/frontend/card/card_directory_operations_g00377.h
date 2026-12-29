#ifndef FRONTEND_CARD_CARD_DIRECTORY_OPERATIONS_G00377_H
#define FRONTEND_CARD_CARD_DIRECTORY_OPERATIONS_G00377_H
/* Card directory operations. */

#include "common.h"
#include "modules/main_server_ship.h"
#include "sdk/libetc.h"

extern s32 firstfile2(char *, MainCardDirectoryEntry *);
extern MainCardDirectoryEntry *nextfile(MainCardDirectoryEntry *);
extern void format(const char *device);

#endif
