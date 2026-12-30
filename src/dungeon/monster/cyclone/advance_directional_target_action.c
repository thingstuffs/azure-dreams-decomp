#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/monster/cyclone.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"

struct SpriteFrameState;

/* Runs Cyclone's directed effect: creates it at the animation's cue, then spends 4 MP and returns to dispatch. Off
 * screen no effect is created. */
void update_cyclone_appetite_change_missed(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor) {
    u16 sprite_flags;

    switch (body->action_phase) {
    case CYCLONE_EFFECT_CREATE:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            sprite->flags = sprite_flags | SPRITE_ANIM_DONE;
            body->action_phase = CYCLONE_EFFECT_FINISH;
            return;
        }
        if (!(sprite->frame_index == 1 && (sprite_flags & SPRITE_ANIM_STEPPED)) &&
            (sprite_flags & SPRITE_ANIM_DONE) == 0) {
            break;
        }
        create_directional_target_object(body, position, sprite);
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            show_entity_message(1, actor);
        } else if (actor->creature.target->creature.property_flags & ACTOR_PARTY_MEMBER) {
            show_entity_message(0, actor);
        }
        play_sound_if_enabled(AUDIO_MONSTER_ABILITY);
        body->action_timer = 32;
        body->action_phase++;
        break;

    case CYCLONE_EFFECT_WAIT:
        body->action_timer--;
        if (body->action_timer != 0) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }
        body->action_timer = 4;
        body->action_phase++;
        break;

    case CYCLONE_EFFECT_FINISH:
        body->action_timer--;
        if (body->action_timer != 0) {
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        spend_actor_mp(actor, MP_POINTS(4));
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_callback.handler = update_cyclone_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;
    }

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        SELECT_VIEW_FRAMES(sprite, cyclone_move_direction_frames, actor->creature.facing);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
    }
}
