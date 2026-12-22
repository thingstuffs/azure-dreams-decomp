#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/monster/mandara.h"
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



/* Advances the actor action animation and handles completion. */
void advance_actor_action_animation_to_completion(ActorRecord *action, ObjectPosition *actor_id, SpriteFrameState *animation, ActorRecord *actor) {
    s32 state;

    state = action->action_phase;
    action->action_timer--;
    switch (state) {
    case 0:
        if (animation->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 0xFF;
            animation->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            return;
        }
        animation->frameTable = mandara_attack_direction_frames;
        select_sprite_entry(animation,
            mandara_attack_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_phase++;
        return;

    case 1:
        if (((animation->frame_index == 3) &&
             (animation->flags & SPRITE_ANIM_STEPPED)) ||
            (animation->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(0x804);
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            action->action_phase = 0xFF;
        }
        return;

    case 0xFF:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(actor_id, animation->tile_x, animation->tile_y);
            spend_actor_mp(actor, 0x100);
            action->unk_8C.handler = update_mandara_behavior;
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
