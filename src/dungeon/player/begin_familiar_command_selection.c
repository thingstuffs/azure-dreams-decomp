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
#include "dungeon/level/floor_flags.h"

/* Start commands for an aware, unlifted familiar, open its status panel and show the player's carry or wait pose. */
s32 begin_familiar_command_selection(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *display,
                                     s32 target_index, s32 action_mode) {
    s32 target_flags;
    ActorRecord *target;
    ActorRecord *player_actor;
    u8 *direction_frames;
    s16 saved_mode;

    target = player->actor.tail.player.familiars[(s16)target_index];
    saved_mode = action_mode;
    player_actor = &player->actor;
    if (target != NULL) {
        target_flags = target->creature.state_flags;
        if (target_flags & ACTOR_PLAYER_AWARE) {
            if (!(target_flags & ACTOR_LIFTED)) {
                player->selected_familiar = target;
                player->actor.action_id = PLAYER_STATE_FAMILIAR_COMMAND;
                player->actor.action_phase = 0;
                player->actor.action_callback.handler = NULL;
                create_actor_status_panel(target);
                if ((s16)action_mode == FAMILIAR_COMMAND_FROM_PAD) {
                    build_hud_button_label_widget(HUD_BUTTON_TRIANGLE, 224, 132, HUD_STYLE_FAMILIAR_MENU,
                                                  HUD_LAYOUT_NORMAL, 0);
                    build_hud_button_label_widget(HUD_BUTTON_CIRCLE, 242, 152, HUD_STYLE_FAMILIAR_PARTY,
                                                  HUD_LAYOUT_NORMAL, 2);
                    build_hud_button_label_widget(HUD_BUTTON_SQUARE, 206, 152, HUD_STYLE_FAMILIAR_RECALL,
                                                  HUD_LAYOUT_MIRRORED, 4);
                    build_hud_button_label_widget(HUD_BUTTON_CROSS, 224, 172, HUD_STYLE_FAMILIAR_SELECTION,
                                                  HUD_LAYOUT_MIRRORED, 6);
                    dungeon_floor_flags |= FLOOR_MAP_VIEW_HIDDEN;
                }
                if (player->actor.creature.state_flags & ACTOR_CARRYING) {
                    direction_frames = player_carry_frames;
                } else {
                    direction_frames = player_wait_frames;
                }
                display->frameTable = direction_frames;
                set_sprite_animation_frame(display, direction_frames[VIEW_DIRECTION(player_actor->creature.facing)], 0,
                                           PLAYER_SPRITE_SLOT);
                player->familiar_command_from_menu = saved_mode;
                return 1;
            }
        }
    }
    return 0;
}
