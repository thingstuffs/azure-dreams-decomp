#ifndef DUNGEON_EFFECT_POPUP_BODY_H
#define DUNGEON_EFFECT_POPUP_BODY_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "slus/display_commands.h"
#include "shared/entity.h"
#include "shared/object_node.h"

/* ActorValuePopupBody.phase. The number bounces through the first three phases. */
enum ActorValuePopupPhase {
    VALUE_POPUP_BEGIN = 0,
    VALUE_POPUP_FADE_IN = 1,
    VALUE_POPUP_BOUNCE = 2, /* until the bounces die away */
    VALUE_POPUP_REST = 3,
    VALUE_POPUP_LEAVE = 4, /* fades or shrinks, then is removed */
};

/* create_actor_value_popup installs either fading callback on this body. */
typedef struct ActorValuePopupBody {
    ObjectNodeHeader *owner;
    /* UNION: update_anchored_fading_effect.c and update_attached_fading_effect.c store and read the velocity word whole and also read its high halfword. */
    union { struct { s32 v; } at00; struct { u8 pad[2]; s16 v; } at02; } bounce_velocity;
    s16 phase;
    s16 phase_ticks;
    s16 frame_count;
    s16 flashing;
    s16 start_delay;
    u8 pad_12[2];
    ObjectPosition *anchor_position;
    u16 anchor_x;
    u16 anchor_y;
    u16 anchor_z;
} ActorValuePopupBody;

/* The popup keeps its glyph commands between the fade state and the allocated position. */
typedef struct ActorValuePopup {
    ActorValuePopupBody fade;
    SpritePartTexture glyphs[14];
} ActorValuePopup;

#endif
