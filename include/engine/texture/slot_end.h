#ifndef ENGINE_TEXTURE_SLOT_END_H
#define ENGINE_TEXTURE_SLOT_END_H

#include "common.h"

/* A slot ends with a kind-1 link to an indexed entry of another slot.
 * Only the link form of the eight-byte entry is initialized here. */
typedef struct SlotEndLink {
    u8 pad_00[2];
    u16 kind;
    struct SlotEndLink *target;
} SlotEndLink;

typedef struct SlotLinkTable {
    SlotEndLink **starts;
    u32 count;
    SlotEndLink *end;
} SlotLinkTable;

typedef struct S_800485E0_Obj {
    u8 pad_00[0x28];
    SlotLinkTable **table;
} SlotLinkOwner;

#endif
