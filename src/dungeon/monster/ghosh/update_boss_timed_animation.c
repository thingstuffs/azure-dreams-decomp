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



/* Updates a timed animation offset and restores the actor's directional animation. */
void update_boss_timed_animation(ActorRecord *actor, ObjectPosition *transform, SpriteFrameState *animation, ActorRecord *motion)
{
    s32 timer;
    s16 next_timer;
    s32 state;
    u8 *anim_table;

    state = actor->action_phase;
    switch (state) {
    case 0:
        anim_table = ghosh_frame_bank + 0x4A7C;
        if (animation->frameTable != anim_table) {
            (animation->frameTable) = anim_table;
            select_sprite_entry(
                animation,
                *(VIEW_DIRECTION(motion->facing) + anim_table),
                0);
        }
        actor->action_state_flags |= 8;
        motion->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        actor->unk_9E = 5;
        actor->unk_A4.value = 0;
        actor->action_phase++;
    /* fallthrough */
    case 1:
        timer = actor->unk_9E;
        actor->height_offset.value -= actor->unk_A4.value;
        if (timer != 0) {
            actor->unk_A4.value = -rsin(timer * 0x199) << 10;
        }

        actor->height_offset.value += actor->unk_A4.value;
        next_timer = actor->unk_9E - 1;
        actor->unk_9E = next_timer;
        if (next_timer < 0) {
            actor->height_offset.value = 0;
            actor->action_state_flags &= 0xFFF7;
            motion->flags1C |= ACTOR_GROUNDED;
            actor->action_phase++;
        }
    /* fallthrough */
    case 2:
        if (!(motion->flags1C & ACTOR_GROUNDED)) {
            return;
        }
        actor->action_state_flags &= 0xFFF7;
        transform->velocity_z.v = 0;
        transform->velocity_y.v = 0;
        transform->velocity_x.v = 0;
        set_record_integer_tile_center(transform, animation->tile_x, animation->tile_y);
        actor->action_phase++;
        return;
    case 3:
        if (animation->frameTable != ghosh_frame_set_8 - 0x50) {
            (animation->frameTable) = ghosh_frame_set_8 - 0x50;
            select_sprite_entry(
                animation,
                (ghosh_frame_set_8 - 0x50)[VIEW_DIRECTION(motion->facing)],
                0);
        }
    }
}
