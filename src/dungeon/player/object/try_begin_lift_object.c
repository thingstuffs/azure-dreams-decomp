#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "dungeon/player/object/data.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"

extern u8 resident_globals_page[];
extern s32 get_lift_target_at_tile(); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"



typedef struct S_8008C5C4_4 {
    u8 pad_00[0x1484];
    s32 unk_1484;
} S_8008C5C4_4;   /* (void *)tail_page in try_begin_lift_object */


/* Find a target ahead of the actor and initialize the interaction state. */
s32 try_begin_lift_object(PlayerRecord *action, ObjectPosition *unused, SpriteFrameState *position, ActorRecord *actor) {
    ActorRecord *target;
    s32 target_result;
    s32 direction_offset;
    s32 result;
    u8 * tail_page;
    s32 tail_result;
    s32 mode;
    register s32 target_kind;

    direction_offset = (actor->facing >> 8) & 0xE;
    target_result = get_lift_target_at_tile(
        actor,
        (s16)(position->tile_x + dir_step_x[direction_offset >> 1]),
        (s16)(position->tile_y + dir_step_y[direction_offset >> 1]));
    action->unk_124 = (void *)target_result;
    if (target_result != 0) {
        result = -1;
        if (target_result <= 0) {
            if (!(((ActorRecord *)target_result)->flags14 & 0x80000)) {
                action->message_actor = action->unk_124;
                action->unk_124 = 0;
            } else {
                mode = GAME_STATE->dungeon_mode_state;
                if (mode == 1) {
                    target_kind = ((ActorRecord *)target_result)->species;
                    if ((target_kind == 0x39) || (target_kind == 2)) {
                        if ((g_game_work.pressed_buttons) & 0x40) {
                            play_sound_if_enabled(0x506);
                            adjust_source_value_and_finalize(action->unk_124, &dungeon_lift_floor_forbidden_tail_message);
                            tail_result = 0;
                        } else {
                            tail_result = 0;
                        }
                        tail_page = resident_globals_page;
                        ((S_8008C5C4_4 *)((void *)tail_page))->unk_1484 = 0;
                        action->unk_124 = 0;
                        action->actor.unk_8C.handler = handle_player_input;
                        return tail_result;
                    }
                }
                target = action->unk_124;
                target->flags1C |= 0x80000;
                actor->flags1C |= ACTOR_CARRYING;
                ((ActorRecord *)action->unk_124)->target = actor;
                append_packed_action_record(actor, 0x20, 0, 0);
                play_sound_if_enabled(0x511);
            }
            action->actor.action_id = 0x1B;
            action->actor.action_phase = 0;
            action->actor.unk_8C.address = 0;
            position->frameTable = player_lift_frames;
            set_sprite_animation_frame(
                position,
                player_lift_frames[((s32)(g_game_work.view.camera_rotation.parts.viewAngle +
                                  actor->facing + 0x100) >> 9) & 7],
                0, 1);
            tail_result = 1;
            return tail_result;
        }
        return result;
    }
    action->actor.unk_8C.handler = handle_player_input;
    result = 0;
    return result;
}
