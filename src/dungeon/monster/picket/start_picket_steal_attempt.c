#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/system/random.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "shared/dungeon_trail_views.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"

typedef struct S_80047784 S_80047784;

/* owner in start_picket_steal_attempt */
/* part in start_picket_steal_attempt */

/* the counter block at g_dungeon_status */


#include "dungeon/player/object/action_state.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/data.h"
#include "dungeon/monster/picket.h"
void *func_80170908(); /* Slot contract: loading images do not establish one callee contract. */                /* extern */
extern u8 picket_steal_actor_suffix_text[];

/*
 * Starts Picket's steal attempt: clears the busy bit, latches the link flag with a random facing
 * nudge, displays the steal message (naming the item when one is found), then sets owner action
 * 0x17 and the steal frames.
 */
void start_picket_steal_attempt(ActorRecord *owner, ObjectPosition *unused, SpriteFrameState *part, ActorRecord *actor) {
    void *session;
    void *anim;
    s32 link_flags;
    void *sprite;

    actor->movement_queue_state = (u8) (actor->movement_queue_state & 0x7F);
    if (!(g_dungeon_status.flags & 0x2000) && ((has_pending_dungeon_activity(actor) << 0x10) == 0)) {
        if (actor->flags1C & 0x400) {
            link_flags = actor->flags14;
            if (!(link_flags & 0x80000000)) {
                link_flags |= 0x80000000;
                actor->flags14 = (s32)link_flags;
                actor->facing = (u16) (actor->facing + ((generate_random_value() & 7) << 9));
            }
        }
        session = get_unused_text_buffer();
        if (actor->carried_item.kind == 0) {
            sprite = func_80170908(part, actor);
            if (sprite != NULL) {
                actor->carried_item = *(DungeonItemEntry *) sprite;
                anim = append_item_name_with_value(sprite, expand_text_control_codes(&dungeon_picket_steal_item_lead_message, write_text_byte_and_advance(0xA, expand_text_control_codes(&picket_steal_actor_suffix_text,
                    append_entity_display_text(actor, session)))));
                anim = expand_text_control_codes(&dungeon_picket_exclamation_message, anim);
            } else {
                anim = expand_text_control_codes(&dungeon_picket_steal_failed_tail_message, append_entity_display_text(actor, session));
            }
        } else {
            anim = expand_text_control_codes(&dungeon_picket_steal_failed_tail_message, append_entity_display_text(actor, session));
        }
        clear_byte_and_advance(anim);
        display_text_with_fullwidth_adjustment(session);
        owner->action_id = 0x17;
        owner->unk_8C.word = 0;
        owner->action_phase = 0;
        part->frameTable = picket_frame_set_8;   /* the struct-member form `part->unk_2C = ...` is NOT byte-exact here: reorder-only 4 (same-multiset, one addiu+sw pair drifts) */
        select_sprite_entry(part, picket_frame_set_8[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        actor->pending_turn_updates = (u8) (actor->pending_turn_updates - 1);
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count + 1);
    }
}
