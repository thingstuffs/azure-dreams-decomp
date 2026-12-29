#include "dungeon/actor.h"
#include "dungeon/monster/hikewne_frames.h"
#include "shared/entity.h"
#include "dungeon/monster/hikewne.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state_ids.h"






/* Creates a Hikewne actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_hikewne(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 spawn_side;
    s32 property_flags;
    s32 state_flags;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    u8 *direction_frames;
    ActorRecord *actor;
    ActorRecord *actor_alias;

    actor = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        actor = NODE_BODY(object);
        object->update_callback = update_entity_movement_and_ground;
        actor->creature.species = MONSTER_HIKEWNE;
        register_node(object, project_sprite_chain);

        position = object->position;
        direction_frames = hikewne_direction_frames;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = tile_y;
        actor_alias = actor;
        sprite->frameTable = direction_frames;
        sprite->tile_x = tile_x;
        actor->action_count = 0;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state_flags = actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            actor->creature.property_flags = property_flags;
            actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            property_flags = actor->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            state_flags = actor->creature.state_flags | ACTOR_PLAYER_SIDE;
            actor->creature.property_flags = property_flags;
            actor->creature.state_flags = state_flags;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0 && !(actor->creature.property_flags & ACTOR_RESIST_SLEEP) && (generate_random_value() & 1)) {
            set_or_clear_actor_status_slot(actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
            sprite->frameTable = hikewne_sleep_direction_frames;
        }

        initialize_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor_alias->action_id = ACTOR_STATE_NONE;
        actor_alias->route_room = ROUTE_ROOM_NONE;
        actor_alias->action_callback.handler = update_hikewne_actor_behavior;
        actor->creature.state_flags |= ACTOR_HOVERING;
        actor_alias->height_offset.parts.high = HOVER_HEIGHT;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        try_move_actor_to_valid_position(actor_alias, position, sprite, actor);
    }
    return actor;
}
