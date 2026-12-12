#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/object.h"
#include "dungeon/data.h"

extern void func_80164BA4(void *);

/* Update shared state and the controller callback, then process and mark linked objects. */
void resume_multi_form_actor_control(ActorRecord *controller, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *active_object)
{
    GameState *gs = GAME_STATE;
    s32 object_index;
    u16 update_count;
    u16 state_flags;
    ObjectNodeHeader *object_header;
    ActorRecord *object;
    DungeonGlobalStatus *state;

    state = &g_dungeon_status;

    state_flags = gs->log.head.flags;
    update_count = state->activity_counts.parts.pending_action_count;
    gs->log.head.flags = state_flags | 8;
    state->activity_counts.parts.pending_action_count = update_count + 1;
    if ((state->pending_display_owner) == NODE_HEADER(active_object)) {
        *(u32 *)&state->pending_display_owner &= 0x7FFFFFFF;
    }

    queue_pool_service_script(encounter_transition_pool_script);
    object_index = 0;
    active_object->pending_turn_updates = 0;
    controller->action_phase = 0;
    controller->unk_8C.handler = update_multi_form_actor_control;

    do {
        object = (&dungeon_actor_ring_anchor->unk_AC.address)[object_index];
        if (object != 0) {
            func_80164BA4(object);
            object_header = NODE_HEADER((&dungeon_actor_ring_anchor->unk_AC.address)[object_index]);
            *(u32 *)&object_header->update_callback |= 0x80000000;
        }
        object_index++;
    } while (object_index < 2);
}
