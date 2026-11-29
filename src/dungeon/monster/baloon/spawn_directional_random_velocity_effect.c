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
extern u8 D_80171384[];

/* Spawns a directional sprite effect near the source with randomized velocity. */
void spawn_directional_random_velocity_effect(ObjectNodeHeader *source, s32 angle)
{
    ObjectNodeHeader *node;
    DirectionalRandomVelocityEffectBody *sprite;
    s16 *direction_step;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        node->update_callback = D_80171384;

        node->position->x.w.i =
            source->position->x.w.i;
        node->position->y.w.i =
            source->position->y.w.i;
        node->position->z.w.i =
            source->position->z.w.i - 0x58;

        direction_step = (s16 *)((u8 *)actor_direction_step_pairs + (((u32)angle >> 7) & 0x1C));
        node->position->x.w.i += direction_step[0] * 0x12;
        node->position->y.w.i += direction_step[1] * 0x12;

        node->sprite->depth_bias = 6;
        node->position->velocity_x.v =
            ((rand() & 0x7FFF) - 0x4000) * 0x10;
        node->position->velocity_y.v =
            ((rand() & 0x7FFF) - 0x4000) * 0x10;
        node->position->velocity_z.v =
            ((rand() & 0x7FFF) - 0x4000) * 0x10;

        node->position->velocity_x.v +=
            direction_step[0] * 0x1C0000;
        node->position->velocity_y.v +=
            direction_step[1] * 0x1C0000;

        sprite = NODE_BODY(node);
        sprite->angle = angle;
        sprite->lifetime = 0xC;
        sprite->lifetime_divisor = 0xC;
        register_node(node, project_sprite_chain);

        {
            SpriteFrameState *part = node->sprite;

            part->flags |= 0xC;
            part->tpage_abr = 0x60;
            part->flags |= 2;
            part->scale_x = 0x800;
            part->scale_y = 0x800;
            part->color.c.b = 0x80;
            part->color.c.g = 0x80;
            part->color.c.r = 0x80;
            part->flags |= 0x100;
            part->clut = 0x7DCF;
            select_record_entry_and_value(part, effect_sprite_sources, 0);
        }
    }
}
