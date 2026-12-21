
struct ObjectPosition;
#include "common.h"
#include "shared/game_state.h"
#include "engine/audio/data.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/effect.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

extern s8  D_80080AA0;

/* Starts the selected target's action when ready and reports whether a target is active. */
s32 begin_selected_target_level_up(ActorRecord *actor_state, ObjectPosition *action_arg, SpriteFrameState *sprite, ActorRecord *target) {
    if (!(dungeon_floor_flags & 0x100000) || g_dungeon_status.active_actor == 0) {
        return 0;
    }
    if (g_dungeon_status.active_actor == target && (s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0 && !(g_dungeon_status.flags & 8)) {
        actor_state->action_id = 9;
        actor_state->action_phase = 0;
        actor_state->unk_8C.handler = 0;
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor_state), action_arg, 8, 0x300);
        if (!(target->flags1C & 0x100000)) {
            sprite->frameTable = return_magic_frames;
            set_sprite_animation_frame(sprite, return_magic_frames[((g_game_work.view.camera_rotation.parts.viewAngle + target->facing + 0x100)
                >> 9) & 7], 1, 1);
        }
        play_sound_if_enabled(0x201);
        if (!(GAME_STATE->log.head.flags & 2)) {
            D_80080AA0 = 1;
            scene_music_hold = 0;
        }
        actor_state->action_timer = 0x78;
        raise_entity_level(target, 1);
    }
    return 1;
}
