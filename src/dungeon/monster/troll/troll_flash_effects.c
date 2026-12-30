#include "shared/dungeon_item_entries.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/graphics/sprite_animation.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/dungeon_height_query.h"
/* Troll color flashes, moving effects, attachments, and actor creation. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/troll/troll_flash_effects.h"
#include "shared/object_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "shared/item_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/troll.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/direction.h"

/* Fade the primitive color by one step and mark the node for removal when the counter reaches zero. */
void update_stepped_rgb_flash(FlashLineBody *fade_state, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;

    fade_state->blue -= 0x40;
    red = fade_state->red - 0x40;
    fade_state->red = red;
    fade_state->green -= 0x40;
    sprite->color.c.r = red;
    sprite->color.c.g = fade_state->green;
    sprite->color.c.b = fade_state->blue;
    fade_state->remaining--;
    if (fade_state->remaining <= 0) {
        NODE_MARK_REMOVE(fade_state);
    }
}

/* Decrement the countdown, update three scaled output components, and flag completion. */
void update_normalized_gray_fade(ActorActionEffectBody *countdownState, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    s32 scaledRemaining;
    u16 remainingCount;

    remainingCount = countdownState->remaining_count - 1;
    scaledRemaining = ((remainingCount << 16) >> 9) / countdownState->divisor;
    countdownState->remaining_count = remainingCount;
    sprite->color.c.r = scaledRemaining;
    sprite->color.c.b = scaledRemaining;
    sprite->color.c.g = scaledRemaining;
    if (countdownState->remaining_count <= 0) {
        NODE_MARK_REMOVE(countdownState);
    }
}

/* Advance the RGB fade toward black and set completion flags when it ends. */
void update_saved_rgb_fade(FlashLineBody *fade, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 remaining;

    remaining = --fade->remaining;
    sprite->color.c.r = (fade->red * remaining) / fade->total_ticks;
    sprite->color.c.g = (fade->green * fade->remaining) / fade->total_ticks;
    sprite->color.c.b = (fade->blue * fade->remaining) / fade->total_ticks;

    if (fade->remaining <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}

/* Update the effect transform, fade its color, and mark expiration when its timer runs out. */
void update_growing_rotating_flash(GrowingRotatingFlashBody *effect, ObjectPosition *unused_position,
                                   SpriteFrameState *sprite) {
    u16 scale;
    s16 ticks_left;
    s8 intensity;

    scale = sprite->scale_y + 0x78;
    sprite->scale_x = sprite->scale_y = scale;
    sprite->angle_z += 0x2BC;

    ticks_left = --effect->lifetime;
    if (ticks_left < 12) {
        intensity = (ticks_left << 7) / 12;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    }

    if (effect->lifetime <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* GrowingLandingEffectBody.landed records first ground contact. */
enum TrollParticleLanding {
    TROLL_PARTICLE_AIRBORNE = 0, /* Check for first contact with the ground */
    TROLL_PARTICLE_LANDED = 1, /* End the particle lifetime when it touches the ground */
};

/* Updates effect motion, handles collisions, grows the sprite, and flags expiration. */
void grow_effect_until_landing_or_expiry(GrowingLandingEffectBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    s32 height;

    position->x.v += effect->velocity_x;
    effect->velocity_x += effect->acceleration_x;
    if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i, position->z.w.i) << 16) {
        position->x.v -= effect->velocity_x;
        effect->velocity_x = 0;
        effect->acceleration_x = 0;
    }

    position->y.v += effect->velocity_y;
    effect->velocity_y += effect->acceleration_y;
    if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i, position->z.w.i) << 16) {
        position->y.v -= effect->velocity_y;
        effect->velocity_y = 0;
        effect->acceleration_y = 0;
    }

    position->z.v += effect->velocity_z;
    effect->velocity_z += effect->acceleration_z;
    height = position->z.w.i;
    if (sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 0x10 < height) {
        effect->velocity_z = 0;
        position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 17;
        position->z.w.frac = 0;
        if (effect->landed == TROLL_PARTICLE_AIRBORNE) {
            effect->landed = TROLL_PARTICLE_LANDED;
            effect->ticks_left = 0;
        }
    }

    effect->updates++;
    if ((effect->updates & 3) == 0) {
        advance_sprite_animation_and_textures(sprite);
    }

    sprite->scale_x += 100;
    if (sprite->scale_x > ONE) {
        sprite->scale_x = ONE;
    }

    sprite->scale_y += 100;
    if (sprite->scale_y > ONE) {
        sprite->scale_y = ONE;
    }

    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Starting channel level of the bow gun flash and its saved fade color. */
#define TROLL_SHOT_FLASH_LEVEL 0xA0 /* Start all three flash channels and their fade at the same brightness */

/* Creates Troll's flashing attack lines, aimed at the target on a hit, or at the stored target tile on a miss or
 * with no target. */
void create_targeted_motion_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite,
                                   ActorRecord *actor) {
    SVECTOR offset;
    ObjectNodeHeader *effect;
    void *effect_node;
    s32 (*draw_callback)(struct FlashLineBody *, ObjectPosition *, SpriteFrameState *);
    ObjectPosition *coords;
    FlashLineBody *effect_state;
    SpriteFrameState *source;
    SpriteFrameState *sprite;
    ObjectPosition *target_coords;
    SignedPair16 *direction_table;
    ActorRecord *tracked_target;
    s32 delta_x;
    s32 delta_z;
    s32 fallback_x;
    s32 fallback_y;
    u32 miss_mask;
    u32 property_flags;
    s32 effect_x;
    s16 *x_entry;
    s32 x_offset;
    s32 target_x;
    u32 y_table_addr;
    s16 *y_entry;
    s32 y_offset;
    s32 effect_coord;
    s32 grid_x_bits;
    s32 tile_facing_or_address;
    s32 grid_y;
    s32 scaled_x;
    s32 scaled_y;
    s32 target_y_delta_or_origin;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect == NULL) {
        return;
    }

    effect_node = effect;
    draw_callback = draw_linked_segmented_motion_lines;
    effect_state = NODE_BODY(effect);
    effect_state->remaining = 2;
    effect_state->total_ticks = 2;
    effect->update_callback = update_stepped_rgb_flash;
    register_node(effect_node, draw_callback);

    sprite = effect->sprite;
    sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

    coords = effect->position;
    coords->x.w.i = position->x.w.i;
    coords->y.w.i = position->y.w.i;
    coords->z.w.i = position->z.w.i;

    source = NODE_HEADER(body)->sprite;
    if (get_sprite_attachment_offset(source->source, source, &offset, 0) != NULL) {
        coords->x.w.i += offset.vx;
        coords->y.w.i += offset.vy;
        coords->z.w.i += offset.vz;
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
    } else {
        coords->z.w.i -= 20;
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
    }
    sprite->color.c.b = TROLL_SHOT_FLASH_LEVEL;
    sprite->color.c.g = TROLL_SHOT_FLASH_LEVEL;
    sprite->color.c.r = TROLL_SHOT_FLASH_LEVEL;
    effect_state->red = TROLL_SHOT_FLASH_LEVEL;
    effect_state->green = sprite->color.c.g;

    effect_state->blue = sprite->color.c.b;

    if (actor->creature.target == NULL) {
        effect_state->vector_x.w.frac = effect_state->vector_y.w.frac =
            effect_state->vector_z.w.frac = 0;
        tile_facing_or_address = (u8)actor->creature.target_tile_y;
    } else {
        property_flags = actor->creature.property_flags;
        miss_mask = ACTOR_ATTACK_MISSED;
        if ((property_flags & miss_mask) == 0) {
            direction_table = troll_facing_effect_xy_offsets;
            effect_state->vector_x.w.frac = effect_state->vector_y.w.frac =
                effect_state->vector_z.w.frac = 0;

            tile_facing_or_address = (u16)actor->creature.facing;
            tracked_target = actor->creature.target;
            effect_x = coords->x.w.i;
            tile_facing_or_address = (u32)tile_facing_or_address >> 7;
            tile_facing_or_address &= 0x1C;
            tile_facing_or_address += (u32)direction_table; /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
            x_entry = (s16 *)tile_facing_or_address; /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
            target_coords = NODE_HEADER(tracked_target)->position;
            x_offset = *x_entry;
            target_x = target_coords->x.w.i;
            x_offset <<= 4;
            delta_x = target_x - effect_x;
            delta_x -= x_offset;
            effect_state->vector_x.w.i = delta_x / 2;

            y_table_addr = (u16)actor->creature.facing;
            target_y_delta_or_origin = target_coords->y.w.i;
            effect_coord = coords->y.w.i;
            y_table_addr = (y_table_addr >> 7) & 0x1C;
            y_table_addr += (u32)direction_table; /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
            y_entry = (s16 *)y_table_addr; /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
            y_offset = y_entry[1];
            target_y_delta_or_origin -= effect_coord;
            y_offset <<= 4;
            target_y_delta_or_origin -= y_offset;
            /* The drawer doubles the shot vector, so halve the distance toward zero. */
            target_y_delta_or_origin += (target_y_delta_or_origin < 0);
            target_y_delta_or_origin >>= 1;
            effect_state->vector_y.w.i = target_y_delta_or_origin;

            effect_coord = coords->z.w.i;
            delta_z = target_coords->z.w.i - effect_coord;
            delta_z -= entity_height_offsets[actor->creature.target->creature.species] >> 1;
            effect_state->vector_z.w.i = delta_z / 2;
            return;
        }

        effect_state->vector_x.w.frac = effect_state->vector_y.w.frac =
            effect_state->vector_z.w.frac = 0;

        tile_facing_or_address = (u8)actor->creature.target_tile_y;
    };
    grid_x_bits = (u8)actor->creature.target_tile_x;
    tile_facing_or_address <<= 24;
    grid_y = tile_facing_or_address >> 24;
    grid_x_bits <<= 24;
    tile_facing_or_address = grid_x_bits >> 24;
    if (grid_x_bits < 0) {
        tile_facing_or_address = -tile_facing_or_address;
    }
    if ((s16)grid_y < 0) {
        grid_y = -grid_y;
    }
    scaled_x = tile_facing_or_address << 16;
    target_y_delta_or_origin = coords->x.w.i;
    scaled_x >>= 10;
    target_y_delta_or_origin -= TILE_SIZE / 2;

    fallback_x = scaled_x - target_y_delta_or_origin;
    effect_state->vector_x.w.i = fallback_x / 2;
    target_y_delta_or_origin = coords->y.w.i;
    scaled_y = (grid_y << 16) >> 10;
    effect_state->vector_z.w.i = 0;
    target_y_delta_or_origin -= TILE_SIZE / 2;
    fallback_y = scaled_y - target_y_delta_or_origin;
    effect_state->vector_y.w.i = fallback_y / 2;
}

/* Create Troll's fading ranged-attack effect at the target on a hit, or at the stored target tile when its x is
 * negative. */
void create_troll_ranged_target_effect(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *sprite_template,
                                       ActorRecord *actor) {
    ObjectNodeHeader *effect;
    ActorActionEffectBody *effect_state;
    SpriteFrameState *effect_sprite;
    ObjectPosition *linked_pos;
    ObjectPosition *effect_position;
    SVECTOR pos_offset;

    if (actor->creature.target == NULL && actor->creature.target_tile_x >= 0) {
        return;
    }
    effect = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (effect == NULL) {
        return;
    }
    effect_state = NODE_BODY(effect);
    effect_state->remaining_count = 0xa;
    effect_state->divisor = 0xa;
    effect->update_callback = update_normalized_gray_fade;
    effect_state->facing = actor->creature.facing;
    effect_sprite = effect->sprite;
    *effect_sprite = *sprite_template;
    effect_sprite->scale_x = effect_sprite->scale_y = ONE;
    effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
    effect_sprite->flags &= ~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    register_node(effect, project_sprite_chain);
    effect_sprite->frameTable = &troll_ranged_effect_direction_frames;
    select_sprite_entry(effect_sprite,
                        troll_ranged_effect_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                        0);
    effect_position = effect->position;
    if (actor->creature.target != NULL && (actor->creature.property_flags & ACTOR_ATTACK_MISSED) == 0) {
        SignedPair16 *direction_offsets = troll_facing_effect_xy_offsets;
        linked_pos = NODE_HEADER(actor->creature.target)->position;
        effect_position->x.w.i = linked_pos->x.w.i -
                                 (direction_offsets[FACING_DIRECTION(actor->creature.facing)].x * 16);
        effect_position->y.w.i = linked_pos->y.w.i -
                                 (direction_offsets[FACING_DIRECTION(actor->creature.facing)].y * 16);
        effect_position->z.w.i = linked_pos->z.w.i -
                                 (entity_height_offsets[actor->creature.target->creature.species] >> 1);
        return;
    }
    if (actor->creature.target_tile_x < 0) {
        SpriteFrameState *source_data;
        s32 tile_x, tile_y;
        actor->creature.target_tile_x = -actor->creature.target_tile_x;
        if (actor->creature.target_tile_y < 0) {
            actor->creature.target_tile_y = -actor->creature.target_tile_y;
        }
        tile_x = actor->creature.target_tile_x;
        effect_position->x.w.i = tile_center(tile_x);
        tile_y = actor->creature.target_tile_y;
        effect_position->y.w.i = tile_center(tile_y);
        effect_position->z.w.i = source_pos->z.w.i;
        source_data = NODE_HEADER(body)->sprite;
        if (get_sprite_attachment_offset(source_data->source, source_data, &pos_offset, 0) != NULL) {
            effect_position->z.w.i += pos_offset.vz;
            return;
        }
        effect_position->z.w.i -= 40;
    }
}

/* Creates a flash line 80 units above the position, with a random color and direction, that fades out. */
void spawn_random_color_burst_particle(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite,
                                       ActorRecord *unused_actor) {
    ObjectNodeHeader *node;
    s32 angle;
    SpriteFrameState *effect_sprite;
    s32 planar_radius;
    FlashLineBody *effect_state;
    void *init_obj;
    ObjectPosition *effect_pos;
    u8 green;
    u8 blue;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        init_obj = node;
        effect_state = NODE_BODY(node);
        effect_state->remaining = 6;
        effect_state->total_ticks = 6;
        node->update_callback = &update_saved_rgb_fade;
        register_node(init_obj, draw_linked_segmented_motion_lines);
        effect_sprite = node->sprite;
        effect_sprite->tpage_abr = BLEND_ADD_QUARTER;
        effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_pos = node->position;
        effect_pos->x.w.i = position->x.w.i;
        effect_pos->y.w.i = position->y.w.i;
        effect_pos->z.w.i =
            position->z.w.i - 80;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.c.r = rand();
        effect_sprite->color.c.g = rand();
        effect_sprite->color.c.b = rand();
        effect_state->red = effect_sprite->color.c.r;
        green = effect_sprite->color.c.g;
        effect_state->green = green;
        blue = effect_sprite->color.c.b;
        effect_state->vector_x.w.frac = effect_state->vector_y.w.frac =
            effect_state->vector_z.w.frac = 0;
        effect_state->blue = blue;
        angle = rand() & ANGLE_MASK;
        planar_radius =
            (body->tail.scratch.troll.flash_radius * rcos(angle)) >> 12;
        effect_state->vector_z.w.i =
            (body->tail.scratch.troll.flash_radius * rsin(angle)) >> 12;
        angle = rand() & ANGLE_MASK;
        effect_state->vector_x.w.i =
            (planar_radius * rcos(angle)) >> 12;
        effect_state->vector_y.w.i =
            (planar_radius * rsin(angle)) >> 12;
    }
}

/* Spawns a growing, rotating flash at an offset from the supplied position. */
void spawn_growing_rotating_flash(ActorRecord *unused_actor, ObjectPosition *position,
                                  SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *object;
    GrowingRotatingFlashBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *object_pos;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->lifetime = 28;
        body->duration = 28;
        object->update_callback = &update_growing_rotating_flash;
        register_node(object, project_sprite_chain);
        sprite = object->sprite;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        object_pos = object->position;
        object_pos->x.v = position->x.v;
        object_pos->y.v = position->y.v;
        object_pos->z.v = position->z.v - WORLD_UNITS(80U);
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = 0x190;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        body->source_copy = troll_rotating_flash_sprite_source;
        sprite->source = &body->source_copy;
    }
}

/* Keeps the attachment on its owner, sized by the owner's frame. Removes it once the owner is being removed or
 * no longer shows the frames of its rest, asleep or out of MP. */
void update_tracked_attachment_sprite(TrackedAttachmentSpriteBody *body, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    ObjectNodeHeader *owner_node;
    SpriteFrameState *owner_sprite;
    ObjectPosition *base_position;
    s16 depth_bias;
    SVECTOR position_delta;

    owner_node = NODE_HEADER(body->owner_body);
    if ((owner_node->flags & NODE_REMOVE) == 0) {
        owner_sprite = owner_node->sprite;
        depth_bias = owner_sprite->depth_bias;
        base_position = owner_node->position;
        sprite->depth_bias = depth_bias + 1;

        if (owner_sprite->frame_index == 0) {
            sprite->scale_x = sprite->scale_y = ONE / 4;
        }
        if (owner_sprite->frame_index == 1) {
            sprite->scale_x = sprite->scale_y = 0x700;
        }
        if (owner_sprite->frame_index == 2) {
            sprite->scale_x = sprite->scale_y = ONE * 5 / 8;
        }
        if (owner_sprite->frame_index == 3) {
            sprite->scale_x = sprite->scale_y = 0x700;
        }
        if (owner_sprite->frame_index == 4) {
            sprite->scale_x = sprite->scale_y = ONE / 4;
        }

        position->x.w.i = base_position->x.w.i;
        position->y.w.i = base_position->y.w.i;
        position->z.w.i = base_position->z.w.i;

        if (get_sprite_attachment_offset(
                owner_node->sprite->source, owner_node->sprite, &position_delta, 0) != NULL) {
            position->x.w.i += position_delta.vx;
            position->y.w.i += position_delta.vy;
            position->z.w.i += position_delta.vz;
        }

        if (owner_sprite->frameTable == troll_sword_sleep_direction_frames ||
            owner_sprite->frameTable == troll_hammer_sleep_direction_frames ||
            owner_sprite->frameTable == troll_bow_gun_sleep_direction_frames) {
            return;
        }
    }

    NODE_MARK_REMOVE(body);
}

/* Creates a render object at the supplied position with an optional owner offset. */
void create_tracked_attachment_sprite(ActorRecord *body, ObjectPosition *base_position,
                                      SpriteFrameState *unused_sprite) {
    SVECTOR offset;
    ObjectNodeHeader *object;
    TrackedAttachmentSpriteBody *attachment;
    SpriteFrameState *render;
    SpriteFrameState *owner_sprite;
    ObjectPosition *position;

    object = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        attachment = NODE_BODY(object);
        attachment->owner_body = body;
        object->update_callback = &update_tracked_attachment_sprite;
        register_node(object, project_sprite_chain);

        render = object->sprite;
        render->tpage_abr = BLEND_ADD;
        render->depth_bias = 8;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = object->position;
        position->x.v = base_position->x.v;
        position->y.v = base_position->y.v;
        position->z.v = base_position->z.v;

        owner_sprite = NODE_HEADER(body)->sprite;
        if (get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &offset, 0) != NULL) {
            position->x.w.i += offset.vx;
            position->y.w.i += offset.vy;
            position->z.w.i += offset.vz;
        }

        render = object->sprite;
        render->scale_x = render->scale_y = ONE / 2;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        attachment->source_copy = troll_tracked_attachment_sprite_source;
        render->source = &attachment->source_copy;
    }
}

/* Creates Troll. The spawn code (the level of a wild one, the saved weapon of a familiar) picks the weapon; a helper
 * keeps the hammer. A wild one may start asleep. */
ActorRecord *spawn_troll(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    u8 saved_tile_x = tile_x;
    u8 saved_tile_y = tile_y;
    ActorRecord *spawned_actor;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;

    spawned_actor = NULL;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        spawned_actor = NODE_BODY(object);
        object->update_callback = update_monster_motion_and_facing_second;
        spawned_actor->creature.species = MONSTER_TROLL;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_y;
        sprite->frameTable = troll_sword_idle_direction_frames;
        actor = spawned_actor;
        spawned_actor->creature.carried_item.subtype = ITEM_HAMMER;
        spawned_actor->creature.carried_item.kind = ITEM_KIND_SWORD;
        spawned_actor->creature.carried_item.flags = ITEM_IN_USE;
        if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            if (entity_spawn_variant_code < TROLL_BOW_GUN_MIN_VARIANT) {
                spawned_actor->creature.carried_item.subtype = ITEM_HAMMER;
            } else if (entity_spawn_variant_code < TROLL_SWORD_MIN_VARIANT) {
                spawned_actor->creature.carried_item.subtype = ITEM_BOW_GUN;
            } else {
                spawned_actor->creature.carried_item.subtype = ITEM_TROLL_SWORD;
            }
        } else if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) >= MONSTER_SPAWN_HELPER) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            if (entity_spawn_variant_code < TROLL_BOW_GUN_MIN_VARIANT) {
                spawned_actor->creature.carried_item.subtype = ITEM_HAMMER;
            } else if (entity_spawn_variant_code < TROLL_SWORD_MIN_VARIANT) {
                spawned_actor->creature.carried_item.subtype = ITEM_BOW_GUN;
            } else {
                spawned_actor->creature.carried_item.subtype = ITEM_TROLL_SWORD;
            }

            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0 &&
                !(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP) &&
                (generate_random_value() & 1)) {
                set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP,
                                               NEW_MONSTER_SLEEP_TIME());
                switch (spawned_actor->creature.carried_item.subtype) {
                case ITEM_TROLL_SWORD:
                    if (sprite->frameTable != troll_sword_sleep_direction_frames) {
                        sprite->frameTable = troll_sword_sleep_direction_frames;
                    }
                    break;
                case ITEM_HAMMER:
                    if (sprite->frameTable != troll_hammer_sleep_direction_frames) {
                        sprite->frameTable = troll_hammer_sleep_direction_frames;
                    }
                    break;
                case ITEM_BOW_GUN:
                    if (sprite->frameTable != troll_bow_gun_sleep_direction_frames) {
                        sprite->frameTable = troll_bow_gun_sleep_direction_frames;
                    }
                    break;
                }
            }
        }
        init_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_troll_turn;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
        switch (spawned_actor->creature.carried_item.subtype) {
        case ITEM_TROLL_SWORD:
            if (sprite->frameTable != troll_sword_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_sword_idle_direction_frames, spawned_actor->creature.facing);
            }
            break;
        case ITEM_HAMMER:
            if (sprite->frameTable != troll_hammer_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_hammer_idle_direction_frames, spawned_actor->creature.facing);
            }
            break;
        case ITEM_BOW_GUN:
            if (sprite->frameTable != troll_bow_gun_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_idle_direction_frames, spawned_actor->creature.facing);
            }
            break;
        }
    }
    return spawned_actor;
}
