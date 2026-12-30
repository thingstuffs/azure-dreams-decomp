#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/golem_frames.h"
#include "common.h"
#include "dungeon/monster/golem.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the charged punch. */
enum GolemChargedPunchPhase {
    GOLEM_CHARGED_PUNCH_WAIT = 0, /* wait for the ticks */
    GOLEM_CHARGED_PUNCH_PUNCH = 1, /* at frame 2 play the sound and create the line effect, which hits a target if
                                    * there is one; off screen hit any target at once and go to FINISH */
    GOLEM_CHARGED_PUNCH_PLAY = 2, /* wait for the end of the frames */
    GOLEM_CHARGED_PUNCH_HOLD = 3, /* hold until the line effect lets the frames run on to their end, then spend MP, give control back */
    GOLEM_CHARGED_PUNCH_FINISH = 4, /* the same end for a punch off screen */
};

void update_golem_charged_punch(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    u8 state;
    u16 punch_sprite_flags;
    u16 sprite_flags;
    s16 timer;

    state = body->action_phase;
    switch (state) {

    case GOLEM_CHARGED_PUNCH_WAIT:
        timer = body->action_timer - 1;
        body->action_timer = timer;
        if (timer > 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, golem_charged_punch_direction_frames, actor->creature.facing);
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        body->action_phase++;
        return;

    case GOLEM_CHARGED_PUNCH_PUNCH:
        punch_sprite_flags = sprite->flags;
        if (punch_sprite_flags & SPRITE_OFFSCREEN) {
            body->action_phase = GOLEM_CHARGED_PUNCH_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            if (body->tail.scratch.golem.charge_state != GOLEM_PUNCH_TARGET_LOCKED) {
                return;
            }
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        if (sprite->frame_index != 2) {
            return;
        }
        if (!(punch_sprite_flags & SPRITE_ANIM_STEPPED)) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        body->tail.scratch.golem.child = create_golem_punch_line_effect(body, position, sprite);
        body->action_phase++;
        return;

    case GOLEM_CHARGED_PUNCH_PLAY:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, golem_charged_punch_hold_direction_frames, actor->creature.facing);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;

    case GOLEM_CHARGED_PUNCH_HOLD:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            SELECT_VIEW_FRAMES(sprite, golem_charged_punch_hold_direction_frames, actor->creature.facing);
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        if (!(sprite_flags & SPRITE_ANIM_DONE)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, golem_direction_frames, actor->creature.facing);
        body->tail.scratch.golem.charge_state = GOLEM_PUNCH_UNCHARGED;
        actor->creature.property_flags &= ~ACTOR_CHARGED;
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(8));
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_callback.handler = update_golem_turn;
        g_dungeon_status.active_actor = NULL;
        break;

    case GOLEM_CHARGED_PUNCH_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, golem_direction_frames, actor->creature.facing);
        body->tail.scratch.golem.charge_state = GOLEM_PUNCH_UNCHARGED;
        actor->creature.property_flags &= ~ACTOR_CHARGED;
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(8));
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_callback.handler = update_golem_turn;
        g_dungeon_status.active_actor = NULL;
        break;
    default:
        return;
    }
}
