#include "engine/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/data.h"
#include "shared/pad_state.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"

/* Runs the player's sleep: breathing sounds and passed turns until the sleep status ends, then the waking frames,
 * after which control returns. */
void update_player_sleep_action(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s32 breath_sound;
    GameWork *scene = &g_game_work;

    (void)unused_position;
    switch (body->action_phase) {
    case PLAYER_SLEEP_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = &player_sleep_frames;
            set_sprite_animation_frame(sprite,
                                       (&player_sleep_frames)[NEAREST_DIRECTION(
                                           scene->view.camera_rotation.parts.viewAngle + actor->creature.facing)],
                                       0, PLAYER_SPRITE_SLOT);
            body->action_callback.player_handler = handle_sleeping_player_input;
            body->action_phase++;
        }
        break;

    case PLAYER_SLEEP_WAIT:
        if (!(body->action_timer & 0x1F)) {
            breath_sound = AUDIO_SLEEP_BREATH_2;
            if (body->action_timer & 0x20) {
                breath_sound = AUDIO_SLEEP_BREATH_1;
            }
            play_sound_if_enabled(breath_sound);
        }
        if (!(g_dungeon_status.flags & TURN_INPUT_HELD) && (body->action_work.player.input_flags & PLAYER_ON_GROUND)) {
            if ((scene->controller.held & PAD_CIRCLE) && (check_fast_turn_allowed() != 0)) {
                g_dungeon_status.flags |= TURN_FAST;
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
                sprite->frameTable = return_magic_frames;
                set_sprite_animation_frame(sprite, return_magic_frames[VIEW_DIRECTION(actor->creature.facing)],
                                           0, PLAYER_SPRITE_SLOT);
                body->action_callback.handler = NULL;
                g_dungeon_status.activity_counts.parts.pending_action_count += 1;
                body->action_phase += 1;
            } else {
                advance_party_turn_fractions(actor->creature.next_actor_header);
                advance_non_party_turn_fractions(actor->creature.next_actor_header);
                g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            }
        }
        break;

    case PLAYER_SLEEP_WAKE:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            body->action_callback.player_handler = handle_player_input;
            g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
        }
        break;
    }

    body->action_timer += 1;
}
