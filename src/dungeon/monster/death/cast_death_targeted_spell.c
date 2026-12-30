#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death/death_sleep_and_mp_recovery.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/monster/death_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/spell_ids.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum DeathSpellPhase {
    DEATH_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    DEATH_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    DEATH_SPELL_GATHER = 2, /* hold frame 2 for 22 ticks and draw particles in; off screen go on at once */
    /* Release the spell with a burst of 20 particles on entering frame 5, at animation end or off screen. */
    DEATH_SPELL_RELEASE = 3,
    /* Hold for up to 20 ticks. Resume sooner if the spell or animation ends or Death goes off screen. */
    DEATH_SPELL_HOLD = 4,
    DEATH_SPELL_FINISH = 5, /* when the frames end, stand again; once the spell has ended, give control back */
};

#define COPY_SPELL_TARGET_TILE(caster, target_sprite) { \
    (target_sprite) = NODE_HEADER((caster)->creature.target)->sprite; \
    (caster)->creature.target_tile_x = (target_sprite)->tile_x; \
    (caster)->creature.target_tile_y = (target_sprite)->tile_y; \
}

/* Sprite frame cues for Death to gather particles and release the spell. */
enum DeathSpellFrame {
    DEATH_SPELL_GATHER_FRAME = 2, /* Hold the frame while particles move toward Death */
    DEATH_SPELL_RELEASE_FRAME = 5, /* Pause the pose, release the spell and send the particles out */
};

/* Starts a targeted spell, emits returning particles and a 20-particle burst, then restores the actor's
 * idle state. */
void update_death_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    ActorAbility *ability;
    s16 combined_cast;
    u16 i;
    s32 saved_motion;
    SpriteFrameState *target_sprite;
    ObjectNodeHeader *node;
    DeathShrinkFadeBody *fade;
    ObjectPosition *fade_position;
    SpriteFrameState *fade_sprite;

    combined_cast = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case DEATH_SPELL_CAST:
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
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (combined_cast != SPELL_CAST_NORMAL) {
                actor->creature.target = primary_actor_record;
                COPY_SPELL_TARGET_TILE(actor, target_sprite);
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                if (actor->creature.target != NULL) {
                    COPY_SPELL_TARGET_TILE(actor, target_sprite);
                }
            } else {
                actor->creature.target = scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y,
                                                                  actor->creature.facing, SPELL_CAST_SCAN_TILES);
                actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
            }
            if (create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags) != NULL) {
                body->action_phase++;
            }
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_death_turn;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    case DEATH_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
        /* fallthrough */
    case DEATH_SPELL_GATHER:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        if (sprite->frame_index == DEATH_SPELL_GATHER_FRAME && (sprite->flags & SPRITE_ANIM_STEPPED)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 22;
        }
        if (sprite->frame_index < DEATH_SPELL_GATHER_FRAME) {
            return;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            body->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer >= 7) {
            for (i = 0; i < 5; i++) {
                create_parent_return_effect(NODE_HEADER(body), 0, COLOR_BRIGHT_GRAY, (rand() & 0xFF) | 0x80,
                                            (rand() & 0x7F) - 0x40, (rand() & 0x7F) - 0x40, (rand() & 0x7F) - 0x40);
            }
        }
        if (!(body->action_timer & 1) || body->action_timer < 19) {
            return;
        }
        node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (node == NULL) {
            return;
        }
        fade = NODE_BODY(node);
        fade->ticks_left = 25;
        fade->duration = 25;
        node->update_callback = update_shrinking_fading_death_effect;
        register_node(node, project_sprite_chain);
        fade_position = node->position;
        fade_position->x.w.i = position->x.w.i;
        fade_position->y.w.i = position->y.w.i;
        fade_position->z.w.i = position->z.w.i - 96;
        fade_sprite = node->sprite;
        fade->sprite_source = death_spell_effect_sprite_source;
        fade_sprite->source = &fade->sprite_source;
        fade_sprite->tpage_abr = BLEND_SUBTRACT;
        fade_sprite->scale_x = fade_sprite->scale_y = 0x32C8;
        fade_sprite->depth_bias = 100;
        fade_sprite->color.word = 0;
        fade_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        fade->base_red = fade->base_green = fade->base_blue = COLOR_NEUTRAL_LEVEL;
        return;
    case DEATH_SPELL_RELEASE:
        if ((sprite->frame_index == DEATH_SPELL_RELEASE_FRAME && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 20;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            body->action_phase++;
            for (i = 0; i < 20; i++) {
                spawn_parent_offset_random_motion_effect(NODE_HEADER(body), 0, COLOR_BRIGHT_GRAY,
                                                         (rand() & 0xFF) | 0x80, 0, 0, 0);
            }
        }
        return;
    case DEATH_SPELL_HOLD:
        if (g_dungeon_status.active_actor == NULL) {
            body->action_timer = 0;
        }
        body->action_timer--;
        if (body->action_timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_timer = 0;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;
    case DEATH_SPELL_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != death_direction_frames) {
            sprite->frameTable = death_direction_frames;
            select_sprite_entry(sprite, death_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 2);
            sprite->frame_ticks = 1;
            saved_motion = body->action_data.height;
            body->action_data.halves.high = 0;
            body->tail.scratch.death.unk_B8 = 0;
            body->tail.scratch.death.velocity = 0;
            body->tail.scratch.death.acceleration = 0;
            body->tail.scratch.death.saved_motion = saved_motion;
        }
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_death_turn;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    }
}
