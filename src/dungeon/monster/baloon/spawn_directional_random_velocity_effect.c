#include "shared/object_node.h"
#include "slus.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/baloon.h"
#include "sdk/libc.h"

#include "dungeon/data.h"
#include "shared/direction.h"

/* Spawns a directional sprite effect near the source with randomized velocity. */
void spawn_directional_random_velocity_effect(ObjectNodeHeader *source, s32 angle)
{
    ObjectNodeHeader *node;
    DirectionalRandomVelocityEffectBody *sprite;
    ActorDirectionStep *direction_step;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        SpriteFrameState *part;

        node->update_callback = advance_damped_fading_effect;

        node->position->x.w.i =
            source->position->x.w.i;
        node->position->y.w.i =
            source->position->y.w.i;
        node->position->z.w.i =
            source->position->z.w.i - 0x58;

        direction_step = &actor_direction_step_pairs[((u32)angle >> DIRECTION_SHIFT) & DIRECTION_MASK];
        node->position->x.w.i += direction_step->x * 0x12;
        node->position->y.w.i += direction_step->y * 0x12;

        node->sprite->depth_bias = 6;
        node->position->velocity_x.v =
            ((rand() & 0x7FFF) - 0x4000) * 0x10;
        node->position->velocity_y.v =
            ((rand() & 0x7FFF) - 0x4000) * 0x10;
        node->position->velocity_z.v =
            ((rand() & 0x7FFF) - 0x4000) * 0x10;

        node->position->velocity_x.v +=
            direction_step->x * 0x1C0000;
        node->position->velocity_y.v +=
            direction_step->y * 0x1C0000;

        sprite = NODE_BODY(node);
        sprite->angle = angle;
        sprite->lifetime = 0xC;
        sprite->lifetime_divisor = 0xC;
        register_node(node, project_sprite_chain);

        part = node->sprite;

        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        part->tpage_abr = BLEND_ADD_QUARTER;
        part->flags |= SPRITE_FLIP_Y;
        part->scale_x = ONE / 2;
        part->scale_y = ONE / 2;
        part->color.c.r = part->color.c.g = part->color.c.b = COLOR_NEUTRAL_LEVEL;
        part->flags |= SPRITE_OWN_CLUT;
        part->clut = CLUT_ID(240, 503);
        select_record_entry_and_value(part, effect_sprite_sources, 0);
    }
}
