#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/monster/ifrit.h"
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
#include "dungeon/actor/state_ids.h"


/* Advance the actor animation action and restore actor state when it finishes. */
void advance_ifrit_attack_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 state;

    state = body->action_phase;
    body->action_timer--;
    switch (state) {
    case ACTOR_LONG_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_LONG_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        sprite->frameTable = ifrit_attack_direction_frames;
        select_sprite_entry(sprite,
            ifrit_attack_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_phase++;
        return;

    case ACTOR_LONG_ATTACK_STRIKE:
        if (((sprite->frame_index == 4) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(0x814);
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            body->action_phase = ACTOR_LONG_ATTACK_FINISH;
        }
        return;

    case ACTOR_LONG_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, 0x100);
            body->action_callback.address = ifrit_action_resume_address;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            if (actor->pending_turn_updates == 0) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        return;
    }
}
