#include "shared/record_ptrs.h"
#include "shared/monster_ids.h"
#include "engine/graphics/sprite_animation.h"
#include "shared/audio_commands.h"
/* Launched tile effects, randomized rotating particles, and actor creation at the destination. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/spell/derock.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/system.h"
#include "dungeon/effect/travel.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "shared/direction.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "engine/entity.h"
#include "dungeon/effect.h"

void (*const derock_entry)(LaunchedEffectBody *state, ObjectPosition *motion,
                           SpriteFrameState *part) = update_derock_spell;

/* Advances and spins a particle, increments its owner's counter, and removes it after its lifetime. */
void spin_and_expire_particle(RandomRotationSpriteEffectBody *body, ObjectPosition *position,
                              SpriteFrameState *sprite) {
    LaunchedEffectBody *linked_state;

    linked_state = body->owner;
    linked_state->child_updates++;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    sprite->angle_z += 0x300;
    body->ticks++;
    if (body->lifetime < body->ticks) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a randomly rotated half-scale gray sprite with copied motion, an owner link, and its
   lifetime. */
void *create_random_rotation_sprite_effect(LaunchedEffectBody *owner, ObjectPosition *origin, s16 lifetime) {
    ObjectNodeHeader *obj;
    RandomRotationSpriteEffectBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *dst;
    s32 random_value;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        obj->update_callback = spin_and_expire_particle;
        body = NODE_BODY(obj);
        body->owner = owner;
        body->ticks = 0;
        body->lifetime = lifetime;

        sprite = obj->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->source = random_rotation_particle_source;
        random_value = rand();
        sprite->angle_z = random_value % ANGLE_FULL_TURN;
        sprite->scale_x = sprite->scale_y = ONE / 2;

        register_node(obj, project_sprite_chain);
        dst = obj->position;
        *dst = *origin;
        return obj;
    }
    return NULL;
}

/*
 * Animates the sprite, counts the update in ticks and in the owner's child_updates, and marks itself for removal when
 * the animation is done.
 */
void animate_tilted_launched_sprite(TiltedLaunchedSpriteBody *body, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    LaunchedEffectBody *owner;

    owner = body->owner;
    owner->child_updates += 1;
    body->ticks += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a gray sprite with copied motion, a fixed rotation, and a starting height offset of 80 units. */
void *create_tilted_launched_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion) {
    ObjectPosition *position;
    SpriteFrameState *appearance;
    ObjectNodeHeader *object;
    TiltedLaunchedSpriteBody *body;
    SpriteSourceEntry *tilted_sprite_sources;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = animate_tilted_launched_sprite;
        appearance = object->sprite;
        body = NODE_BODY(object);
        body->owner = owner;
        body->ticks = 0;
        appearance->color.c.r = appearance->color.c.g = appearance->color.c.b = COLOR_NEUTRAL_LEVEL;
        tilted_sprite_sources = randomized_grayscale_effect_sprite_sources;
        select_record_entry_and_value(appearance, tilted_sprite_sources, 0);
        appearance->scale_x = ONE * 2;
        appearance->scale_y = ONE;
        appearance->angle_z = 3 * ANGLE_QUARTER_TURN;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.v = source_motion->x.v;
        position->y.v = source_motion->y.v;
        position->z.v = source_motion->z.v + 0x500000;
        position->velocity_x.v = source_motion->velocity_x.v;
        position->velocity_y.v = source_motion->velocity_y.v;
        position->velocity_z.v = source_motion->velocity_z.v;
        return object;
    } else {
        return NULL;
    }
}

/* Advances sprite animation, creates a gray child at count 8, and removes the effect at count 16. */
void update_derock_arrival_sprite(CountedSpriteEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    LaunchedEffectBody *owner;
    s16 count;

    owner = body->owner;
    owner->child_updates++;

    count = ++body->ticks;

    switch (count) {
    case 8:
        create_tilted_launched_sprite(body->owner, position);
        break;
    case 0x10:
        NODE_MARK_REMOVE(body);
        break;
    }
    advance_sprite_animation_and_textures(sprite);
}

/* Creates a blue-tinted sprite with copied motion and installs the callback that advances its timed
   target effect. */
void *create_derock_arrival_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion) {
    SpriteFrameState *display;
    ObjectNodeHeader *object;
    CountedSpriteEffectBody *body;
    ObjectPosition *position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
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
        display->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        display->tpage_abr |= BLEND_ADD;
        display->flags |= SPRITE_OWN_CLUT;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.v = source_motion->x.v;
        position->y.v = source_motion->y.v;
        position->z.v = source_motion->z.v;
        position->velocity_x.v = source_motion->velocity_x.v;
        position->velocity_y.v = source_motion->velocity_y.v;
        position->velocity_z.v = source_motion->velocity_z.v;
        return object;
    }
    return NULL;
}

/*
 * Animates the sprite, counts the update in the owner's child_updates and marks itself for removal when the animation
 * is done.
 */
void animate_sprite_once_counting_owner_ticks(SpriteEffectWithDataBody *object_ref, ObjectPosition *unused_position,
                                              SpriteFrameState *sprite) {
    object_ref->owner->child_updates += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(object_ref);
    }
}

/* Creates a gray sprite with copied motion, 160 units lower; it counts itself in the owner while it
   animates. */
ObjectNodeHeader *create_ice_wall_spell_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion) {
    ObjectNodeHeader *obj;
    SpriteEffectWithDataBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *position;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        obj->update_callback = animate_sprite_once_counting_owner_ticks;
        sprite = obj->sprite;
        body = NODE_BODY(obj);
        body->owner = owner;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE * 5 / 4;
        select_record_entry_and_value(sprite, sprite_effect_with_data_sprite_sources, 0);
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->x.v = source_motion->x.v;
        position->y.v = source_motion->y.v;
        position->z.v = source_motion->z.v + 0xA00000;
        position->velocity_x.v = source_motion->velocity_x.v;
        position->velocity_y.v = source_motion->velocity_y.v;
        position->velocity_z.v = source_motion->velocity_z.v;
        return obj;
    }

    return NULL;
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

static __inline__ void fly_without_ice_wall(LaunchedEffectBody *body, ObjectPosition *target_pos) {
    s32 ground_z = primary_actor_record->creature.ground_height << 16;

    target_pos->z.v = ground_z;
    body->spell.phase = WALL_OF_ICE_SPELL_FLY_IN_VAIN;
}

/* Launches an effect toward a checked tile, emits timed visuals, and creates an actor there when allowed. */
void update_derock_spell(LaunchedEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *owner;
    ObjectNodeHeader *owner_header;
    SpriteFrameState *owner_sprite;
    ObjectPosition *source_pos;
    SpriteFrameState *origin;
    ObjectPosition destination;
    SVECTOR offset_or_distance;
    u16 facing_flags;
    u16 map_flags;
    s32 state_id;
    u16 source_z;
    s32 axis;
    ObjectPosition *target_pos;
    s32 target_z;
    SpriteFrameState *caster_sprite;
    s32 dir;
    ActorRecord *player_actor;
    s32 tile_coord;
    s32 delta_x;
    s32 offset_z;
    s32 delta_y;
    s32 delta_z;
    s32 y_step;
    s32 move_frames;
    s32 offset_z_fixed;
    s32 z_offset;

    body->timer++;
    state_id = body->spell.phase;
    owner = body->spell.caster;

    switch (state_id) {
    case WALL_OF_ICE_SPELL_BEGIN:

        origin = &reference_tile_object;
        caster_sprite = NODE_HEADER(owner)->sprite;
        dir = FACING_DIRECTION(primary_actor_record->creature.facing);
        owner->creature.facing = get_rounded_facing_and_rounding_flag(caster_sprite->tile_x, caster_sprite->tile_y,
                                                                      origin->tile_x + dir_step_x[dir],
                                                                      origin->tile_y + dir_step_y[dir], &facing_flags);
        body->timer = 0;
        body->spell.phase++;
        body->direction = FACING_DIRECTION(owner->creature.facing);
        body->spawn_kind = WALL_SPAWN_NONE;
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case WALL_OF_ICE_SPELL_AT_CASTER:
        owner_header = NODE_HEADER(owner);
        owner_sprite = owner_header->sprite;
        if (get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &offset_or_distance, 0) == NULL) {
            if (!(owner_header->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        source_pos = owner_header->position;
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        source_z = source_pos->z.w.i;
        position->z.w.i = source_z;
        if (!(owner_header->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += offset_or_distance.vx;
            position->y.w.i += offset_or_distance.vy;
            position->z.w.i += offset_or_distance.vz;
        } else {
            position->z.w.i = source_z - 64;
        }
        if (!(*body->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        target_pos = &destination;
        /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
         * consulted. Retail compiles it as written. */
        if ((owner_header->flags | NODE_EFFECT_STRUCK) != 0) {
            ActorRecord *player = primary_actor_record;

            body->tile_x = reference_tile_object.tile_x + dir_step_x[FACING_DIRECTION(player->creature.facing)];
            body->tile_y = reference_tile_object.tile_y + dir_step_y[FACING_DIRECTION(player->creature.facing)];
        } else {
            body->tile_x = reference_tile_object.tile_x + dir_step_x[body->direction];
            body->tile_y = reference_tile_object.tile_y + dir_step_y[body->direction];
        }

        tile_coord = body->tile_x;
        target_pos->x.w.i = tile_center(tile_coord);
        tile_coord = body->tile_y;
        player_actor = primary_actor_record;
        target_pos->y.w.i = tile_center(tile_coord);
        target_pos->z.w.i = player_actor->creature.ground_height - HEIGHT_STEP;
        target_pos->z.w.i = get_surface_height_at_record(target_pos);
        body->surface_height = target_pos->z.w.i;
        get_offset_map_cell_value_and_flags(body->tile_x - 1, body->tile_y, MAP_DIR_POS_X, &map_flags);
        if (map_flags & TILE_OCCUPANT_COUNT_MASK) {
            fly_without_ice_wall(body, target_pos);
        } else {
            target_z = target_pos->z.w.i;

            if (target_z > TERRAIN_NO_FLOOR) {
                fly_without_ice_wall(body, target_pos);
            } else if (is_position_blocked_or_without_floor(target_pos->x.w.i, target_pos->y.w.i, target_z) != 0) {
                fly_without_ice_wall(body, target_pos);
            } else if (increment_bounded_counter() == 0) {
                fly_without_ice_wall(body, target_pos);
            } else {
                /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
                 * consulted. Retail compiles it as written. */
                if ((owner_header->flags | NODE_EFFECT_STRUCK) != 0) {
                    body->spawn_kind = WALL_SPAWN_PLAYER_SIDE;
                } else {
                    body->spawn_kind = WALL_SPAWN_OTHER_SIDE;
                }
                body->spell.phase++;
            }
        }

        axis = 1;
        delta_x = target_pos->x.w.i - position->x.w.i;
        delta_x = abs(delta_x);
        offset_or_distance.vx = delta_x;
        delta_y = target_pos->y.w.i - position->y.w.i;
        delta_y = abs(delta_y);
        offset_or_distance.vy = delta_y;
        offset_z = position->z.w.i + 160;
        delta_z = target_pos->z.w.i - offset_z;
        delta_z = abs(delta_z);
        offset_or_distance.vz = delta_z;
        body->duration = delta_x;
        do {
            s32 axis_delta;

            axis_delta = (&offset_or_distance.vx)[axis];
            if (body->duration < axis_delta) {
                body->duration = (&offset_or_distance.vx)[axis];
            }
            axis++;
        } while (axis < 3);
        body->duration =
            (body->duration >> 4) + (body->duration >> 5);
        if (body->duration == 0) {
            body->duration = 1;
        }
        position->velocity_x.v =
            (target_pos->x.v - position->x.v) / body->duration;

        y_step = target_pos->y.v - position->y.v;
        move_frames = body->duration;
        y_step /= move_frames;
        position->velocity_y.v = y_step;

        z_offset = WORLD_UNITS(160);
        offset_z_fixed = position->z.v + z_offset;
        position->velocity_z.v =
            (target_pos->z.v - offset_z_fixed) / body->duration;
        create_random_rotation_sprite_effect(body, position, body->duration);
        create_random_rotation_sprite_effect(body, position, body->duration);
        create_random_rotation_sprite_effect(body, position, body->duration);
        body->timer = 0;
        break;

    case WALL_OF_ICE_SPELL_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (body->timer < body->duration) {
            break;
        }
        create_derock_arrival_sprite(body, position);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        body->timer = 0;
        body->spell.phase++;
        break;

    case WALL_OF_ICE_SPELL_ARRIVE:
        if (body->timer < 16) {
            break;
        }
        create_ice_wall_spell_sprite(body, position);
        body->timer = 0;
        body->spell.phase++;
        break;

    case WALL_OF_ICE_SPELL_CREATE:
        if (body->timer < 17) {
            break;
        }
        if (body->spawn_kind != WALL_SPAWN_NONE) {
            ActorRecord *spawned_actor = spawn_wall_of_ice(body->spawn_kind, body->tile_x, body->tile_y,
                                                           body->surface_height);
            s32 rolled_hp;
            s16 starting_hp;
            u32 variant;
            s32 random_bits;

            init_monster_from_stats(spawned_actor, MONSTER_WALL_OF_ICE);
            random_bits = generate_random_value();
            variant = body->spell.variant;
            rolled_hp = variant >> 1;
            rolled_hp += variant << 1;
            rolled_hp += random_bits & 3;
            rolled_hp += 16;
            starting_hp = rolled_hp;
            if (rolled_hp >= SPELL_WALL_HP_OVERFLOW) {
                starting_hp = SPELL_WALL_HP_MAX;
            }
            spawned_actor->creature.hp = starting_hp;
            spawned_actor->creature.max_hp = starting_hp;
        }
        body->timer = 0;
        body->spell.phase++;
        break;

    case WALL_OF_ICE_SPELL_WAIT_PARTS:
        if (body->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(body);
        break;

    case WALL_OF_ICE_SPELL_FLY_IN_VAIN:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        if (body->timer >= body->duration) {
            body->spell.phase = WALL_OF_ICE_SPELL_WAIT_PARTS;
            body->timer = 0;
        }
    }

    body->child_updates = 0;
}
