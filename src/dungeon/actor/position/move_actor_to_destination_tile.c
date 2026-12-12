#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/player.h"
#include "dungeon/actor/position.h"
#include "dungeon/player/object.h"

extern void destination_motion_resume_address(void *actor, s32 actor_id, SpriteFrameState *sprite, ActorRecord *actor_data);

/* Move the actor toward the destination tile and finish movement when the timer expires. */
void move_actor_to_destination_tile(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *destination, void *context) {
    s16 frames_left;
    u16 actor_flags;
    void *saved_context;
    saved_context = context;

    if (g_dungeon_status.flags & 0x80) {
        g_dungeon_status.movement_frames_left = 0;
    }
    if (g_dungeon_status.movement_frames_left != 0) {
        motion->velocity_x.v = ((s32) ((((destination->tile_x << 6) + 0x20) << 0x10)
            - motion->x.v) / (s16) g_dungeon_status.movement_frames_left);
        motion->velocity_y.v = ((s32) ((((destination->tile_y << 6) + 0x20) << 0x10)
            - motion->y.v) / (s16) g_dungeon_status.movement_frames_left);
    }
    actor_flags = player->actor.unk_A0.parts.high;
    if (!(actor_flags & 0x10)) {
        player->actor.unk_A0.parts.high = (u16) (actor_flags | 1);
    }
    frames_left = (u16) g_dungeon_status.movement_frames_left - 1;
    g_dungeon_status.movement_frames_left = frames_left;
    if ((frames_left << 0x10) <= 0) {
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, destination->tile_x, destination->tile_y);
        destination->flags = (u16) (destination->flags | 0x4000);
        if (player->trap_index >= 0) {
            begin_player_trap_trigger(player, motion, destination, saved_context);
            return;
        }
        player->actor.unk_8C.address = &destination_motion_resume_address;
    }
}
