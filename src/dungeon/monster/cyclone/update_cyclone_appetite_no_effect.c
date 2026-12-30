#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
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

/* Play Cyclone's appetite spell without changing a target's status. Send the bobbing effect ahead if on screen, then
 * spend 4 MP and resume action selection. */
void update_cyclone_appetite_no_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor) {
    s32 state;
    u16 delay;
    u16 sprite_flags;
    s32 alternate_message;

    state = body->action_phase;
    switch (state) {
    case CYCLONE_EFFECT_CREATE:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            sprite->flags = sprite_flags | SPRITE_ANIM_DONE;
            body->action_phase = CYCLONE_EFFECT_FINISH;
            return;
        }
        if ((sprite->frame_index != 1 || !(sprite_flags & SPRITE_ANIM_STEPPED)) &&
            !(sprite_flags & SPRITE_ANIM_DONE)) {
            break;
        }
        create_cyclone_travel_effect(body, position, sprite);
        alternate_message = 1;
        if ((actor->creature.property_flags & ACTOR_PARTY_MEMBER) ||
            (alternate_message = 0, (actor->creature.target->creature.property_flags & ACTOR_PARTY_MEMBER) != 0)) {
            show_entity_message(alternate_message, actor);
        }
        play_sound_if_enabled(AUDIO_MONSTER_ABILITY);
        delay = 32;
        body->action_timer = delay;
        body->action_phase++;
        break;
    case CYCLONE_EFFECT_WAIT:
        body->action_timer--;
        if (body->action_timer != 0) {
            /* BUG: `|` where `&` was meant, so the test is always false and the flag is never
             * consulted. Retail compiles it as written. */
            if ((sprite->flags | SPRITE_OFFSCREEN) == 0) {
                break;
            }
        }
        delay = 4;
        body->action_timer = delay;
        body->action_phase++;
        break;
    case CYCLONE_EFFECT_FINISH:
        body->action_timer--;
        if (body->action_timer != 0 && (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(4));
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_callback.handler = update_cyclone_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        SELECT_VIEW_FRAMES(sprite, cyclone_move_direction_frames, actor->creature.facing);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
    }
}
