#include "common.h"
#include "shared/record_ptrs.h"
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
#include "dungeon/monster/ashra.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"


/* Advance the actor's animation state and clean up when it finishes. */
void advance_ashra_attack(ActorRecord *action, ObjectPosition *actor_id, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 state;

    state = action->action_phase;
    action->action_timer--;
    switch (state) {
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 0xFF;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        sprite->frameTable = ashra_frame_set_3;
        select_sprite_entry(sprite,
            ashra_frame_set_3[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_phase++;
        return;

    case 1:
        if (((sprite->frame_index == 6) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(0x808);
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            action->action_phase = 0xFF;
        }
        return;

    case 0xFF:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(actor_id, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, 0x100);
            action->unk_8C.handler = ashra_action_continuation_address;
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
