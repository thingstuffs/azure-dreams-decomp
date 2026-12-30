#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/actor.h"
#include "engine/util.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Starts the actor's defeat: sets the given frames for its facing, if any, marks it out of action and ends paralysis
 * and frog form. */
void begin_actor_defeat_with_frames(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *display,
                                    u8 *facing_variants) {
    actor->action_id = ACTOR_STATE_DEFEAT;
    actor->action_phase = 0;
    actor->action_callback.handler = NULL;
    display->frameTable = facing_variants;
    if (facing_variants != NULL) {
        select_sprite_entry(display,
                            facing_variants[(g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing +
                                             ANGLE_STEP / 2) >>
                                                DIRECTION_SHIFT &
                                            DIRECTION_MASK],
                            0);
    }
    actor->creature.state_flags |= ACTOR_OUT_OF_ACTION;
    end_actor_status_effects(actor, STATUS_PARALYSIS);
    if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
        actor->creature.species = actor->tail.scratch.frog.saved_species;
        take_status_slot_value(actor, STATUS_FROG);
    }
    actor->action_timer = 64;
}
