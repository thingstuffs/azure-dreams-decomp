#include "shared/entity.h"
#include "engine/node/registration.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/monster/kid/spawn_kid.h"
#include "shared/monster_ids.h"
#include "shared/object_node.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/kid.h"
#include "dungeon/actor.h"
#include "slus/data.h"
#include "dungeon/effect/sprite.h"

/* Spawn a hovering Kid on the side chosen by the flags. With no flags Kid may start asleep.
 * If the linked sprite cannot be allocated, still try to place Kid and return the actor. Only failure to allocate Kid returns NULL. */
ActorRecord *spawn_kid(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;
    s32 child_index;
    s32 entry_index;

    actor = NULL;
    node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_kid_motion_and_facing;
        actor->creature.species = MONSTER_KID;
        register_node(node, project_sprite_chain);

        position = node->position;
        position->z.w.i = spawn_height;
        body = actor;
        sprite = node->sprite;
        sprite->frameTable = kid_direction_frames;
        sprite->tile_x = tile_x;
        sprite->tile_y = tile_y;

        if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) == MONSTER_SPAWN_FAMILIAR) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) >= MONSTER_SPAWN_HELPER) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if (!(actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    actor->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = kid_sleep_direction_frames;
                }
            }
        }

        init_actor_sprite_and_animation(node, position, sprite, spawn_flags);

        child_index = 0;
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = update_kid_turn;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->height_offset.w.i = HOVER_HEIGHT;
        body->tail.scratch.kid.bob_frame = 0;
        body->action_count = 1;
        body->action_state_flags |= 0x4000; /* set and cleared, nothing reads it */

        do {
            ObjectNodeHeader *child = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);

            body->action_data.nodes[child_index] = child;
            if (child != NULL) {
                BlockSpriteBody *block = NODE_BODY(child);

                block->entry_count = 1;
                for (entry_index = 0; entry_index < block->entry_count; entry_index++) {
                    SpriteFrameState *entry = &block->entries[entry_index];
                    struct SpriteBundle **bundle;

                    block->flags |= BLOCK_SPRITES_HIDDEN;
                    bundle = sprite->animation_resource;
                    entry->tpage_abr = BLEND_ADD;
                    entry->color.word = COLOR_NEUTRAL;
                    entry->animation_resource = bundle;
                    body->action_data.nodes[child_index]->update_callback = child_object_update_address;
                    SELECT_VIEW_FRAMES(entry, kid_direction_frames + 0x28, actor->creature.facing);
                    block->source_id = 1;
                    set_animation_part_draw_callback_by_id(sprite, draw_sprite_effect_quads, 1);
                    block->owner_flags = &node->flags;
                }
            }
        } while (++child_index < body->action_count);
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}
