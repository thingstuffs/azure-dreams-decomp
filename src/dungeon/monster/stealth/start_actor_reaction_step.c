#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/monster/stealth.h"
#include "dungeon/system.h"


#include "shared/gpu_packets.h"
#include "shared/object_node.h"

/* Start the actor's reaction step: clear its 0x71 busy bit and, when the global 0x2000 mode is off and the ready query says 0, randomise its facing, arm STEALTH_STATE_TURN_INVISIBLE, cue 0x811 and point the part at the direction table. */
void start_actor_reaction_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part, ActorRecord *actor) {

    actor->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) &&
        (has_pending_dungeon_activity(actor) == 0)) {
        u8 *facing_frames;

        if (actor->flags1C & ACTOR_CONFUSED) {
            s32 link;

            link = actor->flags14;
            if (!(link & ACTOR_CONFUSION_ROLLED)) {
                link |= ACTOR_CONFUSION_ROLLED;
                actor->flags14 = link;
                actor->facing +=
                    (generate_random_value() & 7) << 9;
            }
        }

        body->action_id = STEALTH_STATE_TURN_INVISIBLE;
        body->action_callback.handler = 0;
        body->action_phase = 0;
        body->action_data.halves.high = 1;
        body->action_timer = 0;

        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        part->clut -= 0x80;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->pending_turn_updates--;
        part->frameTable = stealth_fade_out_direction_frames;
        part->color.word = 0xFFFFFF;
        part->tpage_abr = 0x60;
        play_sound_if_enabled(0x811);
        facing_frames = part->frameTable;
        select_sprite_entry(part,
            facing_frames[
                VIEW_DIRECTION(actor->facing)],
            0);
    }
}
