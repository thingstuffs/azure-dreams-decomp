#include "common.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "dungeon/player.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/data.h"

/* Initializes the actor's action and turns it toward the current target. */
void begin_actor_turn_toward_target(PlayerRecord *player, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *motion) {
    s32 distance;
    SpriteFrameState *target;

    if (sprite->flags & 0x8000) {
        motion->flags14 &= 0xFFFDFFFF;
        return;
    }
    player->actor.action_id = 0x2A;
    player->actor.action_phase = 0;
    player->actor.unk_8C.word = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (((u16)g_dungeon_status.activity_counts.parts.pending_action_count) + 1);
    player->actor.action_timer = 0x10;
    sprite->frameTable = actor_attack_frames;
    set_sprite_animation_frame(sprite, actor_attack_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + motion->facing + 0x100)
        >> 9) & 7], 0, 1);
    target = NODE_HEADER(g_dungeon_status.active_actor)->sprite;
    player->saved_facing = motion->facing;
    motion->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
        sprite->tile_y, target->tile_x, target->tile_y,
        &distance);
}
