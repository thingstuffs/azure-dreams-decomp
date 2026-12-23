#include "engine/resource.h"
#include "slus.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/player.h"
#include "shared/game_state.h"
#include "dungeon/player/button_latch_data.h"
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/action_log_codes.h"

/* Waits for the death animation and delay, then changes scenes or restores player input in state 0x10. */
void advance_actor_death_transition(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *entity) {
    GameWork *work;
    s32 state;

    work = &g_game_work;
    state = body->action_phase;
    switch (state) {
    case 0:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            adjust_source_value_and_finalize(entity, dungeon_actor_exhausted_tail_message);
            body->action_timer = 0x80;
            body->action_phase++;
        }
        break;

    case 1:
        body->action_timer--;
        if (body->action_timer > 0) {
            break;
        }
        if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
            if (dungeon_button_latch == 0) {
                dungeon_button_latch = state;
                request_scene_dispatch_state(3);
                break;
            }
        } else {
            snapshot_inventory_and_familiars(body);
            snapshot_inventory_familiar_records();
            runtime_dispatch_state.flags16 = 0xC000;
            request_scene_state_with_parameters(6, 0, 0, 0, 0xC000);
            body->action_phase++;
            break;
        }
        break;

    case 2:
        break;

    case 0x10:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            entity->hp = entity->max_hp;
            entity->facing = ANGLE_QUARTER_TURN - ((work->view.camera_rotation.parts.viewAngle + 0x100) & 0xE00);
            body->action_callback.player_handler = handle_player_input;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        break;
    }
}
