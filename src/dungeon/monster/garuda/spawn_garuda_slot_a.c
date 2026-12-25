#include "shared/entity.h"
#include "dungeon/monster/spawn_slots.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"

#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/actor/state_ids.h"

typedef struct ActionState ActionState;
typedef struct ActorSprite ActorSprite;
typedef struct CreatureState CreatureState;


/* Spawn this overlay's effect object: allocate it, fill its two parts from the attributes and arm its handlers. */
/* Creates Garuda with default frames at garuda_slot_a_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_garuda_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 kind;
    s32 left;
    ActorRecord *work = NULL;
    ActorRecord *actor;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    s8 saved_tile_x;
    s8 saved_tile_y;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != NULL) {
        actor = NODE_BODY(obj);
        work = actor;
        obj->update_callback = &update_garuda_actor;
        work->species = MONSTER_GARUDA;
        register_node(obj, project_sprite_chain);
        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = spawn_flags & 3;
        part_b->tile_y = saved_tile_y;
        part_b->frameTable = garuda_slot_a_direction_frames;
        part_b->tile_x = saved_tile_x;
        if (kind == 1) {
            work->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            work->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            if ((spawn_flags & ~3) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    left = generate_random_value();
                    if (left & 1) {
                        work->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = garuda_slot_a_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = &update_creature_animation_and_action;
        work->flags1C |= ACTOR_HOVERING;
        actor->height_offset.parts.high = -0x18;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
