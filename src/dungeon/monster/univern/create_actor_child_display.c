#include "shared/entity.h"
#include "engine/node/registration.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/univern/create_actor_child_display.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/monster/death.h"
#include "dungeon/actor.h"
#include "slus/data.h"
#include "dungeon/monster/univern.h"

/* Allocates and initializes an object and its child display items. */
/* Creates Univern with frames at univern_slot_a_direction_frames and a directional child display linked to the actor's sprite
 * resources. */
void *spawn_univern_actor(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;
    s32 child_index;
    s32 entry_index;

    actor = NULL;
    node = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_univern_motion_and_facing;
        actor->species = MONSTER_UNIVERN;
        register_node(node, project_sprite_chain);

        position = node->position;
        position->z.w.i = spawn_height;
        body = actor;
        sprite = node->sprite;
        sprite->frameTable = univern_direction_frames;
        sprite->tile_x = tile_x;
        sprite->tile_y = tile_y;

        if ((flags & 3) == 1) {
            actor->flags14 |= ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER;
            actor->flags1C |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if ((flags & 3) >= 2) {
            actor->flags14 |= ACTOR_CLASS_ENABLED;
            actor->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((flags & ~3) == 0) {
            if (!(actor->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    actor->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(actor, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    sprite->frameTable = univern_alt_spawn_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(node, position, sprite, flags);

        child_index = 0;
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = dispatch_univern_actions;
        actor->flags1C |= ACTOR_HOVERING;
        body->height_offset.parts.high = -48;
        body->tail.scratch.univern.bob_frame = 0;
        body->action_count = 1;
        body->action_state_flags |= 0x4000;

        do {
            ObjectNodeHeader *child = allocate_list_node(0x112, &scene_object_list_anchor.next);

            body->action_data.child_nodes[child_index] = child;
            if (child != NULL) {
                BlockSpriteBody *block = NODE_BODY(child);

                block->entry_count = 1;
                for (entry_index = 0; entry_index < block->entry_count; entry_index++) {
                    SpriteFrameState *entry = &block->entries[entry_index];
                    struct SpriteBundle **bundle;

                    block->flags |= 0x8000;
                    bundle = sprite->animation_resource;
                    entry->tpage_abr = BLEND_ADD;
                    entry->color.word = COLOR_NEUTRAL;
                    entry->animation_resource = bundle;
                    body->action_data.child_nodes[child_index]->update_callback = child_object_update_address;
                    entry->frameTable = univern_frame_set;
                    select_sprite_entry(entry, univern_frame_set[VIEW_DIRECTION(actor->facing)], 0);
                    block->source_id = 1;
                    set_animation_child_source(sprite, draw_sprite_effect_quads, 1);
                    block->owner_flags = &node->flags;
                }
            }
        } while (++child_index < body->action_count);
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}
