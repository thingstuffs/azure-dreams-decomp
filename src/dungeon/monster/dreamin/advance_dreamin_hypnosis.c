#include "common.h"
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

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/effect.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the hypnosis. */
enum DreaminHypnosisPhase {
    DREAMIN_HYPNOSIS_BEGIN = 0, /* show the message, find the target, set the frames, play the sound */
    DREAMIN_HYPNOSIS_FINISH = 1, /* wait for the end of the frames, spend MP, give control back and try to put the
                                  * target to sleep */
};

/* Dreamin's hypnosis: shows its message, looks for a target ahead and plays the frames, then spends MP, ends the action
 * and tries to put the target to sleep.
 */
void update_dreamin_hypnosis(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    void *message;
    u8 *cursor;
    ActorRecord *target;

    switch (body->action_phase) {
    case DREAMIN_HYPNOSIS_BEGIN:
        cursor = get_unused_text_buffer();
        message = cursor;
        cursor = append_entity_display_text(actor, cursor);
        cursor = expand_text_control_codes(dungeon_dreamin_used_hypnosis_tail_message, cursor);
        clear_byte_and_advance(cursor);
        display_text_with_fullwidth_adjustment(message);
        target = scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y,
                                          actor->creature.facing, 0x10);
        actor->creature.target = target;
        SELECT_VIEW_FRAMES(sprite, dreamin_hypnosis_direction_frames, actor->creature.facing);
        play_sound_if_enabled(AUDIO_DREAMIN_HYPNOSIS);
        body->action_phase++;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        return;
    case DREAMIN_HYPNOSIS_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(12));
        body->action_callback.handler = update_dreamin_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        target = actor->creature.target;
        if (target != NULL) {
            try_apply_sleep_effect(target, SLEEP_CHANCE_SPELL, 0x10);
        }
        break;
    }
}
