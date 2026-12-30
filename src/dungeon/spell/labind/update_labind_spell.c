#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/actor_property_flags.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
/* Targeted effect movement, particle spawning, sprite growth, and fading. */
#include "shared/sprite_frame_state.h"
#include "dungeon/spell/labind.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/growing_target_burst.h"
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/effect/spell_effect.h"

#include "shared/sprite_source.h"
#include "shared/spell_ids.h"

/* The module's entry pointer, the first word of its read-only data. The phase table of the switch below
 * follows it, and then the code. */
void (*const labind_entry)(TimedSpellBody *, ObjectPosition *) = update_labind_spell;

/* TimedSpellBody.effect.phase of LaBind, which tries to paralyse a target of the wind element. */
enum ParalysisSpellPhase {
    PARALYSIS_SPELL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim */
    PARALYSIS_SPELL_FLY = 1, /* fly for eight ticks, then create the burst and, with a target, the ripple */
    PARALYSIS_SPELL_GROW = 2, /* wait ten ticks; without a target go to WAIT_PARTS */
    PARALYSIS_SPELL_HOLD = 3, /* hold it for 20 ticks, then try to paralyse a target of the wind element */
    PARALYSIS_SPELL_FADE = 4, /* wait ten ticks */
    PARALYSIS_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* GrowingTargetBurstBody.state controls each LaBind burst sprite. */
enum LabindBurstState {
    LABIND_BURST_GROW = 0, /* Grow and reset the sprite scale until its timer runs out */
    LABIND_BURST_FADE = 1, /* Dim the sprite and remove it near black */
};

/* The LaBind spell: flies to the target ahead, or bursts on the caster's tile if there is none; tries to paralyze a
 * wind-element target unless a mirror reflects it, then waits for its parts to end. */
void update_labind_spell(TimedSpellBody *effect_state, ObjectPosition *motion) {
    ActorRecord *actor;
    SpriteFrameState *actor_sprite;
    ActorRecord *target_actor;
    s16 spell_range;
    s32 corner;
    SpriteFrameState *target_or_burst_sprite;
    ObjectNodeHeader *actor_header;
    void *body;
    GrowingTargetBurstBody *child_state;
    s32 phase;

    actor = effect_state->effect.caster;
    phase = effect_state->effect.phase;
    actor_sprite = NODE_HEADER(actor)->sprite;
    effect_state->ticks_left--;

    actor_header = NODE_HEADER(actor);
    switch (phase) {
    case PARALYSIS_SPELL_WAIT_RELEASE:
        if ((effect_state->effect.context[0] & ACTION_SPELL_RELEASED) == 0) {
            break;
        }

        spell_range = get_spell_range(SPELL_LABIND);
        target_actor = scan_actor_along_heading(actor,
                                                actor_sprite->tile_x,
                                                actor_sprite->tile_y,
                                                actor->creature.facing, spell_range);
        actor->creature.target = target_actor;
        if (target_actor == NULL) {
            actor->creature.target_tile_x = actor_sprite->tile_x;
            actor->creature.target_tile_y = actor_sprite->tile_y;
        } else {
            target_or_burst_sprite = NODE_HEADER(target_actor)->sprite;
            actor->creature.target_tile_x = target_or_burst_sprite->tile_x;
            actor->creature.target_tile_y = target_or_burst_sprite->tile_y;
        }

        motion->x.w.i = actor_header->position->x.w.i;
        motion->y.w.i = actor_header->position->y.w.i;
        motion->z.w.i = actor_header->position->z.w.i;
        effect_state->ticks_left = 8;
        motion->velocity_x.w.i = distance_to_tile_center(actor->creature.target_tile_x, (u16)motion->x.w.i);
        motion->velocity_x.v /= effect_state->ticks_left;
        motion->velocity_y.w.i = distance_to_tile_center(actor->creature.target_tile_y, (u16)motion->y.w.i);
        motion->velocity_y.v /= effect_state->ticks_left;
        motion->velocity_z.w.i =
            sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, actor_header->position->z.w.i - 48) -
            motion->z.w.i;
        motion->velocity_z.v /= effect_state->ticks_left;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect_state->effect.phase++;
        break;

    case PARALYSIS_SPELL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (effect_state->ticks_left > 0) {
            break;
        }
        for (corner = 3; corner >= 0; corner--) {
            ObjectNodeHeader *burst_obj;
            SpriteSourceEntry *entry;
            s32 center_coord;
            s32 corner_coord;
            ObjectPosition *burst_position;

            burst_obj = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (burst_obj != NULL) {
                u16 sprite_flags;

                register_node(burst_obj, project_sprite_chain);
                target_or_burst_sprite = burst_obj->sprite;
                burst_position = burst_obj->position;
                burst_obj->update_callback = grow_and_fade_target_burst_sprite;
                center_coord = motion->x.w.i;
                body = NODE_BODY(burst_obj);
                if (corner >> 1) {
                    corner_coord = center_coord - 16;
                } else {
                    corner_coord = center_coord + 16;
                }
                burst_position->x.w.i = corner_coord;
                burst_position = burst_obj->position;
                center_coord = motion->y.w.i;
                if ((corner & 1) == 0) {
                    burst_position->y.w.i = center_coord + 16;
                } else {
                    burst_position->y.w.i = center_coord - 16;
                }
                burst_obj->position->z.v =
                    motion->z.v - WORLD_UNITS(16);
                target_or_burst_sprite->scale_y = ONE * 3 / 4;
                target_or_burst_sprite->tpage_abr = BLEND_ADD_QUARTER;

                sprite_flags = target_or_burst_sprite->flags;
                target_or_burst_sprite->frame_entry = ribbon_sprite_entries;
                target_or_burst_sprite->scale_x = 0;
                target_or_burst_sprite->color.word = COLOR_BRIGHT_GRAY;
                sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                target_or_burst_sprite->flags = sprite_flags;
                entry = target_or_burst_sprite->frame_entry;
                target_or_burst_sprite->source = entry->source;
                target_or_burst_sprite->frame_index = 0;
                target_or_burst_sprite->frame_ticks = 0;
                child_state = body;
                child_state->parent_effect = effect_state;
                child_state->timer =
                    actor->creature.target ? 32 : 10;
                child_state->state = LABIND_BURST_GROW;
            }
        }
        if (actor->creature.target != NULL) {
            ObjectNodeHeader *impact_obj;
            impact_obj = alloc_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (impact_obj != NULL) {
                GrowingTargetRipple *ripple;
                u16 effect_y;
                u16 effect_z;
                s32 duration;
                register_node(impact_obj, draw_rippled_screen_strips);
                impact_obj->update_callback = ramp_screen_ripple_brightness;
                body = NODE_BODY(impact_obj);
                ripple = body;
                ripple->position.vx = motion->x.w.i;
                effect_y = motion->y.w.i;
                ripple->position.vy = effect_y;
                effect_z = motion->z.w.i;
                ripple->unk_12 = 1;
                ripple->brightness = -64;
                duration = 40;
                ripple->position.vz = effect_z;
                ripple->spell = effect_state;
                ripple->ticks_left = duration;
            }
        }
        effect_state->ticks_left = 10;
        effect_state->effect.phase++;
        break;

    case PARALYSIS_SPELL_GROW:
        if (effect_state->ticks_left > 0) {
            break;
        }
        if (actor->creature.target == NULL) {
            effect_state->ticks_left = 8;
            effect_state->effect.phase = PARALYSIS_SPELL_WAIT_PARTS;
            break;
        }
        effect_state->ticks_left = 20;
        effect_state->effect.phase++;
        break;

    case PARALYSIS_SPELL_HOLD:
        if (effect_state->ticks_left > 0) {
            break;
        }
        if (actor->creature.target != NULL &&
            try_reflect_spell_with_mirror(actor->creature.target, ACTOR_ELEMENT_FIRE, actor) == 0 &&
            (actor->creature.target->creature.property_flags & ACTOR_ELEMENT_WIND) != 0) {
            try_apply_paralysis_effect(
                actor->creature.target,
                current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL ? 0xFF : 0x10,
                2);
        }
        effect_state->ticks_left = 10;
        effect_state->effect.phase++;
        break;

    case PARALYSIS_SPELL_FADE:
        if (effect_state->ticks_left > 0) {
            break;
        }
        effect_state->ticks_left = 4;
        effect_state->effect.phase++;
        break;

    case PARALYSIS_SPELL_WAIT_PARTS:
        if (effect_state->particle_flags & SPELL_PART_ALIVE) {
            effect_state->particle_flags &= ~SPELL_PART_ALIVE;
        } else {
            if (effect_state->ticks_left <= 0) {
                g_dungeon_status.active_actor = NULL;
                NODE_MARK_REMOVE(effect_state);
                break;
            }
        }
    }
}

/* Grows one of the four burst sprites, then fades it and removes it. */
void grow_and_fade_target_burst_sprite(GrowingTargetBurstBody *burst, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite) {
    *&burst->parent_effect->particle_flags |= SPELL_PART_ALIVE;
    burst->timer--;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & SPRITE_ANIM_DONE) {
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
    }

    switch ((s16)burst->state) {
    case LABIND_BURST_GROW:
        sprite->scale_x += ONE / 8;
        sprite->scale_y += ONE / 8;
        if (sprite->scale_y >= ONE * 7 / 4) {
            sprite->scale_x = ONE * 3 / 4;
            sprite->scale_y = ONE * 3 / 2;
            burst->scale_reset_state = 0;
            sprite->color.word = COLOR_NEUTRAL;
        }
        if ((s16)burst->timer <= 0) {
            burst->state++;
        }
        break;
    case LABIND_BURST_FADE:
        if ((u8)sprite->color.word < 9) {
            sprite->color.word = 0;
            NODE_MARK_REMOVE(burst);
        } else {
            sprite->color.word += 0xFFEFEFF0;
        }
        break;
    }
}

/* Brightens the ripple, fades it over its last eight ticks and removes it. */
void ramp_screen_ripple_brightness(GrowingTargetRipple *ripple) {
    s32 remaining;
    s32 progress;
    TimedSpellBody *spell;

    spell = ripple->spell;
    spell->particle_flags |= SPELL_PART_ALIVE;

    progress = ripple->brightness;
    if (progress < 0x50) {
        progress += 8;
    }

    remaining = ripple->ticks_left;
    ripple->brightness = progress;
    if (remaining < 9) {
        ripple->brightness = remaining * 8;
    }

    ripple->ticks_left--;
    if (ripple->ticks_left <= 0) {
        NODE_MARK_REMOVE(ripple);
    }
}
