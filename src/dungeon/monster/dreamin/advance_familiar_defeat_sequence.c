#include "common.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/item/message.h"
#include "dungeon/monster/dreamin.h"

#include "dungeon/actor/spend_actor_mp_api.h"
extern void try_apply_action_by_chance(void *, s32, s32);

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_action_flags.h"

/*
 * Runs the familiar's two-step defeat: shows its defeat message and animation, then spends its MP,
 * releases the active actor, advances its status timers and gives its target a chance at a
 * follow-up action.
 */
void advance_familiar_defeat_sequence(ActorRecord *work, ObjectPosition *part_a, SpriteFrameState *part_b, ActorRecord *actor)
{
    void *first;
    void *result;
    void *saved_first;
    void *object;
    u8 state;

    state = work->action_phase;
    switch (state) {
    case 0:
        result = append_entity_display_text(actor, first = get_unused_text_buffer());
        saved_first = first;
        first = result;
        clear_byte_and_advance(expand_text_control_codes(dungeon_dreamin_used_hypnosis_tail_message, first));
        display_text_with_fullwidth_adjustment(saved_first);
        object = scan_actor_along_heading(actor, part_b->tile_x, part_b->tile_y,
                               actor->facing, 0x10);
        actor->target = object;
        part_b->frameTable = dreamin_hypnosis_direction_frames;
        select_sprite_entry(part_b,
            dreamin_hypnosis_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        play_sound_if_enabled(0x812);
        work->action_phase = work->action_phase + 1;
        part_a->velocity_z.v = 0;
        part_a->velocity_y.v = 0;
        part_a->velocity_x.v = 0;
        return;
    case 1:
        if (!(part_b->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, 0xC00);
        work->unk_8C.handler = dreamin_action_continuation_address;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        object = actor->target;
        if (object != 0) {
            try_apply_action_by_chance(object, 0x10, 0x10);
        }
        break;
    }
}
