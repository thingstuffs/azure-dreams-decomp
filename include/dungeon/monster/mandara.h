#ifndef DUNGEON_MONSTER_MANDARA_H
#define DUNGEON_MONSTER_MANDARA_H

#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
/* The rectangle of the picture that the spin draws turned about its middle. */
extern const RECT mandara_clip_rect;
extern u8 mandara_direction_frames[];

/* Texture size record. No routine uses it. */
typedef struct MandaraStripMaterial {
    u8 pad_00[4];
    u8 texture_width;
    u8 pad_05;
    s16 texture_height;
} __attribute__((packed)) MandaraStripMaterial;

/* Lifetime and placement for the wavy strips drawn during MANDARA_STATE_SPIN. */
typedef struct MandaraWavyStripBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xA1, 0xAA-0xAB keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    s16 ticks_remaining;
    u8 pad_98[0xA];
    SVECTOR position; /* where the strips stand */
    u8 pad_AA[2];
    u32 color;
} MandaraWavyStripBody;

/* Both 0x312 particle creators clear this byte after setting up the sprite.
 * retire_finished_sprite_effect needs only the sprite and the node flags. */
typedef struct MandaraParticleBody {
    /* PAD: Bytes 0x00-0x99 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x9A];
    u8 unread_byte; /* both creators clear it, no routine reads it */
} MandaraParticleBody;

void update_mandara_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor);

void update_mandara_defeat(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *visual_data, ActorRecord *entity);

void update_mandara_behavior(ActorRecord *self_object, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

/* Callback entry points. */
s32 draw_layered_wavy_object_strips(MandaraWavyStripBody *object_data, ObjectPosition *unused_position, SpriteFrameState *sprite);
void fade_out_timed_effect(MandaraWavyStripBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* Body of the node that blend_animation_palette_and_complete runs to blend one palette into another: ticks passed and
 * wanted (frame, duration), the direction (reverse_blend) and the video memory row that StoreImage reads. */
typedef struct MandaraEntryEffectBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0x9D keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    s16 frame;
    u8 pad_98[0x6];
    s16 reverse_blend;
    RECT source_rect;
    s16 duration;
} MandaraEntryEffectBody;

/* MandaraEntryEffectBody.reverse_blend chooses the direction of the sleep palette blend. */
enum MandaraBlendDirection {
    MANDARA_BLEND_TO_SLEEP = 0, /* Increase the sleep color contribution as the blend frame advances */
    MANDARA_BLEND_TO_WAKE = 1, /* Count the blend frame backward to restore the waking colors */
};

void blend_animation_palette_and_complete(MandaraEntryEffectBody *effect);

void update_mandara_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord *spawn_mandara(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);


extern u8 dungeon_mandara_merry_dance_tail_message[];
extern u8 mandara_attack_direction_frames[];
extern u8 mandara_defeat_direction_frames[];
extern u8 mandara_hop_direction_frames[];
extern u8 mandara_landing_direction_frames[];
extern u8 func_80175258[];
extern u8 func_80175298[];
extern u8 mandara_hurt_direction_frames[];
void mandara_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 mandara_spell_direction_frames[];

s16 try_begin_mandara_attack_or_spin(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_mandara_attack_or_spin(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* ActorRecord.action_state_flags of this monster. */
#define MANDARA_SPIN_CHOSEN 0x8000 /* the next attack is MANDARA_STATE_SPIN */

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum MandaraState {
    MANDARA_STATE_SPIN = 0x17, /* turn the actor found ahead round and round and try to confuse it */
};

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP. */
enum MandaraSleepPhase {
    MANDARA_SLEEP_BEGIN = 0, /* wait for the end of the running frames, then set the sleep frames */
    MANDARA_SLEEP_CHANGE_COLOURS = 1, /* change to the colours of the sleep in eight ticks (off screen at once) */
    MANDARA_SLEEP_WAIT = 2, /* wait asleep */
    MANDARA_SLEEP_END = 3, /* change back in eight ticks (off screen at once), give control back */
};

/* Layout of the source and blended colors for the Mandara sleep effect. */
enum MandaraPaletteLayout {
    MANDARA_SLEEP_COLOR_OFFSET = 0x30, /* Find the sleep colors three palette blocks beyond the waking colors */
    MANDARA_BLEND_SLEEP_Y = 0x100, /* Use these rows for the transition into sleep */
    MANDARA_PALETTE_COLORS = 0x100, /* Keep the source row, copy limit and blend buffer the same size */
    MANDARA_BLEND_WAKE_Y = 0x102, /* Use the next pair of rows when waking up */
    MANDARA_BLEND_X = 0x340, /* Place the blended rows at the base X used by the sprite CLUT lookup */
};

#endif
