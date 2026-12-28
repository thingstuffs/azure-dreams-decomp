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
#include "dungeon/actor/state_ids.h"



/* Updates an item action, its animation, particle effects, and completion state. */
/* Starts a targeted spell with returning particles and a 20-particle burst, then restores idle after a
 * 32-tick wait. */
void update_metal_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorAbility *ability;
    s16 special;
    u16 count;
    u8 state;
    ActorRecord *target;
    u16 sprite_flags;

    special = 0;
    state = body->action_phase;
    if (state > ACTOR_CHARGED_SPELL_FINISH) {
        return;
    }
    switch (state) {
    case ACTOR_CHARGED_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        }

        if (ability->id != 0) {
            SpriteFrameState *item_id;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (special != 0) {
                target = primary_actor_record;
                actor->creature.target = target;
                item_id = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = item_id->tile_x;
                actor->creature.target_tile_y = item_id->tile_y;
            } else {
                if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != 0) {
                        item_id = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = item_id->tile_x;
                        actor->creature.target_tile_y = item_id->tile_y;
                    }
                } else {
                    s32 dx;
                    s32 dy;

                    actor->creature.target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    dx = abs(actor->creature.target_tile_x);
                    dy = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = dx;
                    actor->creature.target_tile_y = dy;
                }
            }

            if (create_actor_spell_effect(actor, ability, special, &body->action_state_flags) == 0) {
                return;
            }
            body->action_phase++;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_monster_actions_without_special;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_CHARGED_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);

    /* fallthrough */
    case ACTOR_CHARGED_SPELL_CHARGE:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0; body->action_phase++;
            return;
        }
        if (sprite->frame_index == 2 && (sprite_flags & SPRITE_ANIM_STEPPED)) {
            sprite->flags = sprite_flags | SPRITE_ANIM_PAUSED;
            body->action_timer = 0x16;
        }
        if (sprite->frame_index < 2) {
            return;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            body->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer < 7) {
            return;
        }

        for (count = 0; count < 5; count++) {
            s32 angle;
            s32 x;
            s32 y;
            s16 z;

            angle = (rand() & 0xFF) | 0x80;
            x = (s16)((rand() & 0x7F) - 0x40);
            y = (s16)((rand() & 0x7F) - 0x40);
            z = (rand() & 0x7F) - 0x40;
            create_parent_return_effect(NODE_HEADER(body), 0, 0x00C0C0C0,
                          angle, x, y, z);
        }
        return;

    case ACTOR_CHARGED_SPELL_RELEASE:
        if ((sprite->frame_index == 4 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x20;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            body->action_phase++;
            for (count = 0; count < 20; count++) {
                s32 brightness;

                brightness = (rand() & 0xFF) | 0x80;
                spawn_parent_offset_random_motion_effect(NODE_HEADER(body), 0, 0x00C0C0C0,
                              brightness, 0, 0, 0);
            }
        }
    /* fallthrough */
    case ACTOR_CHARGED_SPELL_FINISH:
        {
            if (g_dungeon_status.active_actor == 0) {
                body->action_timer = 0;
            }
            body->action_timer--;
            if (body->action_timer <= 0) {
                body->action_timer = 0;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
            }
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != metal_direction_frames) {
                u8 *animation_table;

                animation_table = metal_direction_frames;
                SELECT_VIEW_FRAMES(sprite, animation_table, actor->creature.facing);
            }
            if (g_dungeon_status.active_actor != 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_callback.handler = dispatch_monster_actions_without_special;
            advance_status_timers(actor);
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.pending_turn_updates--;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        }
    }
}
