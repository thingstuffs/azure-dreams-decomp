/* Encounter action dispatch and directional animation setup. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/entity.h"

#include "engine/graphics.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"

/*
 * Selects the supplied direction frame table and its eight-way entry from the actor facing
 * relative to the camera.
 */
static __inline__ void select_view_direction_frame(SpriteFrameState *sprite, ActorRecord *actor, u8 *direction_table) {
    u32 direction_entry;
    sprite->frameTable = direction_table;
    direction_entry = VIEW_DIRECTION(actor->creature.facing);
    select_sprite_entry(sprite, direction_table[direction_entry], 0);
}

/*
 * Starts the directional action for Beldo's current form, selects its sprite table, and advances
 * status and turn counts.
 */
void begin_large_beldo_ribbon_knockback(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 table_kind;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    table_kind = body->tail.scratch.beldo_large.pose;
    body->action_id = BELDO_LARGE_STATE_RIBBON_KNOCK_BACK;
    body->action_callback.handler = 0;
    body->action_phase = 0;
    switch (table_kind) {
    case BELDO_FORM_FIRST:
        select_view_direction_frame(sprite, actor, beldo_initial_form_spell_direction_frames + 0);
        break;
    case BELDO_FORM_UNUSED:
        select_view_direction_frame(sprite, actor, beldo_initial_form_spell_direction_frames + 8);
        break;
    case BELDO_FORM_SECOND:
        select_view_direction_frame(sprite, actor, beldo_initial_form_spell_direction_frames + 16);
        break;
    case BELDO_FORM_THIRD:
        select_view_direction_frame(sprite, actor, beldo_initial_form_spell_direction_frames + 24);
        break;
    }
    advance_status_timers(actor);
    actor->creature.pending_turn_updates--;
}
