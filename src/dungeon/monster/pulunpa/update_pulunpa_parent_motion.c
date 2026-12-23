#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"

#include "dungeon/actor/motion.h"

#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa_frame_set_3.h"
#include "shared/actor_status_flags.h"

/* Updates object state or selects a source table entry from the target direction. */
/* Updates Pulunpa's parent-relative motion and floor traps, then restores the idle frames for its normal
 * or alternate form. */
void update_pulunpa_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    void *state_table;

    if (update_actor_transform_from_parent(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            if (body->action_data.bytes[3] != 0) {
                body->action_callback.handler = pulunpa_variant_action_address;
            } else {
                body->action_callback.handler = pulunpa_action_resume_address;
            }
        }
        return;
    }

    state_table = sprite->frameTable;
    if (state_table == pulunpa_direction_frames) {
        if (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) {
            return;
        }
        sprite->frameTable = pulunpa_move_direction_frames;
        select_sprite_entry(sprite, pulunpa_move_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
    } else if (state_table == pulunpa_frame_set_3) {
        if (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) {
            return;
        }
        sprite->frameTable = pulunpa_alternate_move_direction_frames;
        select_sprite_entry(sprite, pulunpa_alternate_move_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
    } else {
        return;
    }

}

