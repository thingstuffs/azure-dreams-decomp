#ifndef TOWN_MINIGAME_PICKUP_DATA_H
#define TOWN_MINIGAME_PICKUP_DATA_H

#include "common.h"
#include "town/scene/collision.h"

struct TownEffect;

/* Bouncing coin pickup body.  update_betting_effect fills one as a message and
 * create_bouncing_pickup copies it whole into the payload of a 0x136
 * node (after its ObjectNodeHeader), installs update_bouncing_pickup and draws it
 * with project_sprite_chain; the callback then receives the same record as arg0.
 * The source x halfword at +0x54 is signed.  This record does not describe the
 * ObjectNodeHeader or the separate SpriteFrameState rendering subrecord. */
typedef struct minigame_pickup_source {
    /* 0x00 */ s16 kind; /* update_bouncing_pickup state: 0 waits, 1 launches, 2-5 bounce, 6 retires */
    /* 0x02 */ u16 timer; /* frames left in the current bounce/idle state */
    /* 0x04 */ struct TownEffect *owner; /* betting effect that spawned the pickup; its flag 8 retires every pickup */
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ u8 *callback_data; /* casino_minigame_callback_data, shared with the casino models */
    /* 0x54 */ s16 x; /* grid column: also the coin denomination (0, 1, 2 = 1, 10, 100) */
    /* 0x56 */ s16 y; /* grid row: the sprite shows while it is below the matching payout digit */
} minigame_pickup_source;

/* Stack storage used while update_betting_effect distributes the payout. */
typedef struct BettingPickupFrame {
    minigame_pickup_source message;
    ObjectPosition motion;
    s16 digits[3];
} BettingPickupFrame;

void create_bouncing_pickup(minigame_pickup_source *, ObjectPosition *);

/* minigame_pickup_source.kind. */
enum BouncingPickupState {
    PICKUP_SHOW_COUNT = 0, /* show a digit of the payout */
    PICKUP_SET_FRAMES = 1, /* set the frames */
    PICKUP_FALL = 2, /* fall */
    PICKUP_BOUNCE = 3, /* bounce */
    PICKUP_REST = 4, /* lie still */
    PICKUP_BLINK = 5, /* blink before the end */
    PICKUP_RETIRE = 6, /* remove */
};

#endif
