#include "common.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/record_ptrs.h"
#include "dungeon/monster/killer.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"


/* Advances a timed directional animation and updates the actor when it completes. */
void advance_killer_attack_animation(ActorRecord *action_state, ObjectPosition *actor_id, SpriteFrameState *animation, ActorRecord *actor) {
    u16 ticks_left;
    u8 phase;

    phase = action_state->action_phase;
    switch (phase) {
    case 0:
        if (animation->flags & SPRITE_OFFSCREEN) {
            action_state->action_phase = 1;
            animation->flags |= SPRITE_ANIM_DONE;
            action_state->action_timer = 1;
            break;
        }
        action_state->action_timer = 7;
        animation->frameTable = killer_attack_direction_frames;
        select_sprite_entry(animation,
                      killer_attack_direction_frames[VIEW_DIRECTION(actor->facing)],
                      0);
        action_state->action_phase++;
        break;

    case 1:
        ticks_left = action_state->action_timer - 1;
        action_state->action_timer = ticks_left;
        if (((ticks_left << 16) == 0) || (animation->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            play_sound_if_enabled(0x804);
        }
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(actor_id, animation->tile_x, animation->tile_y);
            spend_actor_mp(actor, 0x100);
            action_state->unk_8C.handler = killer_action_resume_address;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            if (actor->pending_turn_updates == 0) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            } else {
                actor_update_node_cursor = NODE_HEADER(actor);
            }
        }
        break;
    }
}
