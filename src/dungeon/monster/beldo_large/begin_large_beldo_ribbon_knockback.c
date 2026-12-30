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

/* Starts large Beldo's ribbon knock back with the frames of the current form and uses up one pending turn.
 */
void begin_large_beldo_ribbon_knockback(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    s32 pose;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    pose = body->tail.scratch.beldo_large.pose;
    body->action_id = BELDO_LARGE_STATE_RIBBON_KNOCK_BACK;
    body->action_callback.handler = NULL;
    body->action_phase = 0;
    switch (pose) {
    case BELDO_FORM_FIRST:
        select_view_direction_frame(sprite, actor,
                                    beldo_initial_form_spell_direction_frames + BELDO_FIRST_FRAME_OFFSET);
        break;
    case BELDO_FORM_UNUSED:
        select_view_direction_frame(sprite, actor,
                                    beldo_initial_form_spell_direction_frames + BELDO_UNUSED_FRAME_OFFSET);
        break;
    case BELDO_FORM_SECOND:
        select_view_direction_frame(sprite, actor,
                                    beldo_initial_form_spell_direction_frames + BELDO_SECOND_FRAME_OFFSET);
        break;
    case BELDO_FORM_THIRD:
        select_view_direction_frame(sprite, actor,
                                    beldo_initial_form_spell_direction_frames + BELDO_THIRD_FRAME_OFFSET);
        break;
    }
    advance_status_timers(actor);
    actor->creature.pending_turn_updates--;
}
