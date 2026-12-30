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
#include "shared/spell_ids.h"
#include "dungeon/effect.h"

#define BLUME_SPELL_BRIGHT_MASK 7

/* The spell animation uses action_sprite->frame_index to release the effect and hold the pose. */
enum BlumeSpellFrame {
    BLUME_SPELL_RELEASE_FRAME = 6, /* Signal the waiting spell effect when the release frame begins */
    BLUME_SPELL_HOLD_FRAME = 9, /* Pause the animation and start the hold timer */
};

/* Runs Blume's spell action: casts the chosen ability, scatters randomly colored particles until the cast pose, then
 * stands again and ends the turn. */
void update_blume_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *action_sprite,
                             ActorRecord *actor_body) {
    ActorAbility *ability;
    s16 use_player;
    ActorRecord *target_actor;
    s16 effect_count;
    enum { BLUME_DIM_LEVEL = 0x20 };

    use_player = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor_body->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor_body->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                use_player = SPELL_CAST_COMBINED;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor_body->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                use_player = SPELL_CAST_COMBINED;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor_body->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                use_player = SPELL_CAST_COMBINED;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor_body->creature.abilities[0];
                break;
            default:
                ability = NULL;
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
                ability = NULL;
                break;
            }
        }

        if (ability->id != SPELL_NONE) {
            SpriteFrameState *target_sprite;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            if (use_player != SPELL_CAST_NORMAL) {
                target_actor = primary_actor_record;
                actor_body->creature.target = target_actor;
                target_sprite = NODE_HEADER(target_actor)->sprite;
                actor_body->creature.target_tile_x = target_sprite->tile_x;
                actor_body->creature.target_tile_y = target_sprite->tile_y;
            } else {
                if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                    target_actor = actor_body->creature.target;
                    if (target_actor != NULL) {
                        target_sprite = NODE_HEADER(target_actor)->sprite;
                        actor_body->creature.target_tile_x = target_sprite->tile_x;
                        actor_body->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 target_x;
                    s32 target_y;

                    actor_body->creature.target = scan_actor_along_heading(
                        actor_body, action_sprite->tile_x, action_sprite->tile_y,
                        actor_body->creature.facing, SPELL_CAST_SCAN_TILES);
                    target_x = abs(actor_body->creature.target_tile_x);
                    target_y = abs(actor_body->creature.target_tile_y);
                    actor_body->creature.target_tile_x = target_x;
                    actor_body->creature.target_tile_y = target_y;
                }
            }

            if (create_actor_spell_effect(actor_body, ability, use_player, &body->action_state_flags) == NULL) {
                return;
            }
            body->action_phase++;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, action_sprite->tile_x, action_sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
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
        for (; effect_count < 1; effect_count++) {
            ObjectNodeHeader *effect_node;

            effect_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (effect_node != NULL) {
                BlumeFadingMotionBody *effect_data;
                SpriteFrameState *sprite;
                ObjectPosition *effect_pos;
                s32 offset_x;
                s32 offset_y;
                s32 color_bits;

                effect_data = NODE_BODY(effect_node);
                effect_data->ticks_left = 19;
                effect_data->unk_00 = 0;
                effect_node->update_callback = update_fading_motion_effect;
                register_node(effect_node, draw_visible_sprite_chain);

                sprite = effect_node->sprite;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                effect_pos = effect_node->position;
                effect_pos->x.w.i = motion->x.w.i;
                effect_pos->y.w.i = motion->y.w.i;
                effect_pos->z.w.i = motion->z.w.i;

                offset_x = (rand() & 0x3F) - 0x20;
                offset_y = (rand() & 0x3F) - 0x20;
                effect_pos->x.w.i += offset_x;
                effect_pos->y.w.i += offset_y;
                sprite->scale_x = ONE;
                sprite->scale_y = ONE;

                color_bits = rand() & BLUME_SPELL_BRIGHT_MASK;
                if (color_bits & 1) {
                    sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
                } else {
                    sprite->color.c.r = BLUME_DIM_LEVEL;
                }
                if (color_bits & 2) {
                    sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
                } else {
                    sprite->color.c.g = BLUME_DIM_LEVEL;
                }
                if (color_bits & 4) {
                    sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                } else {
                    sprite->color.c.b = BLUME_DIM_LEVEL;
                }
                effect_data->initial_red = sprite->color.c.r;
                effect_data->initial_green = sprite->color.c.g;
                effect_data->initial_blue = sprite->color.c.b;
                sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
                sprite->flags |= SPRITE_OWN_CLUT;
                effect_data->sprite_part = blume_spell_effect_commands;
                sprite->source = &effect_data->sprite_part;
                effect_data->height = 8;
                effect_data->width = 4;
            }
        }

        if ((action_sprite->frame_index == BLUME_SPELL_RELEASE_FRAME &&
             (action_sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (action_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        if ((action_sprite->frame_index == BLUME_SPELL_HOLD_FRAME &&
             (action_sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (action_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            action_sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 20;
            body->action_phase++;
            return;
        }
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (g_dungeon_status.active_actor == NULL) {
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
            SELECT_VIEW_FRAMES(action_sprite, blume_direction_frames, actor_body->creature.facing);
            action_sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (g_dungeon_status.active_actor != NULL) {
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
