#ifndef TOWN_DEVKIT_HOST_SERVICES_H
#define TOWN_DEVKIT_HOST_SERVICES_H

#include "common.h"

struct CdQueueEntry;
struct DungeonItemEntry;
struct ObjectNodeHeader;

/* The routines the devkit host hands to the town devkit images. Each table starts with the town's script calls: the
 * entry at byte 4 * n is call n, as in TownServiceTable (shared/town_services.h). What the images pass and do with the
 * results shows it for 20, 21, 23 and 24 in both tables and for 25 in the later one, and 20 and 21 stand at the same
 * bytes of TownServiceTable. Call 25, Control_CD, is new in the later table: that is why what follows the calls, the
 * host's own routines, stands four bytes later there. The host program that fills the tables is not on the disc. */

/* The images linked at 0 and in uncached memory: calls 0 to 24. */
typedef struct DevkitServiceTable {
    /* PAD: No image on the disc calls a slot at 0x00-0x4F, 0x58-0x5B, 0x68-0x6B.
     * The host program that fills the table is not on the disc. */
    u8 pad_00[0x50]; /* the place of calls 0 to 19 */
    s32 (*get_item_buy_money)(struct DungeonItemEntry *item); /* +0x50 */
    s32 (*rand_sn)(s32 limit); /* +0x54: the images pass 2 and take the result as yes or no */
    u8 pad_58[4]; /* the place of call 22 */
    s32 (*f_LandBuildingNo)(s32 entry_index); /* +0x5C: called with the lot of the player's home */
    struct ObjectNodeHeader *(*open_twin_souko)(s32 option); /* +0x60; scripts repeat the call until it returns nonzero */
    void (*print)(char *format, char *name, s32 value); /* +0x64 */
    u8 pad_68[4];
    void (*flush)(s32 mode); /* +0x6C */
    void (*set_mode)(s32 mode); /* +0x70: called with 1 after a failed check is printed */
} DevkitServiceTable;

/* The images linked at 0x80700000: calls 0 to 25. */
typedef struct DevkitCachedServiceTable {
    /* PAD: No image on the disc calls a slot at 0x00-0x4F, 0x58-0x5B, 0x6C-0x73.
     * The host program that fills the table is not on the disc. */
    u8 pad_00[0x50]; /* the place of calls 0 to 19 */
    s32 (*get_item_buy_money)(struct DungeonItemEntry *item); /* +0x50 */
    s32 (*rand_sn)(s32 limit); /* +0x54 */
    u8 pad_58[4]; /* the place of call 22 */
    s32 (*f_LandBuildingNo)(s32 entry_index); /* +0x5C */
    struct ObjectNodeHeader *(*open_twin_souko)(s32 option); /* +0x60 */
    struct CdQueueEntry *(*Control_CD)(s32 event_code, void *event_data, void *payload); /* +0x64 */
    void (*print)(char *format, char *name, s32 value); /* +0x68 */
    u8 pad_6C[8];
    void (*set_mode)(s32 mode); /* +0x74 */
} DevkitCachedServiceTable;

#endif
