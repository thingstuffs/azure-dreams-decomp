#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/actor.h"
#include "engine/util.h"

/* Initializes actor state and selects a display variant for its facing direction. */
void begin_actor_display_action(ActorRecord *actor, ObjectPosition *unused, SpriteFrameState *display, u8 *facing_variants) {
    actor->action_id = 8;
    actor->action_phase = 0;
    actor->unk_8C.handler = 0;
    display->frameTable = facing_variants;
    if (facing_variants != 0) {
        select_sprite_entry(display, facing_variants[(s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
            >> 9 & 7], 0);
    }
    actor->flags1C = actor->flags1C | 0x04000000;
    clear_slots_of_type(actor, STATUS_PARALYSIS);
    if ((get_entity_effect_value(actor, STATUS_FROG) << 0x10) != 0) {
        actor->species = actor->tail.scratch.common.unk_A8;
        take_status_slot_value(actor, 0xA);
    }
    actor->action_timer = 0x40;
}
