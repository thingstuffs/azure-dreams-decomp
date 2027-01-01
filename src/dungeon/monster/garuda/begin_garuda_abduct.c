#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/system.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/data.h"

/* Starts to abduct the actor ahead once no activity is pending, and shows the message that says so. */
void begin_garuda_abduct(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                         ActorRecord *actor) {
    u8 *text;
    u8 *text_end;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
        (has_pending_dungeon_activity(actor) == 0)) {
        u8 *table = garuda_hover_direction_frames;

        body->action_id = GARUDA_STATE_ABDUCT;
        body->action_callback.handler = NULL;
        body->action_phase = GARUDA_ABDUCT_BEGIN;
        SELECT_VIEW_FRAMES(sprite, table, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        text = text_end = get_unused_text_buffer();
        text_end = append_entity_display_text(actor, text_end);
        clear_byte_and_advance(expand_text_control_codes(
            garuda_away_text,
            append_entity_display_text(body->tail.scratch.garuda.target,
                                       expand_text_control_codes(garuda_took_text, text_end))));
        display_text_with_fullwidth_adjustment(text);
    }
}
