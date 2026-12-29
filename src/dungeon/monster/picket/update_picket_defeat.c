#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/monster/picket.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"
#include "shared/item_ids.h"

/*
 * Waits for pending actions, then defeats Picket: shows and removes any carried item, plays the defeat sound and runs
 * the shared fade and removal.
 */
void update_picket_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 phase;

    phase = body->action_phase;
    switch (phase) {
    case ACTOR_FADE_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase = ACTOR_FADE_DEFEAT_BEGIN;
    /* fallthrough */
    case ACTOR_FADE_DEFEAT_BEGIN:
        if (entity->creature.carried_item.kind != ITEM_KIND_NONE) {
            create_picket_held_item_sprite(position, sprite, entity);
            entity->creature.carried_item.subtype = 0;
            entity->creature.carried_item.kind = ITEM_KIND_NONE;
        }

        sprite->tpage_abr = BLEND_ADD;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.word = COLOR_NEUTRAL;
        body->action_timer = 0x10;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_DEFEAT);
        return;
    case ACTOR_FADE_DEFEAT_FADE_OUT:
        update_actor_defeat_removal(body, position, sprite, entity);
        return;
    }
}
