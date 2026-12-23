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

/* Tyrant hops twice on its tile. Then bit 0x8000 of action_state_flags is set, with which it takes any actor for a
 * target, its own side too, and a status of 8 to 15 turns starts. */
void update_tyrant_go_wild(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *part_b, ActorRecord *actor) {
    s32 value;
    u16 flags;
    s32 state;
    s32 accum;
    s32 timer;

    state = body->action_phase;
    body->action_timer--;
    switch (state) {
    case 0:
    case 4:
        play_sound_if_enabled(0x51C);
        flags = part_b->flags;
        if (flags & SPRITE_OFFSCREEN) {
            body->action_phase = 7;
            return;
        }
        if (!(flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        part_b->frameTable = tyrant_hop_start_direction_frames;
        select_sprite_entry(part_b, (tyrant_hop_start_direction_frames)[VIEW_DIRECTION(actor->facing)], 0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        motion->velocity_z.v = -0x100000;
        actor->flags1C &= ~ACTOR_GROUNDED;
        body->action_work.height = 0;
        body->action_timer = 10;
        body->action_phase++;
        return;
    case 1:
    case 5:
        accum = body->height_offset.value;
        value = body->action_work.height;
        timer = body->action_timer;
        body->height_offset.value = accum - value;
        if (timer != 0) {
            accum = value;
            value = motion->velocity_z.v;
            body->action_work.height = accum + value;
            motion->velocity_z.v += 0x30000;
        }
        accum = body->height_offset.value;
        value = body->action_work.height;
        timer = body->action_timer;
        body->height_offset.value = accum + value;
        if (timer > 0) {
            return;
        }
        body->height_offset.value = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->flags1C |= ACTOR_GROUNDED;
        body->action_phase++;
        return;
    case 2:
    case 6:
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, part_b->tile_x, part_b->tile_y);
        part_b->frameTable = tyrant_landing_direction_frames;
        select_sprite_entry(part_b, tyrant_landing_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        body->action_phase++;
        return;
    case 3:
        if (!(part_b->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        part_b->frameTable = tyrant_frame_set_1;
        select_sprite_entry(part_b, tyrant_frame_set_1[VIEW_DIRECTION(actor->facing)], 0);
        body->action_phase++;
        return;
    case 7:
        if (!(part_b->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        part_b->frameTable = tyrant_direction_frames;
        select_sprite_entry(part_b, tyrant_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        advance_status_timers(actor);
        actor->pending_turn_updates = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_callback.handler = tyrant_action_resume_address;
        body->action_state_flags |= 0x8000;
        body->tail.scratch.tyrant.duration = (generate_random_value() & 7) + 8;
        set_or_clear_actor_status_slot(actor, 0x1A, body->tail.scratch.tyrant.duration);
        return;
    default:
        return;
    }
}
