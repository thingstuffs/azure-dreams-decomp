#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/ghosh.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"



/* Updates a timed animation offset and restores the actor's directional animation. */
void update_boss_timed_animation(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *animation, ActorRecord *actor)
{
    s32 timer;
    u8 *anim_table;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        anim_table = ghosh_frame_bank + 0x4A7C;
        if (animation->frameTable != anim_table) {
            animation->frameTable = anim_table;
            select_sprite_entry(
                animation,
                anim_table[VIEW_DIRECTION(actor->facing)],
                0);
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->flags1C &= ~ACTOR_GROUNDED;
        body->action_count = 5;
        body->action_data.height = 0;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        timer = body->action_count;
        body->height_offset.value -= body->action_data.height;
        if (timer != 0) {
            body->action_data.height = -rsin(timer * 0x199) << 10;
        }

        body->height_offset.value += body->action_data.height;
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (!(actor->flags1C & ACTOR_GROUNDED)) {
            return;
        }
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, animation->tile_x, animation->tile_y);
        body->action_phase++;
        return;
    case ACTOR_HOP_RECOVER:
        if (animation->frameTable != ghosh_frame_set_8 - 0x50) {
            animation->frameTable = ghosh_frame_set_8 - 0x50;
            select_sprite_entry(
                animation,
                (ghosh_frame_set_8 - 0x50)[VIEW_DIRECTION(actor->facing)],
                0);
        }
    }
}
