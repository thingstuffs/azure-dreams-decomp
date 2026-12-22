#ifndef DUNGEON_ITEM_SLOT_VIEW_MARKER_H
#define DUNGEON_ITEM_SLOT_VIEW_MARKER_H

#include "common.h"

/* Direction and decaying speed of the backward-moving particle. */
typedef struct ReverseDirectionParticleBody {
    u8 reserved_00[0x14];
    s16 direction;
    u8 reserved_16[0x1C];
    s16 speed;
} ReverseDirectionParticleBody;

/* The transition node waits for the action log before turning both markers. */
typedef struct MarkerTransitionBody {
    u8 pad_00[4];
    s16 transition_parameter;
} MarkerTransitionBody;

/* Body allocated by create_slot_positioned_effect and advanced by its node callback. */
typedef struct SlotViewMarkerBody {
    u16 state;
    u16 rest_angle;
    s16 turn_steps;
    u8 pad_06[2];
    s16 unk_08;
    s16 target_angle;
    s16 shake_timer;
    s16 base_z;
    s16 slot;
} SlotViewMarkerBody;

/* The boundary script is copied to the action log in a single eight-byte transfer. */
typedef struct {
    u8 bytes[8];
} __attribute__((packed)) Packed8;

extern Packed8 map_boundary_lift_timed_sequence;

struct LinkedParticleEffectBody;
void advance_linked_particle_effect_state(struct LinkedParticleEffectBody *body);

/* Linked copy of advance_linked_particle_effect_state. */
void func_801756D4(struct LinkedParticleEffectBody *);

#endif
