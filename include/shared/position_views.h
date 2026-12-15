#ifndef SHARED_POSITION_VIEWS_H
#define SHARED_POSITION_VIEWS_H
#include "common.h"


/* Exact access views shared across registered binary consumers. */
/* Unsigned countdown/state halfword at +A; preserves wrap and signed tests at each use. */
typedef struct UnsignedCountdownView {
    unsigned char pad_00[0xA];
    unsigned short unk_0A;
} UnsignedCountdownView;

/* Signed integer halves at +2/+6/+A of a twelve-byte 16.16 position (x, y, z words).  It views a position the
 * caller supplies, and it also types the standalone curved_trail_position global, whose integer halves
 * update_nine_effect_launcher.c reads and writes. */
typedef struct SignedPositionView {
    unsigned char pad_00[0x2];
    short x; /* signed integer X component, in world units */
    unsigned char pad_04[0x2];
    short y; /* signed integer Y component, in world units */
    unsigned char pad_08[0x2];
    short z; /* signed integer height component, in world units */
} SignedPositionView;

#endif
