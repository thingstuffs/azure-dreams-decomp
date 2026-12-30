#include "dungeon/effect/sprite.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/kraken.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "engine/node/registration.h"
#include "shared/monster_ids.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"
#include "engine/graphics.h"
#include "engine/node/allocation.h"
#include "engine/texture.h"
#include "dungeon/data.h"
#include "dungeon/monster/kraken_frames.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/state_ids.h"

/* Attachment ID used to draw the Kraken child sprite. */
enum KrakenAttachment {
    KRAKEN_CHILD_ATTACHMENT = 0, /* Register the child quad callback under the source ID stored in the child */
};

/* Spawn Kraken with its directional frames and a grey child sprite using frame 0 of group 39 and an adjusted
 * palette. Low bits 1 mean party member, 2 or 3 another ally. With no flags, a nonresistant Kraken has a half
 * chance of sleeping. */
ActorRecord *spawn_kraken(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 spawn_side;
    ActorRecord *spawned_actor;
    s8 saved_tile_x;
    s8 saved_tile_y;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    s32 property_flags;
    s32 roll;
    s32 state_flags;
    s32 duration_roll;
    ObjectNodeHeader *child_obj;
    SpriteFrameState *elem;
    s32 child_index;
    s32 i;

    struct SpriteBundle **animation_resource;
    u16 action_state_flags;
    u16 child_flags;
    u16 elem_flags;

    spawned_actor = 0;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, (saved_tile_x = tile_x, &scene_object_list_anchor.next));
    if (obj != 0) {
        spawned_actor = NODE_BODY(obj);
        obj->update_callback = update_actor_callbacks_movement_and_terrain;
        spawned_actor->creature.species = MONSTER_KRAKEN;
        register_node(obj, project_sprite_chain);
        actor = spawned_actor;

        position = obj->position;
        position->z.w.i = spawn_height;
        sprite = obj->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->frameTable = kraken_direction_frames;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_y;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = spawned_actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state_flags = spawned_actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    roll = generate_random_value();
                    if (roll & 1) {
                        spawned_actor->creature.state_flags |= ACTOR_ASLEEP;
                        duration_roll = generate_random_value();
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, (duration_roll & 0x3F) | 0x20);
                        sprite->frameTable = kraken_sleep_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, position, sprite, spawn_flags);

        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_actor_animation_and_dispatch;
        spawned_actor->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.parts.high = -16;
        action_state_flags = actor->action_state_flags;
        actor->tail.scratch.kraken.unk_A8 = 0;
        actor->action_count = 1;
        actor->action_state_flags = action_state_flags | 0x4000; /* set and cleared, nothing reads it */

        child_index = 0;
        do {
            child_obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            actor->action_data.nodes[child_index] = child_obj;
            if (child_obj != 0) {
                BlockSpriteBody *child;

                child = NODE_BODY(child_obj);

                child->entry_count = 1;
                i = 0;

                while (i < child->entry_count) {
                    elem = &child->entries[i];
                    child_flags = child->flags;
                    child->flags = child_flags | BLOCK_SPRITES_HIDDEN;
                    animation_resource = sprite->animation_resource;
                    elem_flags = elem->flags;
                    elem->tpage_abr = BLEND_ADD_QUARTER;
                    elem->animation_resource = animation_resource;
                    elem->flags = elem_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);

                    elem->clut = sprite->clut - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
                    elem->color.word = COLOR_BRIGHT_GRAY;
                    actor->action_data.nodes[child_index]->update_callback = advance_block_sprite_entries;

                    select_sprite_entry(elem, KRAKEN_SLEEP_CHILD_GROUP, 0);

                    i++;
                    child->source_id = KRAKEN_CHILD_ATTACHMENT;
                    set_animation_part_draw_callback_by_id(sprite, draw_sprite_effect_quads, KRAKEN_CHILD_ATTACHMENT);
                    child->owner_flags = &obj->flags;
                }
            }
            child_index++;
        } while (child_index < actor->action_count);
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
