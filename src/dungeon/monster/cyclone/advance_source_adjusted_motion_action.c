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

struct SpriteFrameState;

/* Advance the timed object state sequence and update its direction from flags. */
void advance_source_adjusted_motion_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 state;
    u16 delay;
    u16 object_flags;
    s32 actor_selector;

    state = body->action_phase;
    actor_selector = 1;
    switch (state) {
    case 0:
        object_flags = sprite->flags;
        if (object_flags & SPRITE_OFFSCREEN) {
            sprite->flags = object_flags | SPRITE_ANIM_DONE;
            body->action_phase = 2;
            return;
        }
        if (sprite->frame_index != actor_selector) {
            if ((object_flags & SPRITE_ANIM_DONE) == 0) {
                break;
            }
        } else if ((object_flags & SPRITE_ANIM_STEPPED) == 0) {
            if ((object_flags & SPRITE_ANIM_DONE) == 0) {
                break;
            }
        }
        create_source_adjusted_motion_object(body, position, sprite);
        actor_selector = 1;
        if ((actor->flags14 & ACTOR_PARTY_MEMBER) || (actor_selector = 0, (actor->target->flags14 & ACTOR_PARTY_MEMBER) != 0)) {
            show_entity_message(actor_selector, actor);
        }
        play_sound_if_enabled(0x80D);
        delay = 0x20;
        body->action_timer = delay; body->action_phase++;
        break;
    case 1:
        body->action_timer--;
        if (body->action_timer != 0) {
            /* BUG: `|` where `&` was meant, so the test is always false and the flag is never
             * consulted. Retail compiles it as written. */
            if ((sprite->flags | SPRITE_OFFSCREEN) == 0) {
                break;
            }
        }
        delay = 4;
        body->action_timer = delay; body->action_phase++;
        break;
    case 2:
        body->action_timer--;
        if (body->action_timer != 0 && (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(4));
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_callback.handler = dispatch_cyclone_actions;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        sprite->frameTable = cyclone_move_direction_frames;
        select_sprite_entry(sprite, cyclone_move_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
    }

}
