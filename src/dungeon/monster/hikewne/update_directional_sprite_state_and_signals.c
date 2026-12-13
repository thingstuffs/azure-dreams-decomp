#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "records/Rec_func_800AA258_arg2.h"
#include "shared/entity.h"
#include "records/Rec_func_8017360C_arg0.h"
#include "dungeon/monster/hikewne_frames.h"

extern s32 update_actor_transform_from_parent(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, ActorRecord *);

#include "dungeon/monster/hikewne.h"

/*
 * Alternates Hikewne's idle frames, updates its parent-relative motion, and restores its callback
 * after a floor trap.
 */
void update_directional_sprite_state_and_signals(ActorRecord *controller, ObjectPosition *update_arg, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 *direction_table;

    direction_table = sprite->frameTable;
    if (direction_table == hikewne_direction_frames) {
        if (SPRITE_FRAME_PAIR(sprite) == 0x103) {
            (sprite->frameTable) = hikewne_alt_direction_frames;
            select_sprite_entry(
                sprite,
                hikewne_alt_direction_frames[
                    ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
        }
    } else if (direction_table == hikewne_alt_direction_frames) {
        if (SPRITE_FRAME_PAIR(sprite) == 0x103) {
            (sprite->frameTable) = hikewne_direction_frames;
            select_sprite_entry(
                sprite,
                hikewne_direction_frames[
                    ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
        }
    }

    if (update_actor_transform_from_parent(controller, update_arg, sprite, actor) != 0) {
        if ((check_actor_floor_trap(sprite, actor) << 16) > 0) {
            controller->unk_8C.handler = update_hikewne_actor_behavior;
        }
    } else if ((sprite->frameTable == hikewne_frame_set_2) &&
               !(actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        (sprite->frameTable) = hikewne_direction_frames;
        select_sprite_entry(
            sprite,
            hikewne_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
    }
}
