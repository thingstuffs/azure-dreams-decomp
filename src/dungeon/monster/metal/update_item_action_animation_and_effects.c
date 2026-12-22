#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/metal.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"



/* Updates an item action, its animation, particle effects, and completion state. */
/* Starts a targeted spell with returning particles and a 20-particle burst, then restores idle after a
 * 32-tick wait. */
void update_item_action_animation_and_effects(ActorRecord *action, ObjectPosition *movement, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 *item_slot;
    s16 special;
    s32 count;
    s32 next_state;
    u8 state;
    ActorRecord *target;
    u16 flags_2;
    s16 timer_2;

    special = 0;
    state = action->action_phase;
    if ((u32)state >= 5) {
        return;
    }
    switch (state) {
    case 0:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case 7:
                special = 1;
                /* fallthrough */
            case 3:
                item_slot = &actor->abilities[2].id;
                break;
            case 6:
                special = 1;
                /* fallthrough */
            case 2:
                item_slot = &actor->abilities[1].id;
                break;
            case 5:
                special = 1;
                /* fallthrough */
            case 1:
                item_slot = &actor->abilities[0].id;
                break;
            default:
                item_slot = 0;
                break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case 3:
                item_slot = &actor->abilities[2].id;
                break;
            case 2:
                item_slot = &actor->abilities[1].id;
                break;
            case 1:
                item_slot = &actor->abilities[0].id;
                break;
            default:
                item_slot = 0;
                break;
            }
        }

        if (*item_slot != 0) {
            SpriteFrameState *item_id;

            action->action_state_flags &= 0xFF7F;
            if (special != 0) {
                target = primary_actor_record;
                actor->target = target;
                item_id = NODE_HEADER(target)->sprite;
                actor->target_tile_x = item_id->tile_x;
                actor->target_tile_y = item_id->tile_y;
            } else {
                item_id = (SpriteFrameState *)(*item_slot);
                if (item_action_definitions[((u8)item_id)].kind == 2) {
                    target = actor->target;
                    if (target != 0) {
                        item_id = NODE_HEADER(target)->sprite;
                        actor->target_tile_x = item_id->tile_x;
                        actor->target_tile_y = item_id->tile_y;
                    }
                } else {
                    s32 dx;
                    s32 dy;

                    actor->target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->facing, 0x10);
                    dx = abs(actor->target_tile_x);
                    dy = abs(actor->target_tile_y);
                    actor->target_tile_x = dx;
                    actor->target_tile_y = dy;
                }
            }

                if (create_actor_spell_effect(actor, item_slot, special, &action->action_state_flags) == 0) {
                return;
        }
        next_state = action->action_phase + 1;
        action->action_phase = next_state;
        return;
        }

        movement->velocity_z.v = 0;
        movement->velocity_y.v = 0;
        movement->velocity_x.v = 0;
        set_record_integer_tile_center(movement, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->unk_A4.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates = actor->pending_turn_updates - 1;
        action->unk_8C.address = metal_action_resume_address;
        actor->target_tile_y = 0;
        actor->target_tile_x = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case 1:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        action->action_phase++;
        play_sound_if_enabled(0x703);

    /* fallthrough */
    case 2:
        flags_2 = sprite->flags;
        if (flags_2 & SPRITE_OFFSCREEN) {
            next_state = action->action_phase + 1;
            action->action_timer = 0;
            action->action_phase = next_state;
            return;
        }
        if (sprite->frame_index == 2 && (flags_2 & SPRITE_ANIM_STEPPED)) {
            sprite->flags = flags_2 | SPRITE_ANIM_PAUSED;
            action->action_timer = 0x16;
        }
        if (sprite->frame_index < 2) {
            return;
        }
        timer_2 = action->action_timer - 1;
        action->action_timer = timer_2;
        if (timer_2 <= 0) {
            action->action_timer = 0;
            action->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (action->action_timer < 7) {
            return;
        }

        count = 0;
        do {
            s32 angle;
            s32 x;
            s32 y;
            s16 z;

            count++;
            angle = (rand() & 0xFF) | 0x80;
            x = (s16)((rand() & 0x7F) - 0x40);
            y = (s16)((rand() & 0x7F) - 0x40);
            z = (rand() & 0x7F) - 0x40;
            create_parent_return_effect(NODE_HEADER(action), 0, 0x00C0C0C0,
                          angle, x, y, z);
        } while ((u16)count < 5);
        return;

    case 3:
        if ((sprite->frame_index == 4 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            action->action_timer = 0x20;
            action->action_state_flags |= 0x80;
            action->action_phase++;
            count = 0;
            do {
                s32 brightness;

                count++;
                brightness = (rand() & 0xFF) | 0x80;
                spawn_parent_offset_random_motion_effect(NODE_HEADER(action), 0, 0x00C0C0C0,
                              brightness, 0, 0, 0);
            } while ((u16)count < 20);
        }
    /* fallthrough */
    case 4:
        {
            s16 timer;

            if ((g_dungeon_status.active_actor) == 0) {
                action->action_timer = 0;
            }
            timer = action->action_timer - 1;
            action->action_timer = timer;
            if (timer <= 0) {
                action->action_timer = 0;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
            }
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
            movement->velocity_z.v = 0;
            movement->velocity_y.v = 0;
            movement->velocity_x.v = 0;
            set_record_integer_tile_center(movement, sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != metal_frame_set_1) {
                u8 *animation_table;
                s32 direction;

                animation_table = metal_frame_set_1;
                sprite->frameTable = animation_table;
                direction = VIEW_DIRECTION(actor->facing);
                select_sprite_entry(sprite, animation_table[direction], 0);
            }
            if ((g_dungeon_status.active_actor) != 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            action->unk_8C.address = metal_action_resume_address;
            advance_status_timers(actor);
            actor->target_tile_y = 0;
            actor->target_tile_x = 0;
            actor->pending_turn_updates = actor->pending_turn_updates - 1;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        }
    }
}
