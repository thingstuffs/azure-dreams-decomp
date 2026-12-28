#include "engine/texture/sprite_part_list.h"
#include "shared/animation_views.h"
#include "dungeon/monster/cyclone_frames.h"
#include "dungeon/effect/screen.h"
#include "shared/audio_commands.h"
#include "dungeon/monster/cyclone.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "sdk/libc.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/globals.h"



/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum CycloneSpellPhase {
    CYCLONE_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    CYCLONE_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    CYCLONE_SPELL_SHRINK = 2, /* shrink, then take the whirl frames */
    CYCLONE_SPELL_GROW = 3, /* grow to full size, then let the spell go */
    CYCLONE_SPELL_HOLD = 4, /* hold for five ticks */
    CYCLONE_SPELL_FADE_OUT = 5, /* fade out */
    CYCLONE_SPELL_FINISH = 6, /* take the colour back after eight ticks; when the spell has ended, take the size back and give control back */
};

/* Updates an actor effect through shrinking, fading, and restoring its sprite. */
/* Starts the selected spell, shrinks and swaps the sprite, fades it out, then restores its appearance and
 * movement. */
void cast_cyclone_targeted_spell(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR offset;
    s16 is_special;
    ActorAbility *ability;
    u8 state;
    s16 timer;
    SpriteFrameState *target_sprite;
    ActorRecord *main_actor;
    void *child;
    SpriteBundle **frame_groups;
    SpriteFrameGroup *frame_table;
    AnimationFrameEntry *selected_frame;

    state = body->action_phase;
    is_special = 0;
    switch (state) {
    case CYCLONE_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            s32 effect_kind;

            effect_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (effect_kind) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            s32 effect_kind;

            effect_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (effect_kind) {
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
            ActorRecord *effect;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (is_special != 0) {
                effect = primary_actor_record;
                actor->creature.target = effect;
                target_sprite = NODE_HEADER(effect)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                effect = actor->creature.target;
                if (effect != 0) {
                    target_sprite = NODE_HEADER(effect)->sprite;
                    actor->creature.target_tile_x = target_sprite->tile_x;
                    actor->creature.target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->creature.target = scan_actor_along_heading(
                    actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->creature.facing,
                    SPELL_CAST_SCAN_TILES);
                actor->creature.target_tile_x =
                    abs(actor->creature.target_tile_x);
                actor->creature.target_tile_y =
                    abs(actor->creature.target_tile_y);
            }
            if (create_actor_spell_effect(actor, ability, is_special, &body->action_state_flags) == 0) {
                return;
            }
            create_actor_linked_effect(actor);

            body->action_phase++;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        main_actor = primary_actor_record;
        g_dungeon_status.active_actor = 0;
        main_actor->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_cyclone_actions;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case CYCLONE_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->tail.scratch.cyclone.timer = 8;
        body->action_phase++;

    /* fallthrough */
    case CYCLONE_SPELL_SHRINK:
        body->tail.scratch.cyclone.timer--;
        if (body->tail.scratch.cyclone.timer > 0) {
            u16 scale;

            scale = sprite->scale_y - 0x100;
            sprite->scale_x = sprite->scale_y = scale;
            return;
        }

        body->action_work.effect_node = create_directional_render_object(body, motion, sprite);

        frame_groups = sprite->animation_resource;
        frame_table = (*frame_groups)->parts.list.groups;
        selected_frame =
            frame_table[cyclone_view_direction_entries[VIEW_DIRECTION(actor->creature.facing)]].entries;

        sprite->frame_entry = selected_frame;

        sprite->source = selected_frame->source.commands;
        offset.vx = offset.vy = offset.vz = 0;
        if (get_sprite_attachment_offset(
                sprite->source, sprite, &offset, 0) != 0) {
            s16 height_offset;

            motion->x.w.i += offset.vx;
            motion->y.w.i += offset.vy;
            height_offset = offset.vz;
            body->tail.scratch.cyclone.offset = height_offset;
            body->height_offset.parts.high =
                motion->z.w.i - actor->creature.ground_height +
                height_offset / 2;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        SELECT_VIEW_FRAMES(sprite, cyclone_fade_direction_frames, actor->creature.facing);
        sprite->scale_x = sprite->scale_y = ONE / 2;

        timer = 8;
        body->tail.scratch.cyclone.timer = timer; body->action_phase++;
        return;

    case CYCLONE_SPELL_GROW:
        body->tail.scratch.cyclone.timer--;
        if (body->tail.scratch.cyclone.timer >= 0) {
            u16 scale;

            scale = sprite->scale_y + 0x100;
            sprite->scale_x = sprite->scale_y = scale;
            body->height_offset.parts.high += body->tail.scratch.cyclone.offset >> 4;
            return;
        }
        body->tail.scratch.cyclone.timer = 4;
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        body->action_phase++;
        return;

    case CYCLONE_SPELL_HOLD:
        body->tail.scratch.cyclone.timer--;
        if (body->tail.scratch.cyclone.timer >= 0) {
            return;
        }
        timer = 9;
        body->tail.scratch.cyclone.saved_color = sprite->color.word;
        body->tail.scratch.cyclone.saved_tpage = sprite->tpage_abr;
        body->tail.scratch.cyclone.saved_clut = sprite->clut;
        sprite->clut -= CLUT_ROWS(2);

        body->tail.scratch.cyclone.timer = timer; body->action_phase++;
        return;

    case CYCLONE_SPELL_FADE_OUT:
        timer = --body->tail.scratch.cyclone.timer;
        if (timer <= 0) {
            return;
        }
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->color.c.r -= sprite->color.c.r / body->tail.scratch.cyclone.timer;
        sprite->color.c.g -= sprite->color.c.g / body->tail.scratch.cyclone.timer;
        sprite->color.c.b -= sprite->color.c.b / body->tail.scratch.cyclone.timer;
        if (body->tail.scratch.cyclone.timer != 1) {
            return;
        }

        timer = 8;
        body->tail.scratch.cyclone.timer = timer; body->action_phase++;
        return;

    case CYCLONE_SPELL_FINISH:
        body->tail.scratch.cyclone.timer--;
        if (body->tail.scratch.cyclone.timer > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        child = body->action_work.effect_node;
        if (child != 0) {
            ObjectNodeHeader *active_child;
            s32 pool_flags;
            u32 child_flags;

            pool_flags = object_removal_flags;
            body->tail.scratch.cyclone.correction_count = 0;
            body->action_data.height = 0;
            body->height_offset.value = 0;
            active_child = body->action_work.effect_node;
            child_flags = ~active_child->flags;
            child_flags &= ~NODE_REMOVE;
            child_flags = ~child_flags;
            object_removal_flags = pool_flags | OBJECT_REMOVE_PENDING;
            active_child->flags = child_flags;
            body->action_work.effect_node = 0;
        }
        actor->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
        sprite->clut = body->tail.scratch.cyclone.saved_clut;
        sprite->color.word = body->tail.scratch.cyclone.saved_color;
        sprite->tpage_abr = body->tail.scratch.cyclone.saved_tpage;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        if (sprite->frameTable != cyclone_move_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, cyclone_move_direction_frames, actor->creature.facing);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_cyclone_actions;
        sprite->scale_x = sprite->scale_y = ONE;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    /* fallthrough */
    default:
        return;
    }
}
