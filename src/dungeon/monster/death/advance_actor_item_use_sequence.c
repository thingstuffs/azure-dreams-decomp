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
#include "dungeon/monster/death/actor_status_flags_g00165.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/monster/death_frames.h"
#include "shared/actor_action_flags.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum DeathSpellPhase {
    DEATH_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    DEATH_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    DEATH_SPELL_GATHER = 2, /* hold frame 2 for 22 ticks and draw particles in; off screen go on at once */
    DEATH_SPELL_RELEASE = 3, /* at frame 5 let the spell go with a burst of particles */
    DEATH_SPELL_HOLD = 4, /* hold that frame for 20 ticks, or until the frames or the spell end */
    DEATH_SPELL_FINISH = 5, /* wait until the spell has ended, then end the pose and give control back */
};

/* Advances an actor's item-use sequence, animation, and particle effects. */
/* Starts a targeted spell, emits returning particles and a 20-particle burst, then restores the actor's
 * idle state. */
void cast_death_targeted_spell(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorAbility *ability;
    s16 on_player;
    u16 i;
    s32 saved_motion;
    SpriteFrameState *target_sprite;
    ObjectNodeHeader *node;
    DeathShrinkFadeBody *fade;
    ObjectPosition *fade_position;
    SpriteFrameState *fade_sprite;

    on_player = 0;
    switch (body->action_phase) {
    case DEATH_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                on_player = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                on_player = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                on_player = 1;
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
        if (ability->id != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (on_player != 0) {
                actor->creature.target = primary_actor_record;
                target_sprite = NODE_HEADER(actor->creature.target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                if (actor->creature.target != NULL) {
                    target_sprite = NODE_HEADER(actor->creature.target)->sprite;
                    actor->creature.target_tile_x = target_sprite->tile_x;
                    actor->creature.target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->creature.target = scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing, SPELL_CAST_SCAN_TILES);
                actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
            }
            if (create_actor_spell_effect(actor, ability, on_player, &body->action_state_flags) == 0) {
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
        body->action_callback.handler = dispatch_death_actions;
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
        if (sprite->frame_index == 2 && (sprite->flags & SPRITE_ANIM_STEPPED)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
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
        if (body->action_timer >= 7) {
            for (i = 0; i < 5; i++) {
                create_parent_return_effect(NODE_HEADER(body), 0, 0xC0C0C0, (rand() & 0xFF) | 0x80, (rand() & 0x7F) - 0x40,
                                            (rand() & 0x7F) - 0x40, (rand() & 0x7F) - 0x40);
            }
        }
        if (!(body->action_timer & 1) || body->action_timer < 0x13) {
            return;
        }
        node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (node == NULL) {
            return;
        }
        fade = NODE_BODY(node);
        fade->ticks_left = 0x19;
        fade->duration = 0x19;
        node->update_callback = update_shrinking_fading_death_effect;
        register_node(node, project_sprite_chain);
        fade_position = node->position;
        fade_position->x.w.i = motion->x.w.i;
        fade_position->y.w.i = motion->y.w.i;
        fade_position->z.w.i = motion->z.w.i - 0x60;
        fade_sprite = node->sprite;
        fade->sprite_source = death_spell_effect_sprite_source;
        fade_sprite->source = &fade->sprite_source;
        fade_sprite->tpage_abr = BLEND_SUBTRACT;
        fade_sprite->scale_x = fade_sprite->scale_y = 0x32C8;
        fade_sprite->depth_bias = 0x64;
        fade_sprite->color.word = 0;
        fade_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        fade->base_red = fade->base_green = fade->base_blue = 0x80;
        return;
    case DEATH_SPELL_RELEASE:
        if ((sprite->frame_index == 5 && (sprite->flags & SPRITE_ANIM_STEPPED)) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x14;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            body->action_phase++;
            for (i = 0; i < 20; i++) {
                spawn_parent_offset_random_motion_effect(NODE_HEADER(body), 0, 0xC0C0C0, (rand() & 0xFF) | 0x80, 0, 0, 0);
            }
        }
        return;
    case DEATH_SPELL_HOLD:
        if (g_dungeon_status.active_actor == 0) {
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
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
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
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_death_actions;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    }
}
