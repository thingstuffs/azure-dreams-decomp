#include "common.h"
#include "dungeon/monster/kewne_frames.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/kewne.h"
#include "engine/graphics.h"
#include "dungeon/level.h"

typedef struct S_80047784 S_80047784;





struct SpriteFrameState;

/* Advance the counter when unblocked and reset the action when it exceeds 60. */
void update_kewne_charge_counter(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 tile_flags;
    u16 counter_value;
    u8 *direction_frames;

    get_offset_map_cell_value_and_flags(sprite->tile_x - 1, sprite->tile_y,
                  (actor->facing >> 9) & 7, &tile_flags);
    if (!(tile_flags & 0x8400)) {
        counter_value = actor_state->tail.scratch.kewne.charge_ticks + 1;
        actor_state->tail.scratch.kewne.charge_ticks = counter_value;
        if ((u32)(counter_value & 0xFFFF) >= 0x3D) {
            actor_state->tail.scratch.kewne.charge_ticks = 0x3C;
            g_dungeon_status.activity_counts.parts.pending_action_count =
                (u16)(g_dungeon_status.activity_counts.parts.pending_action_count + 1);
            actor_state->action_id = 0x19;
            actor_state->unk_8C.handler = 0;
            actor_state->action_phase = 0;
            direction_frames = kewne_frame_set;
            sprite->frameTable = direction_frames;
            select_sprite_entry(sprite,
                          direction_frames[((s32)(g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                          0);
            actor_state->tail.scratch.kewne.saved_facing = actor->facing;
            actor->flags1C = (actor->flags1C & 0xFFFBFFFF);
            counter_value = actor_state->height_offset.parts.high - actor_state->unk_A0.parts.high;
            actor_state->unk_A0.parts.high = 0;
            actor_state->unk_9E = 0;
            actor_state->height_offset.parts.high = counter_value;
        }
    }
}

