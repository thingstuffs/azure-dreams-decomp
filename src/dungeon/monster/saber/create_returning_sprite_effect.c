#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "dungeon/monster/saber.h"
#include "slus.h"

#include "dungeon/effect/sprite/shared_entries.h"

/* Creates a sprite effect offset from its origin and initializes its return motion. */
void create_returning_sprite_effect(
    ObjectNodeHeader *origin, s16 effect_id, s32 effect_value, s16 duration,
    s32 offset_x, s32 offset_y, s32 offset_z)
{
    ObjectNodeHeader *node;
    ReturningSpriteEffect *work;
    SpriteFrameState *sprite;
    u16 sprite_flags;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        node->update_callback = update_shrinking_sprite_effect;

        node->position->x.w.i =
            (u16)origin->position->x.w.i + offset_x;
        node->position->y.w.i =
            (u16)origin->position->y.w.i + offset_y;
        node->position->z.w.i =
            (u16)origin->position->z.w.i + offset_z - 0x14;

        work = NODE_BODY(node);
        work->origin_x = (u16)origin->position->x.w.i;
        work->origin_y = (u16)origin->position->y.w.i;
        work->origin_z = (u16)origin->position->z.w.i;
        work->step[0] = -(offset_x << 16) / (duration / 8) / 2;
        work->step[1] = -(offset_y << 16) / (duration / 8) / 2;
        work->step[2] = -(offset_z << 16) / (duration / 8) / 2;
        work->step_delta[0] = -(offset_x << 16) / (duration / 8) / 4;
        work->step_delta[1] = -(offset_y << 16) / (duration / 8) / 4;
        work->step_delta[2] = -(offset_z << 16) / (duration / 8) / 4;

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
        sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        work->color.word = effect_value;
        work->effect_value = effect_value;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}

