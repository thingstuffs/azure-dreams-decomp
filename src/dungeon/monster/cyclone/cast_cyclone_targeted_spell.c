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
#include "shared/spell_ids.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum CycloneSpellPhase {
    CYCLONE_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    CYCLONE_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    CYCLONE_SPELL_SHRINK = 2, /* shrink, then take the whirl frames */
    CYCLONE_SPELL_GROW = 3, /* grow to full size, then let the spell go */
    CYCLONE_SPELL_HOLD = 4, /* hold for five ticks */
    CYCLONE_SPELL_FADE_OUT = 5, /* fade out */
    /* Restore colour after eight ticks or sooner off screen. Restore full size and return control when the spell
     * ends. */
    CYCLONE_SPELL_FINISH = 6,
};

/* Starts the selected spell, shrinks and swaps the sprite, fades it out, then restores its appearance and
 * movement. */
void update_cyclone_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    SVECTOR offset;
    s16 combined_cast;
    ActorAbility *ability;
    SpriteFrameState *target_sprite;
    SpriteBundle **sprite_bundle;
    SpriteFrameGroup *groups;
    AnimationFrameEntry *selected_frame;

    combined_cast = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case CYCLONE_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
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
                ability = NULL;
                break;
            }
        }
        if (ability->id != SPELL_NONE) {
            ActorRecord *target;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (combined_cast != SPELL_CAST_NORMAL) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                target = actor->creature.target;
                if (target != NULL) {
                    target_sprite = NODE_HEADER(target)->sprite;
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
            if (create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags) == NULL) {
                return;
            }
            create_actor_linked_effect(actor);

            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_cyclone_turn;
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
            sprite->scale_x = sprite->scale_y = sprite->scale_y - 0x100;
            return;
        }

        body->action_work.effect_node = create_directional_render_object(body, position, sprite);

        sprite_bundle = sprite->animation_resource;
        groups = (*sprite_bundle)->parts.list.groups;
        selected_frame =
            groups[cyclone_view_direction_entries[VIEW_DIRECTION(actor->creature.facing)]].entries;

        sprite->frame_entry = selected_frame;

        sprite->source = selected_frame->source.commands;
        offset.vx = offset.vy = offset.vz = 0;
        if (get_sprite_attachment_offset(
                sprite->source, sprite, &offset, 0) != NULL) {
            s16 height_offset;

            position->x.w.i += offset.vx;
            position->y.w.i += offset.vy;
            height_offset = offset.vz;
            body->tail.scratch.cyclone.offset = height_offset;
            body->height_offset.parts.high =
                position->z.w.i - actor->creature.ground_height +
                height_offset / 2;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        SELECT_VIEW_FRAMES(sprite, cyclone_fade_direction_frames, actor->creature.facing);
        sprite->scale_x = sprite->scale_y = ONE / 2;

        body->tail.scratch.cyclone.timer = 8;
        body->action_phase++;
        return;

    case CYCLONE_SPELL_GROW:
        body->tail.scratch.cyclone.timer--;
        if (body->tail.scratch.cyclone.timer >= 0) {
            sprite->scale_x = sprite->scale_y = sprite->scale_y + 0x100;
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
        body->tail.scratch.cyclone.saved_color = sprite->color.word;
        body->tail.scratch.cyclone.saved_tpage = sprite->tpage_abr;
        body->tail.scratch.cyclone.saved_clut = sprite->clut;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);

        body->tail.scratch.cyclone.timer = 9;
        body->action_phase++;
        return;

    case CYCLONE_SPELL_FADE_OUT:
        if (--body->tail.scratch.cyclone.timer <= 0) {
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

        body->tail.scratch.cyclone.timer = 8;
        body->action_phase++;
        return;

    case CYCLONE_SPELL_FINISH:
        body->tail.scratch.cyclone.timer--;
        if (body->tail.scratch.cyclone.timer > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        if (body->action_work.effect_node != NULL) {
            ObjectNodeHeader *child;
            s32 removal_flags;
            u32 child_flags;

            removal_flags = object_removal_flags;
            body->tail.scratch.cyclone.correction_count = 0;
            body->action_data.height = 0;
            body->height_offset.value = 0;
            child = body->action_work.effect_node;
            child_flags = child->flags | NODE_REMOVE;
            object_removal_flags = removal_flags | OBJECT_REMOVE_PENDING;
            child->flags = child_flags;
            body->action_work.effect_node = NULL;
        }
        actor->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
        sprite->clut = body->tail.scratch.cyclone.saved_clut;
        sprite->color.word = body->tail.scratch.cyclone.saved_color;
        sprite->tpage_abr = body->tail.scratch.cyclone.saved_tpage;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        if (sprite->frameTable != cyclone_move_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, cyclone_move_direction_frames, actor->creature.facing);
        }

        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_cyclone_turn;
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
