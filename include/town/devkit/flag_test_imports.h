#ifndef TOWN_DEVKIT_FLAG_TEST_IMPORTS_H
#define TOWN_DEVKIT_FLAG_TEST_IMPORTS_H
/*
 * Imports of the devkit flag-test scene program: the scene images at TOWN 0x7F4000-0x804000 linked at
 * 0x80700000 and its low copies at TOWN 0x82D800-0x846000 (sub-images linked at 0x80700000, 0xA0700000,
 * 0x80003000 and 0x80000000). Several builds of one program, each in a load image of its own. A routine is named
 * by address here when it has no name of its own yet; the address is the one it has in the caller's image, and
 * another image can hold another routine there.
 * foreign-program: town 0x7F4000-0x804000; town 0x82D800-0x846000
 */
#include "common.h"

/* Imported declarations, one per address. */
void func_80000DC8(void);
#include "town/devkit.h"
void func_80700ED8(s32, s32);
s32 func_80700F98(s32);
void func_80701298(s32, s32);
/* --- end of imports --- */

#endif
