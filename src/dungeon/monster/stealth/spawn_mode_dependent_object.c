#include "dungeon/monster/stealth_frames.h"
#include "shared/entity.h"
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
#include "dungeon/monster/stealth.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"

/* Creates Stealth with frames at stealth_direction_frames. With no flag set, one in four starts semi-transparent with
 * another palette, its node unlinked. */
ActorRecord *spawn_stealth(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    s32 mode;
    ObjectNodeHeader *object_base;
    SpriteFrameState *part1;
    ObjectPosition *part0;
    ActorRecord *actor;
    ObjectNodeHeader *object;
    ActorRecord *result;

    result = 0;
    mode = 1;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        result = NODE_BODY(object);
        object->update_callback = update_entity_callbacks_and_floor;
        result->creature.species = MONSTER_STEALTH;
        register_node(object, project_sprite_chain);
        part0 = object->position;
        part0->z.w.i = spawn_height;
        part1 = object->sprite;
        part1->tile_y = tile_y;
        actor = result;
        part1->frameTable = stealth_direction_frames;
        kind = flags & MONSTER_SPAWN_SIDE_MASK;
        part1->tile_x = tile_x;
        if (kind == MONSTER_SPAWN_FAMILIAR) {
            result->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            result->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            result->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            result->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if (!(result->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    result->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(result, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    part1->frameTable = stealth_sleep_direction_frames;
                }
            }
            mode = generate_random_value() & 3;
        }
        initialize_actor_sprite_and_animation(object, part0, part1, flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_monster_actions_with_special;
        actor->action_data.halves.low = -1;
        if (mode != 0) {
            actor->action_data.halves.high = 0;
        } else {
            object_base = NODE_HEADER(actor);
            actor->action_data.halves.high = 1;
            part1->tpage_abr = BLEND_ADD_QUARTER;
            part1->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            part1->clut -= CLUT_ROWS(2);
            unlink_node(object_base);
            retire_first_tracked_effect_by_owner(object_base);
        }
        try_move_actor_to_valid_position(actor, part0, part1, result);
    }

    return result;
}
