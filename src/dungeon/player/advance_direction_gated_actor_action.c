#include "shared/dungeon_actor_callbacks.h"
#include "shared/game_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/player/item.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/player.h"
#include "dungeon/effect/sprite.h"

typedef struct {
    u8 pad00[8];
    s32 field08;
    u8 pad0c[8];
    u16 flags;
    u8 pad16[0x16];
    void *frame_table;
} S_arg2;

#include "dungeon/data.h"

extern s32 resolve_record_orientation_or_fallback(s32, void *, void *, s32);

/* Advance the actor's directional animation state and delayed transition. */
void advance_direction_gated_actor_action(PlayerRecord *controller, ObjectPosition *context, S_arg2 *actor, ActorRecord *facing) {
    s32 state;
    s32 query_result;
    s32 direction;

    state = controller->actor.action_phase;
    switch (state) {
    case 0:
        if (((((s32)g_game_work.view.camera_rotation.parts.viewAngle + facing->facing + 0x100) >> 9) & 7) == 2) {
            u8 *animation_table;

            animation_table = controller->action_frames;
            actor->frame_table = animation_table;
            direction = (((s32)g_game_work.view.camera_rotation.parts.viewAngle + facing->facing + 0x100) >> 9) & 7;
            set_sprite_animation_frame(actor, animation_table[direction], controller->action_frame_index, 1);
            controller->actor.action_phase++;
        } else {
            facing->facing = facing->facing + 0x200;
        }
        break;
    case 1:
        if (GAME_STATE->log.head.flags & 8) {
            if (actor->flags & 0x6000) {
                if (actor->frame_table == player_facing_camera_direction_frames) {
                    controller->actor.action_phase = 0x10;
                } else {
                    controller->actor.unk_8C.handler =handle_player_input;
                }
            }
        } else if ((resolve_record_orientation_or_fallback(actor->field08, actor, &query_result, 0) != 0) || (actor->flags & 0x8000)) {
            create_radial_effect_controller(controller->upgrade_effect_color);
            controller->actor.action_phase++;
        }
        break;
    case 2:
        if ((actor->flags & 0x8000) || ((s16)g_dungeon_status.activity_counts.parts.pending_action_count < 2)) {
            if (controller->pending_item_action != 0) {
                begin_deferred_player_item_effect(controller, context, actor, facing);
                return;
            }
            actor->frame_table = player_facing_camera_end_direction_frames;
            set_sprite_animation_frame(actor, player_facing_camera_end_direction_frames[(((s32)g_game_work.view.camera_rotation.parts.viewAngle + facing->facing + 0x100) >> 9) & 7], 2, 1);
            controller->actor.unk_8C.handler =handle_player_input;
        }
        break;
    case 0x10:
    {
        u16 countdown;

        countdown = controller->actor.action_timer - 1;
        controller->actor.action_timer = countdown;
        if ((s32)(countdown << 16) <= 0) {
            begin_parameterized_actor_action(controller, context, actor, player_facing_camera_end_direction_frames, 0);
        }
        break;
    }
    }
}
