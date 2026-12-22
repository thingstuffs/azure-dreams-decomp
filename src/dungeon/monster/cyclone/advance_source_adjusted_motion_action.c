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

struct SpriteFrameState;

/* Advance the timed object state sequence and update its direction from flags. */
void advance_source_adjusted_motion_action(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *object, ActorRecord *actor) {
    s32 state;
    s32 old_state;
    u16 ticks_left;
    u16 delay;
    u16 object_flags;
    s32 actor_selector;

    state = controller->action_phase;
    actor_selector = 1;
    switch (state) {
    case 0:
        object_flags = object->flags;
        if (object_flags & SPRITE_OFFSCREEN) {
            object->flags = (u16) (object_flags | SPRITE_ANIM_DONE);
            controller->action_phase = 2;
            return;
        }
        if (object->frame_index != actor_selector) {
            if ((object_flags & SPRITE_ANIM_DONE) == 0) {
                break;
            }
        } else if ((object_flags & SPRITE_ANIM_STEPPED) == 0) {
            if ((object_flags & SPRITE_ANIM_DONE) == 0) {
                break;
            }
        }
        create_source_adjusted_motion_object(controller, context, object);
        actor_selector = 1;
        if ((actor->flags14 & 0x4000) || (actor_selector = 0, (actor->target->flags14 & 0x4000) != 0)) {
            show_entity_message(actor_selector, actor);
        }
        play_sound_if_enabled(0x80D);
        old_state = controller->action_phase;
        delay = 0x20;
        controller->action_timer = delay;
        controller->action_phase = old_state + 1;
        break;
    case 1:
        ticks_left = controller->action_timer - 1;
        controller->action_timer = ticks_left;
        if ((ticks_left << 0x10) != 0) {
            /* BUG: `|` where `&` was meant, so the test is always false and the flag is never
             * consulted. Retail compiles it as written. */
            if ((object->flags | SPRITE_OFFSCREEN) == 0) {
                break;
            }
        }
        old_state = controller->action_phase;
        delay = 4;
        controller->action_timer = delay;
        controller->action_phase = old_state + 1;
        break;
    case 2:
        ticks_left = controller->action_timer - 1;
        controller->action_timer = ticks_left;
        if ((ticks_left << 0x10) != 0 && (object->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        spend_actor_mp(actor, 0x400);
        set_record_integer_tile_center(context, object->tile_x, object->tile_y);
        controller->unk_8C.handler = dispatch_cyclone_actions;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }

    if (object->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        object->frameTable = cyclone_move_direction_frames;
        select_sprite_entry(object, cyclone_move_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        controller->action_state_flags &= 0xFFF7;
    }

    return;
}
