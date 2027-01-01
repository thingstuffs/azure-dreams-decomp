#include "dungeon/monster/golem.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the charge. */
enum GolemChargePhase {
    GOLEM_CHARGE_BEGIN = 0, /* stop; off screen skip the frames */
    GOLEM_CHARGE_PLAY = 1, /* play the frames to the end, then keep the charge and give control back */
};

/* Golem finishes with charge_state set to 1. A special action punches only while the charge lasts. */
void update_golem_charge(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case GOLEM_CHARGE_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = GOLEM_CHARGE_PLAY;
            sprite->flags |= SPRITE_ANIM_DONE;
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_phase++;
    /* fallthrough */
    case GOLEM_CHARGE_PLAY:
        if (((sprite->frame_index == 5) && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(AUDIO_GOLEM_CHARGE);
        }
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->tail.scratch.golem.charge_state = GOLEM_PUNCH_CHARGED;
            actor->creature.property_flags |= ACTOR_CHARGED;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            body->action_callback.handler = update_golem_turn;
            g_dungeon_status.active_actor = NULL;
        }
        break;
    }
}
