#ifndef TOWN_DEVKIT_HOST_SERVICES_H
#define TOWN_DEVKIT_HOST_SERVICES_H

#include "common.h"

struct SceneEntry;

/* The routines the devkit host hands to the town devkit images. The table exists in two layouts that agree up to
 * +0x60; the later one has one more slot there, so its trace routines come four bytes later. */

/* The images linked at 0 and in uncached memory. */
typedef struct DevkitServiceTable {
    /* PAD: No image on the disc calls a slot at 0x00-0x4F, 0x58-0x5B, 0x68-0x6B.
     * The host program that fills the table is not on the disc. */
    u8 pad_00[0x50];
    s32 (*lookup)(void *key); /* +0x50: the value for a four-byte key; callers pass a copy of a stored key word */
    s32 (*request)(s32 code); /* +0x54: request 2 answers yes or no; with no callback value found, update_flagged_selection_index asks it and, unless its flag holds the saved selection, asks again; a yes then goes on to the next one */
    u8 pad_58[4];
    s32 (*query)(s32 code); /* +0x5C: the cached table has query at the same offset, and find_devkit_callback_value_index looks up the result of its query 11 in devkit_callback_lookup_bytes */
    s32 (*invoke)(s32 code);  /* +0x60; scripts repeat the call until it returns nonzero */
    void (*print)(char *format, char *name, s32 value); /* +0x64 */
    u8 pad_68[4];
    void (*flush)(s32 mode); /* +0x6C */
    void (*set_mode)(s32 mode); /* +0x70: called with 1 after a failed check is printed */
} DevkitServiceTable;

/* The images linked at 0x80700000. */
typedef struct DevkitCachedServiceTable {
    /* PAD: No image on the disc calls a slot at 0x00-0x4F, 0x58-0x5B, 0x6C-0x73.
     * The host program that fills the table is not on the disc. */
    u8 pad_00[0x50];
    s32 (*lookup)(void *key); /* +0x50 */
    s32 (*request)(s32 code); /* +0x54 */
    u8 pad_58[4];
    s32 (*query)(s32 code); /* +0x5C */
    s32 (*invoke)(s32 code);  /* +0x60; scripts repeat the call until it returns nonzero */
    void (*invoke_entry)(s32 code, struct SceneEntry *entry, s32 value); /* +0x64 */
    void (*print)(char *format, char *name, s32 value); /* +0x68 */
    u8 pad_6C[8];
    void (*set_mode)(s32 mode); /* +0x74 */
} DevkitCachedServiceTable;

#endif
