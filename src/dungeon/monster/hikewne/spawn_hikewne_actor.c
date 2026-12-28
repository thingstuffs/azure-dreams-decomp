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
ActorRecord *spawn_hikewne(s16 mask, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    s32 flags14;
    s32 flags1c;
    ObjectNodeHeader *object;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    void *handler;
    ActorRecord *actor;
    ActorRecord *actor2;

    actor = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        actor = NODE_BODY(object);
        object->update_callback = update_entity_movement_and_ground;
        actor->creature.species = MONSTER_HIKEWNE;
        register_node(object, project_sprite_chain);

        part_a = object->position;
        handler = hikewne_direction_frames;
        part_a->z.w.i = spawn_height;
        part_b = object->sprite;
        kind = mask & MONSTER_SPAWN_SIDE_MASK;
        part_b->tile_y = tile_y;
        actor2 = actor;
        part_b->frameTable = handler;
        part_b->tile_x = tile_x;
        actor->action_count = 0;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            flags14 = actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            flags1c = actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            actor->creature.property_flags = flags14;
            actor->creature.state_flags = flags1c;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            flags14 = actor->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            flags1c = actor->creature.state_flags | ACTOR_PLAYER_SIDE;
            actor->creature.property_flags = flags14;
            actor->creature.state_flags = flags1c;
        } else if ((mask & ~MONSTER_SPAWN_SIDE_MASK) == 0 && !(actor->creature.property_flags & ACTOR_RESIST_SLEEP) && (generate_random_value() & 1)) {
            set_or_clear_actor_status_slot(actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
            part_b->frameTable = hikewne_sleep_direction_frames;
        }

        initialize_actor_sprite_and_animation(object, part_a, part_b, mask);
        actor2->action_id = ACTOR_STATE_NONE;
        actor2->route_room = -1;
        actor2->action_callback.handler = update_hikewne_actor_behavior;
        actor->creature.state_flags |= ACTOR_HOVERING;
        actor2->height_offset.parts.high = HOVER_HEIGHT;
        part_b->tpage_abr = BLEND_ADD;
        part_b->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        try_move_actor_to_valid_position(actor2, part_a, part_b, actor);
    }
    return actor;
}
