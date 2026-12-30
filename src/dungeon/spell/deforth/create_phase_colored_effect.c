#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"

#define NORETURN

#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect.h"

/* Creates a sprite colored by phase, with random rotation, and stores the center it orbits, offset on Z from the
 * source. */
void *create_phase_colored_effect(ColorCyclingShrinkEffect *owner, ObjectPosition *source_coords, s16 phase_index,
                                  s32 angle) {
    s32 orbit_scale;
    s16 phase_half;
    s16 channel_bit;
    s32 random_angle;
    s32 phase;
    SpriteFrameState *sprite;
    PhaseColoredOrbitBody *body;
    ObjectPosition *coords;
    ObjectNodeHeader *node;
    s32 center_z;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = update_orbital_motion_effect;
        body = NODE_BODY(node);
        body->owner = owner->owner;
        body->elapsed_ticks = 0;
        body->lifetime = 16;

        orbit_scale = entity_height_offsets[owner->target->creature.species] * 3 / 4;
        phase = (s16)(phase_index + 1);
        body->orbit_scale = orbit_scale;
        body->wave_offset = orbit_scale;
        body->angle = angle;

        sprite = node->sprite;
        sprite->color.c.r = (phase / 4) * 0x80;
        phase_half = phase / 2;
        channel_bit = phase_half % 2;
        sprite->color.c.g = channel_bit * 128;
        channel_bit = phase % 2;
        sprite->color.c.b = channel_bit * 128;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);

        random_angle = rand();
        sprite->angle_z = random_angle % 0x1000;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
        register_node(node, project_sprite_chain);

        coords = node->position;
        *coords = *source_coords;
        coords->velocity_x.v = coords->x.v;
        coords->velocity_y.v = coords->y.v;
        coords->velocity_z.v = coords->z.v;
        center_z = coords->velocity_z.v + (body->orbit_scale << 16);
        coords->velocity_z.v = center_z;
        return node;
    }
    return node;
}
