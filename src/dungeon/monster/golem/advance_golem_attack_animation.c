#include "dungeon/monster/golem.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"

/* Initialize actor motion and transition its handler when action flags are set. */
void advance_golem_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 phase;

    phase = body->action_phase;
    if (phase != 0) {
        if (phase != 1) {
            return;
        }
    } else {
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 1U;
            sprite->flags |= SPRITE_ANIM_DONE;
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_phase = (u8) (body->action_phase + 1);
    }
    if (((sprite->frame_index == 5) && (sprite->flags & SPRITE_ANIM_STEPPED)) || (sprite->flags & SPRITE_OFFSCREEN)) {
        play_sound_if_enabled(0x803);
    }
    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        body->tail.scratch.golem.action.parts.effect_state = 1;
        actor->flags14 = (s32) (actor->flags14 | 0x40000000);
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        body->unk_8C.handler = update_golem_actor_behavior;
        g_dungeon_status.active_actor = 0;
    }
}
