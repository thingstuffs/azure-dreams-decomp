/* Creates sprites at supplied positions, rotates some at random and cycles others upward around a ring. Also handles
 * fire healing. */
#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/spell/deaheal/ring_sprites_and_fire_healing.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/actor_property_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "shared/direction.h"

/* Unless a mirror reflects the fire, heals the target by a small random amount, half as much again when its HP is
 * odd; caps at maximum HP, shows the change and applies it. */
void apply_small_random_fire_hp_gain(ActorRecord *target, s32 variant, ActorRecord *source) {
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

/* Loops the sprite's animation at a random angle each update and counts itself in the owner's busy. */
void animate_randomly_rotated_sprite(OrbitRingSpell **source_ref, ObjectPosition *unused_position,
                                     SpriteFrameState *sprite) {
    s32 random_value;

    (*source_ref)->busy += 1;
    advance_sprite_animation_and_textures(sprite);
    random_value = rand();
    sprite->angle_z = random_value % ANGLE_FULL_TURN;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, coordinate_effect_sprite_data, 0);
    }
}

/* Orbit ring sprites share the same private palette coordinates. */
#define ORBIT_RING_CLUT_X 112 /* Select the palette column for the ring sprites */

/* Create a half-size gray sprite at the supplied position and save its ring spell owner. Each update marks the spell
 * busy and picks a random rotation. */
ObjectNodeHeader *create_randomly_rotated_sprite(struct OrbitRingSpell *owner, ObjectPosition *source_coords) {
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

/* Animates the sprite and counts it in the busy member of the spell that create_black_animated_sprite stored. */
void update_counted_sprite_animation(OrbitRingSpell **owner, ObjectPosition *unused_position,
                                     SpriteFrameState *sprite) {
    OrbitRingSpell *spell = *owner;

    spell->busy++;
    advance_sprite_animation_and_textures(sprite);
}

/* Creates an initially black, full-scale animated sprite at the supplied coordinates and links it to
   the spell that owns it. */
ObjectNodeHeader *create_black_animated_sprite(struct OrbitRingSpell *owner, ObjectPosition *initial_position) {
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
void cycle_sprite_height_and_position(RadialRingSpriteBody *ring, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 angle;
    s32 random_value;
    s32 roll_copy;
    s16 height_offset;
    OrbitRingSpell *spell;

    spell = ring->spell;
    spell->busy++;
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
ObjectNodeHeader *create_random_radial_effect(struct OrbitRingSpell *owner, ObjectPosition *origin, s16 initial_height,
                                              s16 frame_index) {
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
void randomize_counted_sprite_angle(OrbitRingSpell **object_ref, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    s32 random_value;
    s32 random_quotient;

    (*object_ref)->busy++;
    random_value = rand();
    random_quotient = random_value / ANGLE_FULL_TURN;
    sprite->angle_z = random_value - (random_quotient << 12);
}

/* Creates an initially black, zero-scale sprite at the supplied coordinates with a random rotation. */
ObjectNodeHeader *create_randomly_rotated_effect(struct OrbitRingSpell *owner, ObjectPosition *spawn_position) {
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
