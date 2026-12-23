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

/* Creates an effect node with phase-based color, random rotation, and offset coordinates. */
void *create_phase_colored_effect(ColorCyclingShrinkEffect *owner, ObjectPosition *source_coords, s16 phase_index, s32 effect_param)
{
    s32 color_level;
    s32 phase_half;
    s32 random_angle;
    s32 phase;
    s16 phase_bit;
    s16 phase_half_s16;
    SpriteFrameState *part;
    PhaseColoredOrbitBody *base;
    ObjectPosition *coords;
    ObjectNodeHeader *node;
    s32 end_z;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        node->update_callback = update_orbital_motion_effect;
        base = NODE_BODY(node);
        base->owner = owner->owner;
        base->elapsed_ticks = 0;
        base->lifetime = 0x10;

        color_level = entity_height_offsets[owner->target->species] * 3 / 4;
        phase = (s16)(phase_index + 1);
        base->orbit_scale = color_level;
        base->wave_offset = color_level;
        base->angle = effect_param;

        part = node->sprite;
        part->color.c.r = (phase / 4) * 0x80;
        phase_half = phase / 2;
        phase_half_s16 = phase_half;
        phase_bit = phase_half_s16 % 2;
        part->color.c.g = phase_bit * 0x80;
        phase_bit = phase - (phase_half * 2);
        part->color.c.b = phase_bit * 0x80;
        part->clut = 0x7DCF;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        part->tpage_abr |= BLEND_ADD;
        part->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(part, shared_sprite_entries, 0);

        random_angle = rand();
        part->angle_z = random_angle % 0x1000;
        part->scale_x = part->scale_y = 0xC00;
        register_node(node, project_sprite_chain);

        coords = node->position;
        *coords = *source_coords;
        coords->velocity_x.v = coords->x.v;
        coords->velocity_y.v = coords->y.v;
        coords->velocity_z.v = coords->z.v;
        end_z = coords->velocity_z.v + (base->orbit_scale << 16);
        coords->velocity_z.v = end_z;
        return node;
    }
    return node;
}
