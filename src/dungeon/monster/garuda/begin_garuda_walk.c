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

typedef struct S_80047784 S_80047784;

#include "dungeon/player/object/action_state.h"
#include "dungeon/data.h"


#line 1 "a"
/* Step the actor's walk animation: clear its 0x71 busy bit and, when the global 0x2000 mode is off and the ready query says 0, arm GARUDA_STATE_PAIRED_MOVE, point the part at the direction table and advance the shared counters. */
void begin_garuda_walk(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part, ActorRecord *actor) {
    s32 original_value;
    s32 current_value;
    s32 adjusted_value;

    actor->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) &&
        (has_pending_dungeon_activity(actor) == 0)) {
        u8 *table = garuda_walk_direction_frames;

        body->action_id = GARUDA_STATE_PAIRED_MOVE;
        body->action_callback.handler = 0;
        body->action_phase = 0;
        part->frameTable = table;
        select_sprite_entry(
            part,
            table[VIEW_DIRECTION(actor->facing)],
            0);
        actor->pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        adjusted_value = append_entity_display_text(actor, current_value = get_unused_text_buffer());
        original_value = current_value;
        current_value = adjusted_value;
        clear_byte_and_advance(expand_text_control_codes(
            garuda_walk_text,
            append_entity_display_text(body->tail.scratch.garuda.partner,
                expand_text_control_codes(garuda_walk_infix_text, current_value))));
        display_text_with_fullwidth_adjustment(original_value);
    }
}
