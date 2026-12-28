#include "shared/record_ptrs.h"
#include "engine/graphics/sprite_animation.h"
#include "shared/audio_commands.h"
/* Launched tile effects, randomized rotating particles, and actor creation at the destination. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/travel/random_rotation_sprite_effects.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/system.h"
#include "dungeon/effect/travel.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "shared/direction.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/level/terrain_surface_height_api.h"

void (*const dungeon_ovl_18b8824_entry)(LaunchedEffectBody *state, ObjectPosition *motion, SpriteFrameState *part) = update_derock_spell;

/* Advances and spins a particle, increments its owner's counter, and removes it after its lifetime. */
void spin_and_expire_particle(RandomRotationSpriteEffectBody *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    LaunchedEffectBody *linked_state;

    linked_state = body->owner;
    linked_state->child_updates++;
    motion->x.v =
        motion->x.v + motion->velocity_x.v;
    motion->y.v =
        motion->y.v + motion->velocity_y.v;
    motion->z.v =
        motion->z.v + motion->velocity_z.v;
    sprite->angle_z += 0x300;
    body->ticks++;
    if (body->lifetime < body->ticks) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a randomly rotated half-scale gray sprite with copied motion, an owner link, and a saved
   setting. */
void *create_random_rotation_sprite_effect(LaunchedEffectBody *owner, ObjectPosition *origin, s16 initial_value)
{
    ObjectNodeHeader *obj;
    RandomRotationSpriteEffectBody *fields;
    SpriteFrameState *sprite;
    ObjectPosition *dst;
    s32 random_value;

    obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != 0) {
        obj->update_callback = spin_and_expire_particle;
        fields = NODE_BODY(obj);
        fields->owner = owner;
        fields->ticks = 0;
        fields->lifetime = initial_value;

        sprite = obj->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->source = random_rotation_particle_source;
        random_value = rand();
        sprite->angle_z = random_value % 0x1000;
        sprite->scale_x = sprite->scale_y = ONE / 2;

        register_node(obj, project_sprite_chain);
        dst = obj->position;
        *dst = *origin;
        return obj;
    }
    return 0;
}

/*
 * Animates the sprite, counts the update in ticks and in the owner's child_updates, and marks itself for removal when
 * the animation is done.
 */
void animate_tilted_launched_sprite(RandomizedGrayscaleEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    LaunchedEffectBody *object;

    object = body->owner;
    object->child_updates += 1;
    body->ticks += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a gray sprite with copied motion, a fixed rotation, and a starting height offset of 80 units. */
void *create_tilted_launched_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion)
{
    ObjectPosition *state;
    SpriteFrameState *appearance;
    ObjectNodeHeader *object;
    RandomizedGrayscaleEffectBody *body;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = animate_tilted_launched_sprite;
        appearance = object->sprite;
        body = NODE_BODY(object);
        body->owner = owner;
        body->ticks = 0;
        appearance->color.c.r = appearance->color.c.g = appearance->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(appearance, &randomized_grayscale_effect_sprite_sources, 0);
        appearance->scale_x = ONE * 2;
        appearance->scale_y = ONE;
        appearance->angle_z = 3 * ANGLE_QUARTER_TURN;
        register_node(object, project_sprite_chain);
        state = object->position;
        state->x.v = source_motion->x.v;
        state->y.v = source_motion->y.v;
        state->z.v = source_motion->z.v + 0x500000;
        state->velocity_x.v = source_motion->velocity_x.v;
        state->velocity_y.v = source_motion->velocity_y.v;
        state->velocity_z.v = source_motion->velocity_z.v;
        return object;
    } else {
        return NULL;
    }
}

/* Advances sprite animation, creates a gray child at count 8, and removes the effect at count 16. */
void update_derock_arrival_sprite(CountedSpriteEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    LaunchedEffectBody *object;
    s16 count;

    object = body->owner;
    object->child_updates++;

    count = ++body->ticks;

    switch (count) {
    case 8:
        create_tilted_launched_sprite(body->owner, position);
        break;
    case 0x10:
    {
        NODE_MARK_REMOVE(body);
        break;
    }
    }
    advance_sprite_animation_and_textures(sprite);
}

/* Creates a blue-tinted sprite with copied motion and installs the callback that advances its timed
   target effect. */
void *create_derock_arrival_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion) {
    SpriteFrameState *display;
    ObjectNodeHeader *object;
    CountedSpriteEffectBody *body;
    ObjectPosition *state;
    void *result;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        object->update_callback = update_derock_arrival_sprite;
        display = object->sprite;
        body = NODE_BODY(object);
        body->owner = owner;
        body->ticks = 0;
        display->color.c.r = display->color.c.g = display->color.c.b = COLOR_NEUTRAL_LEVEL;
        display->color.c.b = 0xC0;
        select_record_entry_and_value(display, &counted_sprite_effect_sprite_sources, 0);
        display->scale_x = ONE * 2;
        display->scale_y = ONE;
        display->clut = CLUT_ID(240, 503);
        display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        display->tpage_abr |= BLEND_ADD;
        display->flags |= SPRITE_OWN_CLUT;
        register_node(object, project_sprite_chain);
        state = object->position;
        state->x.v = source_motion->x.v;
        state->y.v = source_motion->y.v;
        state->z.v = source_motion->z.v;
        state->velocity_x.v = source_motion->velocity_x.v;
        state->velocity_y.v = source_motion->velocity_y.v;
        state->velocity_z.v = source_motion->velocity_z.v;
        result = object;
        return result;
    } else {
        result = 0;
        return result;
    }
}

/*
 * Animates the sprite, counts the update in the owner's child_updates and marks itself for removal when the animation
 * is done.
 */
void animate_sprite_once_counting_owner_ticks(SpriteEffectWithDataBody *object_ref, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    object_ref->owner->child_updates += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(object_ref);
    }
}

/* Creates a gray sprite with copied motion and a 160-unit height offset, signaling its owner when the
   target finishes. */
ObjectNodeHeader *create_ice_wall_spell_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion) {
    ObjectNodeHeader *obj;
    SpriteEffectWithDataBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *data;

    obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != 0) {
        obj->update_callback = animate_sprite_once_counting_owner_ticks;
        sprite = obj->sprite;
        body = NODE_BODY(obj);
        body->owner = owner;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE * 5 / 4;
        select_record_entry_and_value(sprite, sprite_effect_with_data_sprite_sources, 0);
        register_node(obj, project_sprite_chain);

        data = obj->position;
        data->x.v = source_motion->x.v;
        data->y.v = source_motion->y.v;
        data->z.v = source_motion->z.v + 0xA00000;
        data->velocity_x.v = source_motion->velocity_x.v;
        data->velocity_y.v = source_motion->velocity_y.v;
        data->velocity_z.v = source_motion->velocity_z.v;
        return obj;
    }

    return 0;
}

/* spell.phase of the spell that places an actor on a tile. */
enum WallOfIceSpellPhase {
    WALL_OF_ICE_SPELL_BEGIN = 0, /* set the ticks, turn the caster toward the tile ahead of the player */
    WALL_OF_ICE_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim and create three turning sprites */
    WALL_OF_ICE_SPELL_FLY = 2, /* fly to the tile */
    WALL_OF_ICE_SPELL_ARRIVE = 3, /* wait 16 ticks, then create the next effect */
    WALL_OF_ICE_SPELL_CREATE = 4, /* wait 17 ticks, then create the actor */
    WALL_OF_ICE_SPELL_WAIT_PARTS = 5, /* wait until no part was updated, then remove */
    WALL_OF_ICE_SPELL_FLY_IN_VAIN = 6, /* fly there without creating an actor: the tile cannot take one, or the limit is reached */
};

/* Launches an effect toward a checked tile, emits timed visuals, and creates an actor there when allowed. */
void update_derock_spell(LaunchedEffectBody *body, ObjectPosition *motion, SpriteFrameState *part)
{
    ActorRecord *owner;
    ObjectNodeHeader *owner_header;
    SpriteFrameState *owner_sprite;
    ObjectPosition *source_pos;
    SpriteFrameState *origin;
    ObjectPosition destination;
    SVECTOR attachment;
    s16 cell_result;
    u16 map_flags;
    s32 state_id;
    u16 source_z;
    s32 axis;
    ObjectPosition *target_pos;
    s32 target_z;
    SpriteFrameState *node;
    s32 dir;
    ActorRecord *height_node;
    s32 tile_coord;
    s32 delta_x;
    s32 raised_z;
    s32 delta_y;
    s32 delta_z;
    s32 y_step;
    s32 move_frames;
    s32 raised_z_2;
    s32 z_offset;

    body->timer++;
    state_id = body->spell.phase;
    owner = body->spell.caster;

    switch (state_id) {
    case WALL_OF_ICE_SPELL_BEGIN:

        origin = &reference_tile_object;
        node = NODE_HEADER(owner)->sprite;
        dir = FACING_DIRECTION(primary_actor_record->creature.facing);
        owner->creature.facing = get_rounded_facing_and_rounding_flag(node->tile_x, node->tile_y,
            origin->tile_x + dir_step_x[dir], origin->tile_y + dir_step_y[dir], &cell_result);
        body->timer = 0;
        body->spell.phase++;
        body->direction = FACING_DIRECTION(owner->creature.facing);
        body->spawn_kind = 0;
        part->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case WALL_OF_ICE_SPELL_AT_CASTER:
        owner_header = NODE_HEADER(owner);
        owner_sprite = owner_header->sprite;
        if (get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &attachment, 0) == 0) {
            if (!(owner_header->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        source_pos = owner_header->position;
        motion->x.w.i = source_pos->x.w.i;
        motion->y.w.i = source_pos->y.w.i;
        source_z = source_pos->z.w.i;
        motion->z.w.i = source_z;
        if (!(owner_header->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += attachment.vx;
            motion->y.w.i += attachment.vy;
            motion->z.w.i += attachment.vz;
        } else {
            motion->z.w.i = source_z - 0x40;
        }
        if (!(*body->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        target_pos = &destination;
        /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
         * consulted. Retail compiles it as written. */
        if ((owner_header->flags | NODE_EFFECT_STRUCK) != 0) {
            ActorRecord *direction_node = primary_actor_record;

            body->x = reference_tile_object.tile_x + dir_step_x[FACING_DIRECTION(direction_node->creature.facing)];
            body->y = reference_tile_object.tile_y + dir_step_y[FACING_DIRECTION(direction_node->creature.facing)];
        } else {
            body->x = reference_tile_object.tile_x + dir_step_x[body->direction];
            body->y = reference_tile_object.tile_y + dir_step_y[body->direction];
        }

        tile_coord = body->x;
        target_pos->x.w.i = tile_center(tile_coord);
        tile_coord = body->y;
        height_node = primary_actor_record;
        target_pos->y.w.i = tile_center(tile_coord);
        target_pos->z.w.i = height_node->creature.ground_height - 0x20;
        target_pos->z.w.i = get_surface_height_at_record(target_pos);
        body->z = target_pos->z.w.i;
        get_offset_map_cell_value_and_flags(body->x - 1, body->y, 0, &map_flags);
        if (map_flags & TILE_OCCUPANT_COUNT_MASK) {
            s32 fallback_value;

            fallback_value =
                primary_actor_record->creature.ground_height << 16;
            target_pos->z.v = fallback_value;
            body->spell.phase = WALL_OF_ICE_SPELL_FLY_IN_VAIN;
        } else {
            target_z = target_pos->z.w.i;

            if (target_z >= 0x201) {
                s32 fallback_value;

                fallback_value =
                    primary_actor_record->creature.ground_height << 16;
                target_pos->z.v = fallback_value;
                body->spell.phase = WALL_OF_ICE_SPELL_FLY_IN_VAIN;
            } else if (is_position_blocked_or_without_floor(target_pos->x.w.i, target_pos->y.w.i, target_z) != 0) {
                s32 fallback_value;

                fallback_value =
                    primary_actor_record->creature.ground_height << 16;
                target_pos->z.v = fallback_value;
                body->spell.phase = WALL_OF_ICE_SPELL_FLY_IN_VAIN;
            } else if (increment_bounded_counter() == 0) {
                s32 fallback_value;

                fallback_value =
                    primary_actor_record->creature.ground_height << 16;
                target_pos->z.v = fallback_value;
                body->spell.phase = WALL_OF_ICE_SPELL_FLY_IN_VAIN;
            } else {
                /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
                 * consulted. Retail compiles it as written. */
                if ((owner_header->flags | NODE_EFFECT_STRUCK) != 0) {
                    body->spawn_kind = 1;
                } else {
                    body->spawn_kind = 2;
                }
                body->spell.phase++;
            }
        }

        axis = 1;
        delta_x = target_pos->x.w.i - motion->x.w.i;
        delta_x = abs(delta_x);
        attachment.vx = delta_x;
        delta_y = target_pos->y.w.i - motion->y.w.i;
        delta_y = abs(delta_y);
        attachment.vy = delta_y;
        raised_z = motion->z.w.i + 160;
        delta_z = target_pos->z.w.i - raised_z;
        delta_z = abs(delta_z);
        attachment.vz = delta_z;
        body->duration = delta_x;
        do {
            s32 axis_delta;

            axis_delta = (&attachment.vx)[axis];
            if (body->duration < axis_delta) {
                body->duration = (&attachment.vx)[axis];
            }
            axis++;
        } while (axis < 3);
        body->duration =
            (body->duration >> 4) + (body->duration >> 5);
        if (body->duration == 0) {
            body->duration = 1;
        }
        motion->velocity_x.v =
            (target_pos->x.v - motion->x.v) / body->duration;

        y_step = target_pos->y.v - motion->y.v;
        move_frames = body->duration;
        y_step /= move_frames;
        motion->velocity_y.v = y_step;

        z_offset = 0x00A00000;
        raised_z_2 = motion->z.v + z_offset;
        motion->velocity_z.v =
            (target_pos->z.v - raised_z_2) / body->duration;
        create_random_rotation_sprite_effect(body, motion, body->duration);
        create_random_rotation_sprite_effect(body, motion, body->duration);
        create_random_rotation_sprite_effect(body, motion, body->duration);
        body->timer = 0;
        break;

    case WALL_OF_ICE_SPELL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (body->timer < body->duration) {
            break;
        }
        create_derock_arrival_sprite(body, motion);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        body->timer = 0;
        body->spell.phase++;
        break;

    case WALL_OF_ICE_SPELL_ARRIVE:
        if (body->timer < 0x10) {
            break;
        }
        create_ice_wall_spell_sprite(body, motion);
        body->timer = 0;
        body->spell.phase++;
        break;

    case WALL_OF_ICE_SPELL_CREATE:
        if (body->timer < 0x11) {
            break;
        }
        if (body->spawn_kind != 0) {
            ActorRecord *effect = create_wall_of_ice_actor(body->spawn_kind, body->x, body->y,
                                         body->z);
            s32 intensity;
            s16 clamped_intensity;
            u32 effect_id;
            s32 random_bits;

            func_80042640(effect, 52);
            random_bits = generate_random_value();
            effect_id = body->spell.variant;
            intensity = effect_id >> 1;
            intensity += effect_id << 1;
            intensity += random_bits & 3;
            intensity += 16;
            clamped_intensity = intensity;
            if (intensity >= 256) {
                clamped_intensity = 255;
            }
            effect->creature.hp = clamped_intensity;
            effect->creature.max_hp = clamped_intensity;
        }
        body->timer = 0;
        body->spell.phase++;
        break;

    case WALL_OF_ICE_SPELL_WAIT_PARTS:
        if (body->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(body);
        break;

    case WALL_OF_ICE_SPELL_FLY_IN_VAIN:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (body->timer >= body->duration) {
            body->spell.phase = WALL_OF_ICE_SPELL_WAIT_PARTS;
            body->timer = 0;
        }

    }

    body->child_updates = 0;
}
