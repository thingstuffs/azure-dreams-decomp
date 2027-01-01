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
#include "shared/audio_commands.h"

/* Starts Stealth's fade once no activity is pending, and marks it unseen in action_data.halves.high; a confused Stealth
 * first turns at random. */
void begin_stealth_disappear(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
        (has_pending_dungeon_activity(actor) == 0)) {
        u8 *facing_frames;

        if (actor->creature.state_flags & ACTOR_CONFUSED) {
            s32 property_flags;

            property_flags = actor->creature.property_flags;
            if (!(property_flags & ACTOR_CONFUSION_ROLLED)) {
                property_flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.property_flags = property_flags;
                actor->creature.facing +=
                    (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
            }
        }

        body->action_id = STEALTH_STATE_DISAPPEAR;
        body->action_callback.handler = NULL;
        body->action_phase = 0;
        body->action_data.halves.high = STEALTH_HIDDEN;
        body->action_timer = 0;

        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->creature.pending_turn_updates--;
        sprite->frameTable = stealth_disappear_direction_frames;
        sprite->color.word = COLOR_WHITE;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        play_sound_if_enabled(AUDIO_STEALTH_VANISH);
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite,
                            facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                            0);
    }
}
