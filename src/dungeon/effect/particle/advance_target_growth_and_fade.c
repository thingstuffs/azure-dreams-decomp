#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_property_flags.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
/* Targeted effect movement, particle spawning, sprite growth, and fading. */
#include "shared/sprite_frame_state.h"
#include "modules/dungeon_ovl_18fa800.h"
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
void (*const dungeon_18fa800_entry)(TimedSpellBody *, ObjectPosition *) = update_labind_spell;

/* spell.phase of the spell that paralyses its target. */
enum ParalysisSpellPhase {
    PARALYSIS_SPELL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim */
    PARALYSIS_SPELL_FLY = 1, /* fly for eight ticks, then create the burst and the ripple */
    PARALYSIS_SPELL_GROW = 2, /* let the effect at the target grow for ten ticks */
    PARALYSIS_SPELL_HOLD = 3, /* hold it for 20 ticks, then paralyse a target of the wind element */
    PARALYSIS_SPELL_FADE = 4, /* wait ten ticks */
    PARALYSIS_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Advances a targeted effect through movement, particle spawning, target interaction, and cleanup. */
void update_labind_spell(TimedSpellBody *effect_state, ObjectPosition *motion)
{
    ActorRecord *actor;
    SpriteFrameState *actor_data;
    ActorRecord *target_actor;
    s16 height;
    void (*update)(GrowingTargetBurstBody *, ObjectPosition *, SpriteFrameState *);
    void *resource_base;
    s32 actor_or_corner;
    SpriteFrameState *prim;
    ObjectNodeHeader *actor_header;
    void *body;
    GrowingTargetBurstBody *child_state;
    s32 phase;
    s32 tile_coord;

    actor = effect_state->effect.caster;
    phase = effect_state->effect.phase;
    actor_data = NODE_HEADER(actor)->sprite; effect_state->ticks_left--;

    actor_header = NODE_HEADER(actor);
    switch (phase) {
    case PARALYSIS_SPELL_WAIT_RELEASE:
        if ((effect_state->effect.context[0] & ACTION_SPELL_RELEASED) == 0) {
            break;
        }

        height = get_spell_range(SPELL_LABIND);
        target_actor = scan_actor_along_heading(actor,
            actor_data->tile_x,
            actor_data->tile_y,
            actor->creature.facing, height);
        actor->creature.target = target_actor;
        if (target_actor == 0) {
            actor->creature.target_tile_x = actor_data->tile_x;
            actor->creature.target_tile_y = actor_data->tile_y;
        } else {
            prim = NODE_HEADER(target_actor)->sprite;
            actor->creature.target_tile_x = prim->tile_x;
            actor->creature.target_tile_y = prim->tile_y;
        }

        motion->x.w.i = actor_header->position->x.w.i;
        motion->y.w.i = actor_header->position->y.w.i;
        motion->z.w.i = actor_header->position->z.w.i;
        effect_state->ticks_left = 8;
        tile_coord = actor->creature.target_tile_x;
        motion->velocity_x.w.i =
            (tile_coord << TILE_SHIFT) - ((u16)motion->x.w.i - TILE_SIZE / 2);
        motion->velocity_x.v = motion->velocity_x.v /
            effect_state->ticks_left;
        tile_coord = actor->creature.target_tile_y;
        motion->velocity_y.w.i =
            (tile_coord << TILE_SHIFT) - ((u16)motion->y.w.i - TILE_SIZE / 2);
        motion->velocity_y.v = motion->velocity_y.v /
            effect_state->ticks_left;
        motion->velocity_z.w.i = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
            actor_header->position->z.w.i - 0x30) - motion->z.w.i;
        motion->velocity_z.v = motion->velocity_z.v /
            effect_state->ticks_left;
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
        actor_or_corner = 3;
        update = grow_and_fade_target_burst_sprite;
        resource_base = ribbon_sprite_entries;
        while (actor_or_corner >= 0) {
            ObjectNodeHeader *burst_obj;
            SpriteSourceEntry *entry;
            s32 center_coord;
            s32 corner_coord;
            ObjectPosition *burst_position;
            s32 prim_color;

            burst_obj = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (burst_obj != 0) {
                u16 prim_flags;

                register_node(burst_obj, project_sprite_chain);
                prim = burst_obj->sprite;
                burst_position = burst_obj->position;
                burst_obj->update_callback = update;
                center_coord = motion->x.w.i;
                body = NODE_BODY(burst_obj);
                if (actor_or_corner >> 1) {
                    corner_coord = center_coord - 16;
                } else {
                    corner_coord = center_coord + 16;
                }
                burst_position->x.w.i = corner_coord;
                burst_position = burst_obj->position;
                center_coord = motion->y.w.i;
                if ((actor_or_corner & 1) == 0) {
                    burst_position->y.w.i = center_coord + 16;
                    prim_color = 0xC00000;
                } else {
                    burst_position->y.w.i = center_coord - 16;
                }
                burst_obj->position->z.v =
                    motion->z.v - 0x100000;
                prim->scale_y = ONE * 3 / 4;
                prim->tpage_abr = BLEND_ADD_QUARTER;

                prim_flags = prim->flags;
                prim_color = 0x00C0C000;
                prim_color |= 0xC0;
                prim->frame_entry = resource_base;
                prim->scale_x = 0;
                prim->color.word = prim_color;
                prim_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                prim->flags = prim_flags;
                entry = prim->frame_entry;
                prim->source = entry->source;
                prim->frame_index = 0;
                prim->frame_ticks = 0;
                child_state = body;
                child_state->parent_effect = effect_state;
                child_state->timer =
                    actor->creature.target ? 0x20 : 0xA;
                child_state->state = 0;
            }
            actor_or_corner--;
        }
        if (actor->creature.target != 0) {
            ObjectNodeHeader *impact_obj;
            impact_obj = allocate_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (impact_obj != 0) {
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
        if (actor->creature.target == 0) {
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
        if (actor->creature.target != 0 &&
            try_reflect_spell_with_mirror(actor->creature.target, ACTOR_ELEMENT_FIRE, actor) == 0 &&
            (actor->creature.target->creature.property_flags & ACTOR_ELEMENT_WIND) != 0) {
            try_apply_paralysis_effect(
                actor->creature.target,
                current_spell_effect_variant == 0xFF ? 0xFF : 0x10,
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
                g_dungeon_status.active_actor = 0;
                NODE_MARK_REMOVE(effect_state);
                break;
            }
        }
    }
}

/* Advance the target's growth animation, then fade its color and mark completion. */
void grow_and_fade_target_burst_sprite(GrowingTargetBurstBody *owner, ObjectPosition *unused_position,
                   SpriteFrameState *sprite) {
    *&owner->parent_effect->particle_flags |= SPELL_PART_ALIVE;
    owner->timer--;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & SPRITE_ANIM_DONE) {
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
    }

    switch ((s16)owner->state) {
    case 0:
        sprite->scale_x += ONE / 8;
        sprite->scale_y += ONE / 8;
        if (sprite->scale_y >= ONE * 7 / 4) {
            sprite->scale_x = ONE * 3 / 4;
            sprite->scale_y = ONE * 3 / 2;
            owner->scale_reset_state = 0;
            sprite->color.word = COLOR_NEUTRAL;
        }
        if ((s16)owner->timer <= 0) {
            owner->state++;
        }
        break;
    case 1:
        if ((u8)sprite->color.word < 9) {
            sprite->color.word = 0;
            NODE_MARK_REMOVE(owner);
        } else {
            sprite->color.word += 0xFFEFEFF0;
        }
        break;
    }
}


/* Updates progress from a countdown and sets completion flags when it expires. */
void ramp_screen_ripple_brightness(GrowingTargetRipple *ripple) {
    s32 remaining;
    s32 progress;
    TimedSpellBody *linked_object;

    linked_object = ripple->spell;
    linked_object->particle_flags |= SPELL_PART_ALIVE;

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
