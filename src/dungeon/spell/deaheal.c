#include "common.h"
#include "sdk/abs.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/sprite_source.h"
#include "shared/vector.h"
#include "engine/graphics/sprite_animation.h"
#include "engine/node/registration.h"
#include "engine/scene.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"
#include "dungeon/effect/orbit_ring_spell.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/spell/deaheal.h"
#include "dungeon/system.h"

/* The spell DeAheal: it flies to the target, a ring grows there and shrinks again while ten sprites rise around it,
 * and then the target gets HP back unless a mirror reflects the spell. The other routines are the healing, the ring
 * and the sprites. */

/* Orbit ring sprites share the same private palette coordinates. */
#define ORBIT_RING_CLUT_X 112 /* Select the palette column for the ring sprites */

#define DEAHEAL_ORB_COUNT 10

/* The longest axis determines flight time at 16 units per tick. */
#define SET_RING_FLIGHT_DURATION(duration, delta, axis) { \
    (duration) = (delta).vx; \
    for ((axis) = 1; (axis) < 3; (axis)++) { \
        if ((&(delta).vx)[axis] > (duration)) { \
            (duration) = (&(delta).vx)[axis]; \
        } \
    } \
    (duration) >>= 4; \
    if ((duration) == 0) { \
        (duration) = 1; \
    } \
}

/* SpellEffectHeader.phase of update_deaheal_spell. */
enum OrbitRingPhase {
    ORBIT_RING_BEGIN = 0,
    ORBIT_RING_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    ORBIT_RING_FLY = 2, /* to the target, then create the ring and the ten sprites */
    ORBIT_RING_GROW = 3, /* the ring grows and brightens for 32 ticks */
    ORBIT_RING_HOLD = 4, /* 32 ticks */
    /* Shrink and dim the ring for 32 ticks, then heal the target unless the spell is reflected. */
    ORBIT_RING_SHRINK = 5,
    ORBIT_RING_WAIT_PARTS = 6, /* wait until no part is left, then remove */
    ORBIT_RING_FLY_ASTRAY = 7, /* without a target, fly ahead */
};

/* The entry pointer, the first word of the bank. */
void (*const deaheal_entry)(OrbitRingSpell *, ObjectPosition *, SpriteFrameState *) = update_deaheal_spell;

/* Unless a mirror reflects the fire, heals the target by a small random amount, half as much again when its HP is
 * odd; caps at maximum HP, shows the change and applies it. */
static void apply_small_random_fire_hp_gain(ActorRecord *target, s32 variant, ActorRecord *source) {
    s32 gain_or_flags;
    s32 stat_gain;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_FIRE, source) == 0) {
        gain_or_flags = get_random_scaled_value(variant & 0xFF) + 4;
        stat_gain = gain_or_flags;
        if (target->creature.hp & 1) {
            stat_gain = gain_or_flags + ((s16)gain_or_flags >> 1);
        }
        target->creature.hp_delta += stat_gain;
        cap_hp_delta_at_max_hp(target);
        gain_or_flags = POPUP_FLASHING | POPUP_PALETTE_HEAL_OR_EGG;
        create_actor_value_popup(gain_or_flags, target, target->creature.hp_delta, POPUP_SHRINK_OUT);
        apply_actor_hp_delta(target);
    }
}

/* Loop the sprite animation at a random angle and increment the owner's child_updates each update. */
static void animate_randomly_rotated_sprite(OrbitRingSpell **source_ref, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite) {
    s32 random_value;

    (*source_ref)->child_updates += 1;
    advance_sprite_animation_and_textures(sprite);
    random_value = rand();
    sprite->angle_z = random_value % ANGLE_FULL_TURN;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, coordinate_effect_sprite_data, 0);
    }
}

/* Create a half-size gray sprite at the supplied position and save its ring spell owner. Each update marks the spell
 * busy and picks a random rotation. */
static ObjectNodeHeader *create_randomly_rotated_sprite(struct OrbitRingSpell *owner, ObjectPosition *source_coords) {
    ObjectNodeHeader *obj;
    OrbitRingSpell **owner_slot;
    SpriteFrameState *render_data;
    ObjectPosition *coords;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        obj->update_callback = animate_randomly_rotated_sprite;
        render_data = obj->sprite;
        owner_slot = NODE_BODY(obj);
        *owner_slot = owner;
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(render_data, coordinate_effect_sprite_data, 0);
        render_data->scale_x = render_data->scale_y = ONE / 2;
        render_data->clut = CLUT_ID(ORBIT_RING_CLUT_X, EFFECT_PALETTE_ROW_Y);
        render_data->flags |= SPRITE_OWN_CLUT;
        register_node(obj, project_sprite_chain);
        coords = obj->position;
        coords->x.w.i = source_coords->x.w.i;
        coords->y.w.i = source_coords->y.w.i;
        coords->z.w.i = source_coords->z.w.i;
        return obj;
    }
    return NULL;
}

/* Animate the sprite and increment child_updates on the spell saved by create_black_animated_sprite. */
static void update_counted_sprite_animation(OrbitRingSpell **owner, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite) {
    OrbitRingSpell *spell = *owner;

    spell->child_updates++;
    advance_sprite_animation_and_textures(sprite);
}

/* Creates an initially black, full-scale animated sprite at the supplied coordinates and links it to
   the spell that owns it. */
static ObjectNodeHeader *create_black_animated_sprite(struct OrbitRingSpell *owner, ObjectPosition *initial_position) {
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    OrbitRingSpell **owner_slot;
    ObjectPosition *position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        render_state = object->sprite;
        object->update_callback = update_counted_sprite_animation;
        owner_slot = NODE_BODY(object);
        *owner_slot = owner;
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = 0;
        select_record_entry_and_value(render_state, ribbon_sprite_entries, 0);
        render_state->scale_x = render_state->scale_y = ONE;
        render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.w.i = initial_position->x.w.i;
        position->y.w.i = initial_position->y.w.i;
        position->z.w.i = initial_position->z.w.i;
        return object;
    }
    return NULL;
}

/* Steps a sprite's height, resets its radial position at the height limit, and restarts its completed
   animation. */
static void cycle_sprite_height_and_position(RadialRingSpriteBody *ring, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    s16 angle;
    s32 random_value;
    s32 roll_copy;
    s16 height_offset;
    OrbitRingSpell *spell;

    spell = ring->spell;
    spell->child_updates++;
    height_offset = ring->height + ring->height_step;
    ring->height = height_offset;
    if (height_offset < -128) {
        random_value = rand();
        roll_copy = random_value;
        angle = (random_value % ANGLE_FULL_TURN);
        position->x.w.i = ring->center_x + ((rsin(angle) * 2) >> 8);
        position->y.w.i = ring->center_y + ((rcos(angle) * 2) >> 8);
        ring->height += 128;
        ring->height_step = -6 - (rand() % 5);
    }
    position->z.w.i = ring->base_z + ring->height;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, &fading_sprite_entries, 0);
    }
}

/* Creates a gray animated sprite around the origin at a random angle, with a randomized vertical step. */
static ObjectNodeHeader *create_random_radial_effect(struct OrbitRingSpell *owner, ObjectPosition *origin,
                                                     s16 initial_height, s16 frame_index) {
    ObjectNodeHeader *result;
    RadialRingSpriteBody *effect_data;
    s16 angle;
    u16 height;
    s32 shifted_frame;
    s32 random_value;
    s32 roll_copy;

    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *effect;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = cycle_sprite_height_and_position;
        effect_data = NODE_BODY(effect);
        effect_data->spell = owner;
        effect_data->height = initial_height;
        effect_data->height_step = -6 - (rand() % 5);
        effect_data->center_x = origin->x.w.i;
        effect_data->center_y = origin->y.w.i;
        effect_data->base_z = origin->z.w.i + 32;
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x60;
        sprite->clut = CLUT_ID(ORBIT_RING_CLUT_X, EFFECT_PALETTE_ROW_Y);
        sprite->tpage_abr |= BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_OWN_CLUT;
        shifted_frame = frame_index << 16;
        select_record_entry_and_value(sprite, &fading_sprite_entries, (shifted_frame >> 16) % 5);
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        random_value = rand();
        roll_copy = random_value;
        angle = (random_value % ANGLE_FULL_TURN);
        position->x.w.i = effect_data->center_x + ((rsin(angle) * 2) >> 8);
        position->y.w.i = effect_data->center_y + ((rcos(angle) * 2) >> 8);
        height = effect_data->base_z;
        result = effect;
        position->z.w.i = height;
        return result;
    }
    result = NULL;
    return result;
}

/* Increments the referenced object counter and stores a random angle modulo 0x1000 in the target. */
static void randomize_counted_sprite_angle(OrbitRingSpell **object_ref, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite) {
    s32 random_value;
    s32 random_quotient;

    (*object_ref)->child_updates++;
    random_value = rand();
    random_quotient = random_value / ANGLE_FULL_TURN;
    sprite->angle_z = random_value - (random_quotient << 12);
}

/* Creates an initially black, zero-scale sprite at the supplied coordinates with a random rotation. */
static ObjectNodeHeader *create_randomly_rotated_effect(struct OrbitRingSpell *owner, ObjectPosition *spawn_position) {
    s32 rotation_rng;
    SpriteFrameState *render_state;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    OrbitRingSpell **owner_slot;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        s32 unused_rng;

        object->update_callback = randomize_counted_sprite_angle;
        owner_slot = NODE_BODY(object);
        *owner_slot = owner;
        render_state = object->sprite;
        render_state->source = randomly_rotated_effect_sprite_commands;
        render_state->clut = CLUT_ID(ORBIT_RING_CLUT_X, EFFECT_PALETTE_ROW_Y);
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = 0;
        render_state->tpage_abr |= BLEND_ADD_QUARTER;
        render_state->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
        rotation_rng = rand();
        render_state->angle_z = rotation_rng % ANGLE_FULL_TURN;
        render_state->scale_x = render_state->scale_y = 0;
        register_node(object, project_sprite_chain);
        position = object->position;
        unused_rng = rand();
        position->x.w.i = spawn_position->x.w.i;
        position->y.w.i = spawn_position->y.w.i;
        position->z.w.i = spawn_position->z.w.i;
        return object;
    }
    return NULL;
}

static __inline__ void advance_ring_trail(OrbitRingSpell *spell, ObjectPosition *motion) {
    motion->x.w.i += motion->velocity_x.w.i;
    motion->y.w.i += motion->velocity_y.w.i;
    motion->z.w.i += motion->velocity_z.w.i;
    if (spell->trail) {
        *spell->trail->position = *motion;
    }
}

void update_deaheal_spell(OrbitRingSpell *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    ObjectPosition destination;
    SVECTOR delta;
    ObjectNodeHeader *caster_node;
    ObjectPosition *target_position;
    int i;
    ObjectPosition *caster_position;
    u16 tile_x, tile_y;
    s16 end_tile_x, end_tile_y;
    s16 grid_x, grid_y;
    s16 height;
    int end_x, end_y;

    spell->timer++;
    spell->spin = (spell->spin + 64) % ANGLE_FULL_TURN;
    spell->orbit = (spell->orbit + 128) % ANGLE_FULL_TURN;
    switch (spell->effect.phase) {
    case ORBIT_RING_BEGIN:
        spell->timer = 0;
        spell->effect.phase++;
        spell->direction = FACING_DIRECTION(caster->creature.facing);
        spell->ring = NULL;
        for (i = 0; i < DEAHEAL_ORB_COUNT; i++) {
            spell->orbs[i] = NULL;
        }
        sprite->color.word = COLOR_NEUTRAL;
        /* fall through */
    case ORBIT_RING_AT_CASTER:
        caster_node = NODE_HEADER(caster);
        if (!get_sprite_attachment_offset(caster_node->sprite->source, caster_node->sprite, &delta, 0) &&
            !(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }
        caster_position = caster_node->position;

        position->x.w.i = caster_position->x.w.i;
        position->y.w.i = caster_position->y.w.i;
        position->z.w.i = caster_position->z.w.i;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += delta.vx;
            position->y.w.i += delta.vy;
            position->z.w.i += delta.vz;
        } else {
            position->z.w.i -= 64;
        }
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (caster->creature.target) {
            target_position = NODE_HEADER(caster->creature.target)->position;
            delta.vx = abs(target_position->x.w.i - position->x.w.i);
            delta.vy = abs(target_position->y.w.i - position->y.w.i);
            delta.vz = abs(target_position->z.w.i -
                           (entity_height_offsets[caster->creature.target->creature.species] >> 1) - position->z.w.i);
            SET_RING_FLIGHT_DURATION(spell->duration, delta, i);
            position->velocity_x.w.i = (target_position->x.w.i - position->x.w.i) / spell->duration;
            position->velocity_y.w.i = (target_position->y.w.i - position->y.w.i) / spell->duration;
            position->velocity_z.w.i =
                (target_position->z.w.i - (entity_height_offsets[caster->creature.target->creature.species] >> 1) -
                 position->z.w.i) /
                spell->duration;
            spell->effect.phase++;
        } else {
            i = 0;
            tile_x = caster_node->sprite->tile_x;
            tile_y = caster_node->sprite->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;
            while (i < SPELL_ASTRAY_TILE_LIMIT) { /* Search up to eight tiles ahead and aim at the far edge of the last reachable tile. */
                grid_x = tile_x;
                grid_y = tile_y;
                if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y),
                                                          caster->creature.ground_height,
                                                          spell->direction << DIRECTION_SHIFT)) {
                    break;
                }
                height = sample_terrain_surface_height(tile_center(grid_x + dir_step_x[spell->direction]),
                                                       tile_center(grid_y + dir_step_y[spell->direction]),
                                                       caster->creature.ground_height - HEIGHT_STEP);
                if (height > TERRAIN_NO_FLOOR || (s16)(height - caster->creature.ground_height) <
                                                     -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }
                i++;
                tile_x += dir_step_x[spell->direction];
                tile_y += dir_step_y[spell->direction];
                end_tile_y = tile_y;
                end_tile_x = tile_x;
            }
            target_position = &destination;
            end_x = tile_origin(end_tile_x) + (dir_step_x[spell->direction] + 1) * (TILE_SIZE / 2);
            target_position->x.w.i = end_x;
            end_y = tile_origin(end_tile_y) + (dir_step_y[spell->direction] + 1) * (TILE_SIZE / 2);
            target_position->y.w.i = end_y;
            target_position->z.w.i = position->z.w.i;
            delta.vx = abs(target_position->x.w.i - position->x.w.i);
            delta.vy = abs(target_position->y.w.i - position->y.w.i);
            delta.vz = abs(target_position->z.w.i - position->z.w.i);
            SET_RING_FLIGHT_DURATION(spell->duration, delta, i);
            position->velocity_x.v = (target_position->x.v - position->x.v) / spell->duration;
            position->velocity_y.v = (target_position->y.v - position->y.v) / spell->duration;
            position->velocity_z.v = (target_position->z.v - position->z.v) / spell->duration;
            spell->effect.phase = ORBIT_RING_FLY_ASTRAY;
        }
        spell->trail = create_randomly_rotated_sprite(spell, position);
        spell->timer = 0;
        break;
    case ORBIT_RING_FLY:
        advance_ring_trail(spell, position);
        if (spell->timer >= spell->duration) {
            spell->timer = 0;
            spell->spin = 0;
            spell->orbit = ANGLE_HALF_TURN;
            spell->effect.phase++;
            target_position = NODE_HEADER(caster->creature.target)->position;
            position->x.w.i = target_position->x.w.i;
            position->y.w.i = target_position->y.w.i;
            position->z.w.i =
                target_position->z.w.i - (entity_height_offsets[caster->creature.target->creature.species] >> 1);
            spell->ring = create_randomly_rotated_effect(spell, position);
            for (i = 9; i >= 0; i--) {
                spell->orbs[i] = create_random_radial_effect(spell, position, i * -25, i);
            }
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        }
        break;
    case ORBIT_RING_GROW:
        spell->ring->sprite->color.word += 0x040404;
        spell->ring->sprite->scale_x = spell->ring->sprite->scale_y += 0x80;
        if (spell->trail && spell->timer == 1) {
            spell->trail->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            spell->trail = NULL;
        }
        /* fall through */
    case ORBIT_RING_HOLD:
        if (spell->timer >= 32) {
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case ORBIT_RING_SHRINK:
        spell->ring->sprite->color.word -= 0x040404;
        spell->ring->sprite->scale_x -= 0x80;
        spell->ring->sprite->scale_y -= 0x80;
        if (spell->timer >= 32) {
            apply_small_random_fire_hp_gain(caster->creature.target, spell->effect.variant, caster);
            spell->timer = 0;
            spell->effect.phase++;
            if (spell->ring) {
                spell->ring->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                spell->ring = NULL;
            }
            for (i = 9; i >= 0; i--) {
                if (spell->orbs[i]) {
                    spell->orbs[i]->flags |= NODE_REMOVE;
                    object_removal_flags |= OBJECT_REMOVE_PENDING;
                    spell->orbs[i] = NULL;
                }
            }
        }
        break;
    case ORBIT_RING_WAIT_PARTS:
        if (!spell->child_updates) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(spell);
        }
        break;
    case ORBIT_RING_FLY_ASTRAY:
        advance_ring_trail(spell, position);
        if (spell->timer > spell->duration) {
            if (spell->trail) {
                spell->trail->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                spell->trail = NULL;
            }
            spell->effect.phase = ORBIT_RING_WAIT_PARTS;
            spell->timer = 0;
        }
        break;
    }
    spell->child_updates = 0;
}
