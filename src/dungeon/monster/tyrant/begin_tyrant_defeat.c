#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/tyrant/actions.h"
#include "dungeon/monster/tyrant/begin_tyrant_defeat.h"
#include "dungeon/level/tile.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/system.h"
#include "dungeon/item.h"

/* Starts Tyrant's rage once no activity is pending, and shows its message. */
void begin_tyrant_go_wild(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 burst;
    void *msg;
    void *msg_actor;
    void *msg_handle;
    u8 flags71;
    u8 call_a0;
    u8 call_a1;
    s32 call_flags;
    ActorRecord *work;
    void *work_arg;
    SpriteFrameState *part_b;

    flags71 = actor->movement_queue_state;
    work_arg = body;
    work = work_arg;
    actor->movement_queue_state = flags71 & PATH_LENGTH_MASK;
    part_b = sprite;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        work->action_callback.handler = 0;
        work->action_id = TYRANT_STATE_GO_WILD;
        work->action_phase = 0;
        work->action_timer = 0;
        if (!(work->action_state_flags & 0x8000)) {
            work->action_data.halves.high = part_b->clut;
            work->tail.scratch.tyrant.element = actor->flags14 & ACTOR_ELEMENT_MASK;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->pending_turn_updates--;
        call_flags = actor->flags1C & ACTOR_PLAYER_SIDE;
        call_a0 = part_b->tile_x;
        call_a1 = part_b->tile_y;
        burst = TILE_OTHER_SIDE_COUNT_MASK;
        if (call_flags) {
            burst = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(call_a0, call_a1, burst);
        actor->flags1C &= ~ACTOR_PLAYER_SIDE;
        cycle_map_cell_flags(part_b->tile_x, part_b->tile_y, TILE_OTHER_SIDE_COUNT_MASK);
        part_b->frameTable = tyrant_frame_set_1;
        select_sprite_entry(part_b, tyrant_frame_set_1[VIEW_DIRECTION(actor->facing)], 0);
        msg = get_unused_text_buffer();
        msg_actor = actor;
        msg_handle = msg;
        msg = append_entity_display_text(msg_actor, msg_handle);
        clear_byte_and_advance(expand_text_control_codes(tyrant_go_wild_suffix_text, msg));
        display_text_with_fullwidth_adjustment(msg_handle);
    }
}
