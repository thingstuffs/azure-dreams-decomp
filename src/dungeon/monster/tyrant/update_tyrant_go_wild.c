#include "shared/actor_status_ids.h"
#include "engine/graphics.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"

#include "dungeon/monster/tyrant_frames.h"
#include "dungeon/monster/tyrant/actions.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the two jumps with which Tyrant goes wild. */
enum TyrantGoWildPhase {
    TYRANT_GO_WILD_FIRST_START = 0, /* play the sound, wait for the end of the frames; off screen go to FINISH */
    TYRANT_GO_WILD_FIRST_JUMP = 1, /* jump on the spot */
    TYRANT_GO_WILD_FIRST_LAND = 2, /* set the landing frames */
    TYRANT_GO_WILD_PAUSE = 3, /* wait for their end */
    TYRANT_GO_WILD_SECOND_START = 4, /* play the sound, wait for the end of the frames; off screen go to FINISH */
    TYRANT_GO_WILD_SECOND_JUMP = 5, /* jump on the spot */
    TYRANT_GO_WILD_SECOND_LAND = 6, /* set the landing frames */
    TYRANT_GO_WILD_FINISH = 7, /* wait for their end, set status 0x1A for 8 to 15 turns, then give control back */
};

/* Tyrant hops twice before going wild, skipping any remaining hops if off screen at takeoff. It can attack either side, and
 * STATUS_GO_WILD starts for 8 to 15 turns. */
void update_tyrant_go_wild(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    enum { ANIMATION_STOP_FLAGS = SPRITE_ANIM_DONE | SPRITE_OFFSCREEN };
    s32 state;
    s32 timer;

    state = body->action_phase;
    body->action_timer--;
    switch (state) {
    case TYRANT_GO_WILD_FIRST_START:
    case TYRANT_GO_WILD_SECOND_START:
        play_sound_if_enabled(AUDIO_ITEM_DROP);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = TYRANT_GO_WILD_FINISH;
            return;
        }
        if (!(sprite->flags & ANIMATION_STOP_FLAGS)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, tyrant_hop_start_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_z.v = WORLD_UNITS(-16);
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_work.height = 0;
        body->action_timer = 10;
        body->action_phase++;
        return;
    case TYRANT_GO_WILD_FIRST_JUMP:
    case TYRANT_GO_WILD_SECOND_JUMP:
        timer = body->action_timer;
        body->height_offset.v -= body->action_work.height;
        if (timer != 0) {
            body->action_work.height += position->velocity_z.v;
            position->velocity_z.v += WORLD_UNITS(3);
        }
        timer = body->action_timer;
        body->height_offset.v += body->action_work.height;
        if (timer > 0) {
            return;
        }
        body->height_offset.v = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_phase++;
        return;
    case TYRANT_GO_WILD_FIRST_LAND:
    case TYRANT_GO_WILD_SECOND_LAND:
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        SELECT_VIEW_FRAMES(sprite, tyrant_landing_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case TYRANT_GO_WILD_PAUSE:
        if (!(sprite->flags & ANIMATION_STOP_FLAGS)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, tyrant_go_wild_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case TYRANT_GO_WILD_FINISH:
        if (!(sprite->flags & ANIMATION_STOP_FLAGS)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, tyrant_direction_frames, actor->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_callback.handler = update_tyrant_turn;
        body->action_state_flags |= TYRANT_WILD;
        body->tail.scratch.tyrant.duration = (generate_random_value() & 7) + 8;
        set_or_clear_actor_status_slot(actor, STATUS_GO_WILD, body->tail.scratch.tyrant.duration);
        return;
    default:
        return;
    }
}
