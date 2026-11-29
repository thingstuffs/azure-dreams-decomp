#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "dungeon/monster/saber.h"
#include "slus.h"

typedef struct S_80AC55DC_1 {
    u8 pad_00[0x8];
    void * unk_08;
} S_80AC55DC_1;   /* arg0 in create_returning_sprite_effect */


   /* ((S_80AC55DC_1 *)arg0)->unk_08 in create_returning_sprite_effect */

#include "dungeon/effect/sprite/shared_entries.h"

/* Creates a sprite effect offset from its origin and initializes its return motion. */
void create_returning_sprite_effect(
    S_80AC55DC_1 *origin, s16 effect_id, s32 effect_value, s16 duration,
    s32 offset_x, s32 offset_y, s32 offset_z)
{
    ObjectNodeHeader *node;
    ReturningSpriteEffect *work;
    SpriteFrameState *sprite;
    u16 sprite_flags;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    s32 t;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        node->update_callback = update_shrinking_sprite_effect;

        node->position->x.w.i =
            ((MovingPosition *)(origin->unk_08))->x + offset_x;
        node->position->y.w.i =
            ((MovingPosition *)(origin->unk_08))->y + offset_y;
        node->position->z.w.i =
            ((MovingPosition *)(origin->unk_08))->z + offset_z - 0x14;

        work = NODE_BODY(node);
        work->origin_x = ((MovingPosition *)(origin->unk_08))->x;
        work->origin_y = ((MovingPosition *)(origin->unk_08))->y;
        work->origin_z = ((MovingPosition *)(origin->unk_08))->z;
        step_x = -(offset_x << 16) / (duration / 8);
        work->step[0] = step_x / 2;
        step_y = -(offset_y << 16) / (duration / 8);
        work->step[1] = step_y / 2;
        step_z = -(offset_z << 16) / (duration / 8);
        t = step_z / 2;
        work->step[2] = t;
        t = step_x;
        if (t < 0) {
            t += 3;
        }
        work->step_delta[0] = t >> 2;
        work->step_delta[1] = step_y / 4;
        work->step_delta[2] = step_z / 4;

        work->effect_id = effect_id;
        work->fade = duration;
        work->fade_duration = duration;
        register_node(node, project_sprite_chain);

        sprite = node->sprite;
        sprite_flags = sprite->flags;
        sprite->tpage_abr = 0x20;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        sprite->flags = sprite_flags | 0xC;
        work->color.word = effect_value;
        work->effect_value = effect_value;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}

