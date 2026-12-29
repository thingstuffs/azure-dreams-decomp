#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/ghosh.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"



/* Hops the actor in place along a sine arc, lands it at its tile center and restores its directional frames. */
void update_selfi_hop(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *animation, ActorRecord *actor)
{
    s32 timer;
    u8 *anim_table;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        anim_table = ghosh_frame_bank + 0x4A7C;
        if (animation->frameTable != anim_table) {
            SELECT_VIEW_FRAMES(animation, anim_table, actor->creature.facing);
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        timer = body->action_count;
        body->height_offset.value -= body->action_data.height;
        if (timer != 0) {
            body->action_data.height = -rsin(timer * (ANGLE_HALF_TURN / HOP_FRAMES)) << 10;
        }

        body->height_offset.value += body->action_data.height;
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (!(actor->creature.state_flags & ACTOR_GROUNDED)) {
            return;
        }
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, animation->tile_x, animation->tile_y);
        body->action_phase++;
        return;
    case ACTOR_HOP_RECOVER:
        if (animation->frameTable != ghosh_selfi_hop_direction_frames - 0x50) {
            SELECT_VIEW_FRAMES(animation, ghosh_selfi_hop_direction_frames - 0x50, actor->creature.facing);
        }
    }
}
