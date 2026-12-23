#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/system/random.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_trail_views.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"


/* the counter block at g_dungeon_status */


#include "dungeon/player/object/action_state.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/data.h"
#include "dungeon/monster/picket.h"
#include "shared/actor_status_flags.h"

/* Picket steals once no activity is pending: the item is taken here, before the dash, and the message tells how it
 * went. A confused Picket first turns at random. */
void begin_picket_steal(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part, ActorRecord *actor) {
    void *session;
    void *anim;
    s32 link_flags;
    DungeonItemEntry *item;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        if (actor->flags1C & ACTOR_CONFUSED) {
            link_flags = actor->flags14;
            if (!(link_flags & ACTOR_CONFUSION_ROLLED)) {
                link_flags |= ACTOR_CONFUSION_ROLLED;
                actor->flags14 = link_flags;
                actor->facing = actor->facing + ((generate_random_value() & 7) << 9);
            }
        }
        session = get_unused_text_buffer();
        if (actor->carried_item.kind == 0) {
            item = func_80170908(part, actor);
            if (item != NULL) {
                actor->carried_item = *item;
                anim = append_item_name_with_value(item, expand_text_control_codes(&dungeon_picket_steal_item_lead_message, write_text_byte_and_advance(0xA, expand_text_control_codes(&picket_steal_actor_suffix_text,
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
        body->action_id = PICKET_STATE_STEAL;
        body->action_callback.handler = 0;
        body->action_phase = 0;
        part->frameTable = picket_frame_set_8;
        select_sprite_entry(part, picket_frame_set_8[VIEW_DIRECTION(actor->facing)], 0);
        actor->pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
