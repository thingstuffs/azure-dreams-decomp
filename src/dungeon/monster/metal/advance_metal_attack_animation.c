#include "common.h"
#include "dungeon/monster/metal.h"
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




/* Advance the timed actor animation sequence and restore actor state on completion. */
void advance_metal_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 4;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        return;

    case 1:
        if (++body->action_timer == 4 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->frameTable = metal_attack_direction_frames;
            select_sprite_entry(sprite,
                metal_attack_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 7 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;

    case 2:
        if (++body->action_timer == 2) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 8 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x808);
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;

    case 3:
        if (++body->action_timer == 2) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            body->action_phase++;
        }

    /* fallthrough */
    case 4:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x100);
            body->action_callback.address = metal_action_resume_address;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
}
