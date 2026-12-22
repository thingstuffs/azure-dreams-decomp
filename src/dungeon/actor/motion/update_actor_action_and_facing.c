#include "dungeon/player/actor_sprite_sources.h"
#include "shared/actor_status_ids.h"
#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/player/position.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor.h"
#include "engine/entity.h"



/* Refresh the directional sprite and advance the actor state when sprite flags are set. */
void finish_frog_status_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 tracked_addr;

    if (body->action_phase == 0) {
        apply_clamped_actor_value_delta(actor);
        body->action_phase++;
    }

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        sprite->frameTable = actor_default_frames;
        select_record_entry_and_value(
            sprite,
            actor_default_frames[
                VIEW_DIRECTION(actor->facing)],
            0);

        tracked_addr = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_addr == (u32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = tracked_addr & 0x7FFFFFFF;
        }

        if (actor->hp == 0) {
            actor->hp = 0;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            clear_slots_of_type(actor, STATUS_FROG);
            reset_actor_motion_at_sprite_tile(body, motion, sprite, actor);
            return;
        }

        body->action_timer = 8;
        body->action_callback.player_handler = update_actor_commands_and_facing;
    }
}
