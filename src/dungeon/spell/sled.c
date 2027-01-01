#include "common.h"
#include "sdk/abs.h"
#include "sdk/rand.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_status.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/slus_callbacks.h"
#include "shared/spell_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/data.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite/timed_projectile_entries.h"
#include "dungeon/item.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/system.h"

/* The spell Sled: a row of flames runs from the caster along the ground to the target ahead, or as far as the spell
 * reaches, and the target is hit with fire. The other routine lets one flame wait, plays its animation and removes
 * it. */

enum {
    SLED_WAIT_RELEASE = 0,
    SLED_TRAVEL_AND_HIT = 1,
    SLED_WAIT_SPRITES = 2
};

static void update_delayed_sprite_animation(DelayedSpellSprite *body, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite);

/* The entry pointer, the first word of the bank. */
void (*const sled_entry)(TimedSpellBody *, ObjectPosition *, SpriteFrameState *) = update_sled_spell;

/* Stagger sprites along the ground and around the target unless both spell and target are offscreen.
 * Hit any target when the timer expires. Remove the spell after 16 more ticks and once its sprites stop updating. */
void update_sled_spell(TimedSpellBody *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    ObjectNodeHeader *caster_node;
    SpriteFrameState *caster_sprite = NODE_HEADER(caster)->sprite;
    int i = FACING_DIRECTION(caster->creature.facing);
    int dx = dir_step_x[i], dy = dir_step_y[i];
    ObjectPosition endpoint;
    ObjectNodeHeader *node;
    SpriteFrameState *particle;
    DelayedSpellSprite *child;
    int abs_tile_dy;
    int j, distance, height;

    spell->ticks_left--;
    caster_node = NODE_HEADER(caster);
    switch (spell->effect.phase) {
    case SLED_WAIT_RELEASE:
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        position->x.v = caster_node->position->x.v;
        position->y.v = caster_node->position->y.v;
        position->z.v = caster_node->position->z.v;
        position->velocity_x.v = dx << 19;
        position->velocity_y.v = dy << 19;
        caster->creature.target = scan_actor_along_heading(caster, caster_sprite->tile_x, caster_sprite->tile_y,
                                                           caster->creature.facing, get_spell_range(SPELL_SLED));
        if (!caster->creature.target) {
            endpoint.x.w.i = tile_center(caster_sprite->tile_x + dx * get_spell_range(SPELL_SLED));
            /* BUG: The no-target endpoint uses tile_x as the origin for both axes. */
            endpoint.y.w.i = tile_center(caster_sprite->tile_x + dy * get_spell_range(SPELL_SLED));
            endpoint.z.w.i = sample_terrain_surface_height(endpoint.x.w.i, endpoint.y.w.i,
                                                           caster_node->position->z.w.i - 48);
            if (endpoint.z.w.i > 0) {
                endpoint.z.w.i = 0;
            }
            for (distance = 0; get_spell_range(SPELL_SLED) > distance; distance++) {
                i = tile_center(caster_sprite->tile_x + dx * distance);
                j = tile_center(caster_sprite->tile_y + dy * distance);
                /* The target is null here, so the neighbor height check runs. */
                if (check_enabled_neighbor_height((u16)i, (u16)j, sample_terrain_surface_height(i, j, TERRAIN_FROM_TOP),
                                                  caster->creature.facing, caster->creature.target) ||
                    sample_terrain_surface_height(i, j, caster_node->position->z.w.i - 48) >= TERRAIN_NO_FLOOR) {
                    break;
                }
            }
            i = dx * distance;
            j = dy * distance;
        } else {
            node = NODE_HEADER(caster->creature.target);
            endpoint = *node->position;
            i = node->sprite->tile_x - caster_sprite->tile_x;
            j = node->sprite->tile_y - caster_sprite->tile_y;
            if ((node->sprite->flags & SPRITE_OFFSCREEN) && (sprite->flags & SPRITE_OFFSCREEN)) {
                spell->effect.phase = SLED_TRAVEL_AND_HIT;
                spell->ticks_left = 0;
                return;
            }
        }
        distance = abs(i);
        abs_tile_dy = abs(j);
        if (distance < abs_tile_dy) {
            distance = abs_tile_dy;
        }
        if (distance < 2) {
            i = 0;
            j = 3;
        } else {
            i = 1;
            j = 0;
        }
        height = caster_node->position->z.w.i;
        for (; i < distance; i++) {
            for (; j < 4; j++) {
                node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
                if (node) {
                    SpriteSourceEntry *entry;
                    void *command;

                    child = NODE_BODY(node);
                    node->update_callback = update_delayed_sprite_animation;
                    particle = node->sprite;
                    node->position->x.w.i = tile_origin(caster_sprite->tile_x + i * dx) + TILE_SIZE / 2 + dx * (j << 4);
                    node->position->y.w.i = tile_origin(caster_sprite->tile_y + i * dy) + TILE_SIZE / 2 + dy * (j << 4);
                    node->position->z.w.i = sample_terrain_surface_height(node->position->x.w.i,
                                                                          node->position->y.w.i,
                                                                          caster_node->position->z.w.i - 48);
                    if (node->position->z.w.i >= TERRAIN_NO_FLOOR) {
                        node->position->z.w.i = height;
                    }
                    height = node->position->z.w.i;
                    particle->scale_x = particle->scale_y = ONE;
                    entry = spark_sprite_entries;
                    particle->frame_entry = entry;
                    command = entry->source;
                    particle->color.word = COLOR_NEUTRAL;
                    particle->frame_index = 0;
                    particle->frame_ticks = 0;
                    particle->source = command;
                    child->owner = spell;
                    child->delay = i * 4 + j * 2;
                    child->interval = 0;
                    child->phase = SLED_SPRITE_WAIT;
                }
            }
            j = 0;
        }
        spell->ticks_left = distance * 4 + 2;
        if (caster->creature.target) {
            node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            if (node) {
                SpriteSourceEntry *entry;
                void *command;

                child = NODE_BODY(node);
                particle = node->sprite;
                node->update_callback = update_delayed_sprite_animation;
                *node->position = endpoint;
                particle->scale_x = particle->scale_y = ONE * 2;
                particle->tpage_abr = 0;
                particle->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                entry = spark_sprite_entries;
                particle->frame_entry = entry;
                command = entry->source;
                particle->frame_index = 0;
                particle->frame_ticks = 0;
                particle->color.word = COLOR_NEUTRAL;
                particle->source = command;
                child->owner = spell;
                child->delay = spell->ticks_left;
                child->interval = 1;
                child->phase = SLED_SPRITE_WAIT;
            }
            for (i = 40; i >= 0; i--) {
                node = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (node) {
                    SpriteSourceEntry *entry;
                    void *command;

                    particle = node->sprite;
                    child = NODE_BODY(node);
                    node->update_callback = update_delayed_sprite_animation;
                    node->position->x.w.i = endpoint.x.w.i + (rand() & 63) - 32;
                    node->position->y.w.i = endpoint.y.w.i + (rand() & 63) - 32;
                    node->position->z.w.i = endpoint.z.w.i - rand() % 72 - 16;
                    particle->scale_x = particle->scale_y = ONE;
                    particle->tpage_abr = BLEND_ADD_QUARTER;
                    particle->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    entry = &timed_projectile_sprite_entries;
                    particle->frame_entry = entry;
                    command = entry->source;
                    particle->frame_index = 0;
                    particle->frame_ticks = 0;
                    particle->color.word = 0x606060;
                    particle->source = command;
                    child->owner = spell;
                    child->delay = spell->ticks_left + rand() % 12 + 2;
                    child->interval = 0;
                    child->phase = SLED_SPRITE_WAIT;
                }
            }
            spell->ticks_left += 22;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        spell->effect.phase++;
        break;
    case SLED_TRAVEL_AND_HIT:
        if (spell->ticks_left >= 22) {
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                            caster_node->position->z.w.i - 48);
            if (position->z.w.i > 0) {
                position->z.w.i = 0;
            }
        }
        if (spell->ticks_left < 0) {
            if (caster->creature.target) {
                apply_attack_power_and_element_effects(caster->creature.target, 8, spell->effect.variant,
                                                       ACTOR_ELEMENT_FIRE, caster->creature.facing, caster, 2);
            }
            spell->ticks_left = 16;
            spell->effect.phase++;
        }
        break;
    case SLED_WAIT_SPRITES:
        if (spell->particle_flags & SPELL_PART_ALIVE) {
            spell->particle_flags &= ~SPELL_PART_ALIVE;
        } else if (spell->ticks_left <= 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(spell);
        }
        break;
    }
}

/* Draws a spell sprite after a delay, steps its animation at intervals and removes it at the end; keeps the spell
 * marked alive. */
static void update_delayed_sprite_animation(DelayedSpellSprite *body, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite) {
    s16 timer;
    TimedSpellBody *spell;

    spell = body->owner;
    spell->particle_flags |= SPELL_PART_ALIVE;
    switch (body->phase) {
    case SLED_SPRITE_WAIT:
        body->delay--;
        if (body->delay <= 0) {
            register_node(NODE_HEADER(body), project_sprite_chain);
            body->delay = body->interval;
            body->phase++;
        }
        break;
    case SLED_SPRITE_ANIMATE:
        timer = body->delay--;
        if (timer <= 0) {
            advance_sprite_animation_and_textures(sprite);
            body->delay = body->interval;
        }
        if (sprite->flags & SPRITE_ANIM_DONE) {
            NODE_MARK_REMOVE(body);
        }
        break;
    }
}
