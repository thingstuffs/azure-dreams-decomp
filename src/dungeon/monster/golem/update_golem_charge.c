#include "dungeon/monster/golem.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "shared/actor_property_flags.h"

/* ActorRecord.action_phase of the charge. */
enum GolemChargePhase {
    GOLEM_CHARGE_BEGIN = 0, /* stop; off screen skip the frames */
    GOLEM_CHARGE_PLAY = 1, /* play the frames to the end, then keep the charge and give control back */
};

/* Golem gathers its charge. At the end effect_state is 1, and the next special action is the charged punch. */
void update_golem_charge(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 phase;

    phase = body->action_phase;
    if (phase != GOLEM_CHARGE_BEGIN) {
        if (phase != GOLEM_CHARGE_PLAY) {
            return;
        }
    } else {
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = GOLEM_CHARGE_PLAY;
            sprite->flags |= SPRITE_ANIM_DONE;
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_phase++;
    }
    if (((sprite->frame_index == 5) && (sprite->flags & SPRITE_ANIM_STEPPED)) || (sprite->flags & SPRITE_OFFSCREEN)) {
        play_sound_if_enabled(0x803);
    }
    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        body->tail.scratch.golem.action.parts.effect_state = 1;
        actor->creature.property_flags |= ACTOR_CHARGED;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        body->action_callback.handler = update_golem_actor_behavior;
        g_dungeon_status.active_actor = 0;
    }
}
