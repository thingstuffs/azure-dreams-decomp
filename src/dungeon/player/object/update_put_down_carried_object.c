#include "dungeon/player/saved_held_item_data.h"
#include "engine/graphics.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "common.h"
#include "dungeon/player/object/data.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/player/held_item_kind_data.h"
#include "shared/actor_status_flags.h"
#include "shared/direction.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of PLAYER_STATE_PUT_DOWN. */
enum PlayerPutDownPhase {
    PLAYER_PUT_DOWN_RELEASE = 0, /* wait for the frame that lets the object go */
    PLAYER_PUT_DOWN_FINISH = 1, /* wait for the end of the frames, then end the turn */
    PLAYER_PUT_DOWN_DONE = 2, /* nothing */
};

/* Runs the player's put-down: releases the carried object at the animation's cue, then gives control back when the
 * animation ends. */
void update_put_down_carried_object(PlayerRecord *action, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    u16 tile_flags;
    s32 sound_id;
    s32 state;
    s32 held_item_word;
    ActorRecord *target;
    ActorRecord *carried_object;

    state = action->actor.action_phase;
    if (state != PLAYER_PUT_DOWN_FINISH) {
        if (state >= PLAYER_PUT_DOWN_DONE) {
            return;
        }
        if (state == PLAYER_PUT_DOWN_RELEASE) {
            if (find_first_sprite_attachment_by_id(sprite->source, 0) == NULL) {
                target = action->carried_or_pushed_object;
                player_put_down_target = target;
                /* The carried kind byte is -1 on a dropped-item body: read it signed. */
                if ((s8)target->creature.species <= 0) {
                    player_put_down_target = NULL;
                }
                carried_object = action->carried_or_pushed_object;
                carried_object->creature.state_flags &= ~ACTOR_LIFTED;
                actor->creature.state_flags &= ~ACTOR_CARRYING;
                get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y,
                                                    FACING_DIRECTION(actor->creature.facing), &tile_flags);
                sound_id = AUDIO_PUT_DOWN;
                if (tile_flags & TILE_HOVER_ONLY) {
                    sound_id = AUDIO_SPLASH;
                }
                play_sound_if_enabled(sound_id);
                held_item_word = (*(s32 *)&held_item_record);
                CLEAR_ITEM_ENTRY(&held_item_record);
                *(s32 *)&saved_held_item = held_item_word;
                action->actor.action_phase++;
            }
        }
    } else {
        if (sprite->flags & SPRITE_ANIM_DONE) {
            action->actor.action_phase = PLAYER_PUT_DOWN_DONE;
            g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            if (player_put_down_target != NULL) {
                player_put_down_target->creature.pending_turn_updates = 0;
            }
            action->actor.action_callback.player_handler = handle_player_input;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
    }
}
