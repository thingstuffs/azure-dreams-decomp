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

/* ActorRecord.action_phase of the death of the player. */
enum PlayerDeathPhase {
    PLAYER_DEATH_FALL = 0, /* wait for the end of the frames, show the message */
    PLAYER_DEATH_LEAVE = 1, /* wait 128 ticks, then ask for the next scene; on the demo floor stay in this phase */
    PLAYER_DEATH_DONE = 2, /* wait for the scene change */
    PLAYER_DEATH_REVIVE = 0x10, /* nothing found stores this value for this action: get up with full HP, give control back */
};

/* After the death animation and a delay, leaves for town (for the title screen on the demo floor). A separate revive
 * phase restores full HP and control. */
void update_player_death_transition(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                    ActorRecord *entity) {
    GameWork *work;
    s32 state;

    work = &g_game_work;
    state = player->actor.action_phase;
    switch (state) {
    case PLAYER_DEATH_FALL:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            display_message_after_actor_name(entity, dungeon_actor_exhausted_tail_message);
            player->actor.action_timer = 128;
            player->actor.action_phase++;
        }
        break;

    case PLAYER_DEATH_LEAVE:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            break;
        }
        if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
            if (dungeon_button_latch == 0) {
                dungeon_button_latch = 1;
                request_scene_dispatch_state(SCENE_TITLE);
                break;
            }
        } else {
            snapshot_inventory_and_familiars(player);
            snapshot_inventory_familiar_records();
            runtime_dispatch_state.entry_flags = TOWN_ENTRY_FROM_DUNGEON | TOWN_ENTRY_DEFEATED;
            request_scene_state_with_parameters(SCENE_TOWN_ENTRY, 0, 0, 0,
                                                TOWN_ENTRY_FROM_DUNGEON | TOWN_ENTRY_DEFEATED);
            player->actor.action_phase++;
            break;
        }
        break;

    case PLAYER_DEATH_DONE:
        break;

    case PLAYER_DEATH_REVIVE:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            entity->creature.hp = entity->creature.max_hp;
            entity->creature.facing =
                ANGLE_QUARTER_TURN -
                ((work->view.camera_rotation.parts.viewAngle + ANGLE_STEP / 2) & ANGLE_OCTANT_MASK);
            player->actor.action_callback.player_handler = handle_player_input;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        break;
    }
}
