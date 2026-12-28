#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"

#include "dungeon/monster/blume.h"

#include "dungeon/monster/blume/fading_motion.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/state.h"


/* Process item use, spawn its visual effect, and finish the action when ready. */
/* Starts a targeted spell, emits randomly colored sprite particles during casting, then restores movement
 * and status. */
void cast_blume_targeted_spell(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *action_sprite, ActorRecord *actor_body)
{
    ActorAbility *ability;
    s16 use_player;
    ActorRecord *target_actor;
    s16 effect_count;
    s32 dim_channel;

    use_player = 0;
    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor_body->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor_body->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                use_player = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor_body->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                use_player = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor_body->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                use_player = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor_body->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            switch (actor_body->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor_body->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor_body->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor_body->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        }

        if (ability->id != 0) {
            SpriteFrameState *target_sprite;
            s32 target_player;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            target_player = use_player;
            if (target_player != 0) {
                target_actor = primary_actor_record;
                actor_body->creature.target = target_actor;
                target_sprite = NODE_HEADER(target_actor)->sprite;
                actor_body->creature.target_tile_x = target_sprite->tile_x;
                actor_body->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 item_id;

                item_id = ability->id;
                if (spell_definitions[item_id].aim == SPELL_AIM_TARGET) {
                    target_actor = actor_body->creature.target;
                    if (target_actor != 0) {
                        target_sprite = NODE_HEADER(target_actor)->sprite;
                        actor_body->creature.target_tile_x = target_sprite->tile_x;
                        actor_body->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 dx;
                    s32 dy;

                    actor_body->creature.target = scan_actor_along_heading(
                        actor_body, action_sprite->tile_x, action_sprite->tile_y,
                        actor_body->creature.facing, SPELL_CAST_SCAN_TILES);
                    dx = abs(actor_body->creature.target_tile_x);
                    dy = abs(actor_body->creature.target_tile_y);
                    actor_body->creature.target_tile_x = dx;
                    actor_body->creature.target_tile_y = dy;
                }
            }

            if (create_actor_spell_effect(actor_body, ability, use_player, &body->action_state_flags) == 0) {
                return;
            }
            body->action_phase++;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, action_sprite->tile_x, action_sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor_body);
        actor_body->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_monster_actions_with_special;
        actor_body->creature.target_tile_x = actor_body->creature.target_tile_y = 0;
        actor_body->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            action_sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        action_sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);

    /* fallthrough */
    case ACTOR_HELD_SPELL_RELEASE:
        effect_count = 0;
        dim_channel = 0x20;
        for (; effect_count < 1; effect_count++) {
            ObjectNodeHeader *effect_node;

            effect_node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (effect_node != 0) {
                BlumeFadingMotionBody *effect_data;
                SpriteFrameState *sprite;
                ObjectPosition *effect_pos;
                s32 dx;
                s32 dy;
                s32 color_bits;

                effect_data = NODE_BODY(effect_node);
                effect_data->ticks_left = 0x13;
                effect_data->unk_00 = 0;
                effect_node->update_callback = update_fading_motion_effect;
                register_node(effect_node, render_visible_sprite_chain);

                sprite = effect_node->sprite;
                sprite->tpage_abr = dim_channel;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                effect_pos = effect_node->position;
                effect_pos->x.w.i = motion->x.w.i;
                effect_pos->y.w.i = motion->y.w.i;
                effect_pos->z.w.i = motion->z.w.i;

                dx = (rand() & 0x3F) - 0x20;
                dy = (rand() & 0x3F) - 0x20;
                effect_pos->x.w.i += dx;
                effect_pos->y.w.i += dy;
                sprite->scale_x = ONE;
                sprite->scale_y = ONE;

                color_bits = rand() & 7;
                if (color_bits & 1) {
                    sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
                } else {
                    sprite->color.c.r = dim_channel;
                }
                if (color_bits & 2) {
                    sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
                } else {
                    sprite->color.c.g = dim_channel;
                }
                if (color_bits & 4) {
                    sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                } else {
                    sprite->color.c.b = dim_channel;
                }
                effect_data->initial_red = sprite->color.c.r;
                effect_data->initial_green = sprite->color.c.g;
                effect_data->initial_blue = sprite->color.c.b;
                sprite->clut = CLUT_ID(240, 503);
                sprite->flags |= SPRITE_OWN_CLUT;
                effect_data->sprite_part = blume_spell_effect_commands;
                sprite->source = &effect_data->sprite_part;
                effect_data->height = 8;
                effect_data->width = 4;
            }
        }

        if ((action_sprite->frame_index == 6 &&
             (action_sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (action_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        if ((action_sprite->frame_index == 9 &&
             (action_sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (action_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            action_sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x14;
            body->action_phase++;
            return;
        }
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (g_dungeon_status.active_actor == 0) {
            body->action_timer = 0;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            action_sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (!(action_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, action_sprite->tile_x, action_sprite->tile_y);
        if (action_sprite->frameTable != blume_direction_frames) {
            u8 *facing_frames;

            facing_frames = blume_direction_frames;
            SELECT_VIEW_FRAMES(action_sprite, facing_frames, actor_body->creature.facing);
            action_sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_monster_actions_with_special;
        advance_status_timers(actor_body);
        actor_body->creature.target_tile_x = actor_body->creature.target_tile_y = 0;
        actor_body->creature.pending_turn_updates--;
        actor_body->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    default:
        return;
    }
}
