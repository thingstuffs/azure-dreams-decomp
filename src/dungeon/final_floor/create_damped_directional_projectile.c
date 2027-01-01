#include "sdk/libc.h"
#include "engine/graphics.h"
#include "slus.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"

#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/sprite/node_update_callbacks.h"
#include "shared/slus_callbacks.h"
#include "shared/direction.h"

/* Creates an effect at an offset position with direction-based motion and sprite settings. */
void create_damped_directional_projectile(ObjectPosition *position, s16 x_offset, s16 y_offset, s16 z_offset) {
    SignedPair16 direction_table[DIRECTION_COUNT] = {
        { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 }
    };
    ObjectNodeHeader *anchor_node;
    ActorRecord *anchor_actor;
    ObjectPosition *motion;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;

    anchor_node = &scene_object_list_anchor;
    anchor_actor = NODE_BODY(anchor_node);
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        SpriteFrameState *render_state;

        effect->update_callback = &update_damped_animated_sprite;
        register_node(effect, project_sprite_chain);

        render_state = effect->sprite;
        render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_state->tpage_abr = BLEND_ADD;
        render_state->depth_bias = 6;
        render_state->flags |= SPRITE_FLIP_Y;
        motion = effect->position;
        motion->x.v = position->x.v;
        motion->y.v = position->y.v;
        motion->z.v = position->z.v;
        motion->x.w.i += x_offset;
        motion->y.w.i += y_offset;
        motion->z.w.i += z_offset;
        motion->velocity_x.v = direction_table[FACING_DIRECTION(anchor_actor->creature.facing)].x * 0x180000;
        motion->velocity_y.v = direction_table[FACING_DIRECTION(anchor_actor->creature.facing)].y * 0x180000;
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}
