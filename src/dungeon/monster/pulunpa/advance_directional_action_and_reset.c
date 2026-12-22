#include "common.h"
#include "dungeon/monster/pulunpa_frames.h"
#include "dungeon/monster/pulunpa.h"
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
#include "shared/actor_action_flags.h"



/* Advances the actor's directional animation and resets its action state on completion. */
void advance_directional_action_and_reset(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *anim, ActorRecord *actor) {
    u8 *direction_table;
    switch (action->action_phase) {
    case 0:
        if (anim->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 2;
            anim->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, anim, actor->facing, 1);
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        direction_table = pulunpa_attack_frames;
        anim->frameTable = direction_table;
        select_sprite_entry(anim,
            direction_table[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_phase++;
        return;

    case 1:
        if (anim->frame_index == 3 && (anim->flags & SPRITE_ANIM_STEPPED)) {
            play_sound_if_enabled(0x808);
        }
        if (!((anim->frame_index == 6 && (anim->flags & SPRITE_ANIM_STEPPED)) ||
              (anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            return;
        }
        resolve_attack_damage_and_effects(actor, anim, actor->facing, 1);
        action->action_phase++;
                        /* fallthrough */
    case 2:
        if (!(anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, 0x100);
        action->unk_8C.handler = pulunpa_action_resume_address;
        g_dungeon_status.active_actor = 0;
        (actor->action_flags) &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        advance_status_timers(actor);
        return;
    }
}
