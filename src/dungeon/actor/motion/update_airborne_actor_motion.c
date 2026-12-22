
struct ObjectPosition;
#include "dungeon/player/actor_sprite_sources.h"
#include "common.h"
#include "slus.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/level.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "shared/actor_status_flags.h"

/* Updates airborne movement, landing animation, and alignment to the actor's tile. */
void update_airborne_actor_motion(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 dir_offset;
    s32 dir_y;
    ActorRecord *linked_object;

    switch (player->actor.action_phase) {
    case 0:
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor), motion, 8, 0x300);
        sprite->frameTable = actor_alternate_frames;
        select_record_entry_and_value(sprite,
            actor_alternate_frames[VIEW_DIRECTION(actor->facing)], 0);
        dir_offset = (actor->facing >> 9) & 7;
        motion->velocity_x.v = (dir_step_x[dir_offset] << 0x11);
        dir_y = dir_step_y[dir_offset];
        motion->velocity_z.v = -0x144000;
        motion->velocity_y.v = (dir_y << 0x11);
        player->actor.action_timer = 3;
        player->actor.action_state_flags &= 0xFFF7;
        player->actor.action_phase++;
        return;
    case 1:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            player->actor.action_timer = 0;
        } else {
            player->actor.action_timer--;
        }
        if (player->actor.action_timer == 0) {
            if (player->special_attack == 0) {
                actor->attack_power = 1;
                if (resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1) == 0) {
                    linked_object = actor->target;
                    if (linked_object != 0) {
                        actor->target = 0;
                        linked_object->flags1C &= ~ACTOR_NO_STATUS_TINT;
                        NODE_HEADER(linked_object)->sprite->color.word = 0x808080;
                    }
                }
            }
        }
        if (player->actor.action_timer <= 0) {
            if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                sprite->frameTable = actor_default_frames;
                select_record_entry_and_value(sprite,
                    actor_default_frames[VIEW_DIRECTION(actor->facing)], 0);
                player->actor.action_phase++;
            }
        }
    /* fallthrough */
    case 2:
        if (!(player->actor.action_work.player.input_flags & 0x10)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite->frameTable = actor_default_frames;
        select_record_entry_and_value(sprite,
            actor_default_frames[VIEW_DIRECTION(actor->facing)], 0);
        player->actor.action_phase = 3;
        return;
    case 3:
    {
        s32 coord;
        u32 delta;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        player->actor.action_timer = 2;
        delta = (u32)sprite->tile_x << 6;
        coord = motion->x.w.i - 0x20;
        delta -= (u32)coord;
        motion->velocity_x.v = (s32)(delta * 0x10000U) / player->actor.action_timer;
        coord = motion->y.w.i - 0x20;
        delta = ((u32)sprite->tile_y << 6) - (u32)coord;
        motion->velocity_y.v = (s32)(delta * 0x10000U) / player->actor.action_timer;
        player->actor.action_phase++;
        return;
    }
    case 4:
        player->actor.action_timer--;
        if ((s16)player->actor.action_timer > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        process_unflagged_linked_entries(actor->next_actor_header);
        g_dungeon_status.flags |= 0x412;
        player->actor.action_callback.player_handler = &update_actor_commands_and_facing;
        g_dungeon_status.active_actor = 0;
        player->actor.action_timer = 0;
        return;
    }
}
