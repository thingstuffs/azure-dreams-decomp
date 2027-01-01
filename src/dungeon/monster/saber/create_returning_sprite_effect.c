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
    ObjectNodeHeader *origin, s16 effect_id, s32 color, s16 duration,
    s16 offset_x, s16 offset_y, s16 offset_z) {
    ObjectNodeHeader *node;
    ReturningSpriteEffect *body;
    SpriteFrameState *sprite;
    u16 sprite_flags;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = update_shrinking_sprite_effect;

        node->position->x.w.i =
            origin->position->x.w.i + offset_x;
        node->position->y.w.i =
            origin->position->y.w.i + offset_y;
        node->position->z.w.i =
            origin->position->z.w.i + offset_z - 20;

        body = NODE_BODY(node);
        body->origin_x = origin->position->x.w.i;
        body->origin_y = origin->position->y.w.i;
        body->origin_z = origin->position->z.w.i;
        body->velocity_x = -(offset_x << 16) / (duration / 8) / 2;
        body->velocity_y = -(offset_y << 16) / (duration / 8) / 2;
        body->velocity_z = -(offset_z << 16) / (duration / 8) / 2;
        body->acceleration_x = -(offset_x << 16) / (duration / 8) / 4;
        body->acceleration_y = -(offset_y << 16) / (duration / 8) / 4;
        body->acceleration_z = -(offset_z << 16) / (duration / 8) / 4;

        body->effect_id = effect_id;
        body->fade = duration;
        body->fade_duration = duration;
        register_node(node, project_sprite_chain);

        sprite = node->sprite;
        sprite_flags = sprite->flags;
        sprite->tpage_abr = BLEND_ADD;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        body->color.word = color;
        body->initial_color = color;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}
