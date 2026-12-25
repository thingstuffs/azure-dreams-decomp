#include "shared/entity.h"
#include "dungeon/monster/spawn_slots.h"
#include "engine/node.h"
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
#include "dungeon/actor/status.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/stealth.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/blume.h"

/* Spawn this overlay's effect object: allocate it, fill its two parts from the attributes and arm its handlers. */
/* Creates Stealth with frames at stealth_slot_a_direction_frames; a random display variant changes sprite flags and unlinks the
 * node. */
ActorRecord *spawn_stealth_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 kind;
    s32 variant;
    void *obj_alt;
    SpriteFrameState *part_b;
    ObjectPosition *part_a;
    ActorRecord *work_copy;
    ObjectNodeHeader *object;
    ActorRecord *work;

    work = NULL;
    variant = 1;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        work = NODE_BODY(object);
        object->update_callback = &update_entity_callbacks_and_floor;
        work->species = MONSTER_STEALTH;
        register_node(object, project_sprite_chain);
        part_a = object->position;
        part_a->z.w.i = spawn_height;
        part_b = object->sprite;
        part_b->tile_y = tile_y;
        work_copy = work;
        part_b->frameTable = stealth_slot_a_direction_frames;
        kind = spawn_flags & 3;
        part_b->tile_x = tile_x;
        if (kind == 1) {
            work->flags14 |= ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER;
            work->flags1C = (work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER));
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~3) == 0) {
            if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    work->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    part_b->frameTable = stealth_slot_a_sleep_direction_frames;
                }
            }
            variant = generate_random_value() & 3;
        }
        initialize_actor_sprite_and_animation(object, part_a, part_b, spawn_flags);
        work_copy->action_id = ACTOR_STATE_NONE;
        work_copy->route_room = -1;
        work_copy->action_callback.handler = dispatch_monster_actions_with_special;
        work_copy->action_data.halves.low = -1;
        if (variant != 0) {
            work_copy->action_data.halves.high = 0;
        } else {
            obj_alt = NODE_HEADER(work_copy);
            work_copy->action_data.halves.high = 1;
            part_b->tpage_abr = BLEND_ADD_QUARTER;
            part_b->flags = part_b->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            part_b->clut -= CLUT_ROWS(2);
            unlink_node(obj_alt);
            retire_tracked_effect_by_id(obj_alt);
        }
        try_move_actor_to_valid_position(work_copy, part_a, part_b, work);
    }
    return work;
}
