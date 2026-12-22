#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/tyrant/begin_tyrant_defeat.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/system.h"
#include "dungeon/item.h"

/* Kill the actor: clear its flags, fire the burst at its tile and post its death message. */
void begin_tyrant_defeat(ActorRecord *work_in, ObjectPosition *part_a, SpriteFrameState *part_b_in, ActorRecord *actor) {
    s32 burst;
    void *handle;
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
    work_arg = work_in;
    work = work_arg;
    actor->movement_queue_state = flags71 & 0x7F;
    part_b = part_b_in;
    if (!(g_dungeon_status.flags & 0x2000) && ((has_pending_dungeon_activity(actor) << 0x10) == 0)) {
        work->unk_8C.handler = 0;
        work->action_id = 0x17;
        work->action_phase = 0;
        work->action_timer = 0;
        if (!(work->action_state_flags & 0x8000)) {
            work->unk_A4.halves.high = part_b->clut;
            work->tail.scratch.tyrant.element = (s16) (actor->flags14 & ACTOR_ELEMENT_MASK);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count + 1);
        actor->pending_turn_updates = actor->pending_turn_updates - 1;
        call_flags = actor->flags1C & ACTOR_PLAYER_SIDE;
        call_a0 = part_b->tile_x;
        call_a1 = part_b->tile_y;
        burst = 0x3000;
        if (call_flags) {
            burst = 0x300;
        }
        update_map_cell_flags_with_item_limit(call_a0, call_a1, burst);
        actor->flags1C = (actor->flags1C & ~0x2000);
        cycle_map_cell_flags(part_b->tile_x, part_b->tile_y, 0x3000);
        (part_b->frameTable) = tyrant_frame_set_1;
        select_sprite_entry(part_b, tyrant_frame_set_1[VIEW_DIRECTION(actor->facing)], 0);
        msg = get_unused_text_buffer();
        msg_actor = actor;
        msg_handle = msg;
        msg = append_entity_display_text(msg_actor, msg_handle);
        handle = msg_handle;
        clear_byte_and_advance(expand_text_control_codes(tyrant_defeat_suffix_text, msg));
        display_text_with_fullwidth_adjustment(handle);
    }
}
