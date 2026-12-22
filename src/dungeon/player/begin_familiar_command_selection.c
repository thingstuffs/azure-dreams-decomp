#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "engine/graphics.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"



/* Selects an eligible linked target and initializes the actor's action and directional display. */
s32 begin_familiar_command_selection(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *display, s32 target_index, s32 action_mode) {
    s32 target_flags;
    s32 slot_offset;
    ActorRecord *target;
    ActorRecord *actor_heading;
    void **slot;
    u8 *direction_frames;
    s16 saved_mode;

    slot_offset = (s32)(target_index << 0x10) >> 0xE;
    /* BYTES: Keep the indexed byte step from the first familiar slot. */
    slot = (void **)((u8 *)&player->actor.tail.player.familiars[0] + slot_offset);
    actor_heading = &player->actor;
    target = *slot;
    saved_mode = action_mode;
    if (target != 0) {
        target_flags = target->flags1C;
        if (target_flags & ACTOR_PLAYER_AWARE) {
            if (!(target_flags & ACTOR_LIFTED)) {
                player->selected_familiar = target;
                player->actor.action_id = PLAYER_STATE_FAMILIAR_COMMAND;
                player->actor.action_phase = 0;
                player->actor.action_callback.handler = 0;
                create_actor_status_panel(target);
                if ((s16)action_mode == 0) {
                    build_floating_number_widget(0x21, 0xE0, 0x84, 0, 0, 0);
                    build_floating_number_widget(0x22, 0xF2, 0x98, 1, 0, 2);
                    build_floating_number_widget(0x24, 0xCE, 0x98, 2, 1, 4);
                    build_floating_number_widget(0x23, 0xE0, 0xAC, 3, 1, 6);
                    dungeon_floor_flags |= 0x2000;
                }
                if (player->actor.flags1C & 0x100000) {
                    direction_frames = player_carry_frames;
                } else {
                    direction_frames = player_wait_frames;
                }
                display->frameTable = direction_frames;
                set_sprite_animation_frame(display, direction_frames[VIEW_DIRECTION(actor_heading->facing)], 0, 1);
                player->familiar_command_from_menu = saved_mode;
                return 1;
            }
        }
    }
    return 0;
}
