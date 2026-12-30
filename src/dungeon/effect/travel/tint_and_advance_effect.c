#include "shared/actor_status_ids.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "engine/graphics/sprite_list.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
#include "shared/dungeon_height_query.h"
/* Moving target effects, tint changes, radial sprite emission, and shaded point rendering. */
#include "dungeon/spell/deamirror.h"
#include "dungeon/effect/travel.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "sdk/libgpu.h"
#include "dungeon/actor/status.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/item.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect.h"
#include "dungeon/system.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/data.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/screen.h"
#include "dungeon.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/travel/jittered_spark.h"
#include "shared/game_work.h"

void (*const deamirror_entry)(TrackingEffect *, ObjectPosition *, SpriteFrameState *) = update_deamirror_spell;

/* TrackingEffect.sound_played gates the Fire Mirror approach cue. */
enum MirrorCue {
    MIRROR_CUE_PENDING = 0, /* Check the distance to the target until the approach cue is due */
    MIRROR_CUE_PLAYED = 1, /* Prevent the cue from playing again after the projectile enters range */
};

/* TrackingEffect.flags records sprite registration after the spell is released. */
#define DEAMIRROR_SPRITE_REGISTERED 4 /* Register the released projectile with project_sprite_chain only once */

/* Runs the Fire Mirror spell: an accelerating shot that tries to give the status after its hit effect at the target,
 * or fades out on a miss. */
void update_deamirror_spell(TrackingEffect *self, ObjectPosition *motion, SpriteFrameState *projectile_sprite) {
    ActorRecord *owner;
    ObjectNodeHeader *owner_base;
    ObjectPosition *owner_motion;
    ActorRecord *target;
    s32 direction_step;
    s32 path_blocked;
    s32 velocity;
    s32 position;
    s32 over_limit;
    s32 z_pos;
    s32 target_height;
    u8 tile_x;
    s16 steps_left;
    u8 tile_y;
    ActorRecord *spawn_target;
    u32 red;
    u32 green;
    u32 blue;
    SVECTOR attach_offset;
    GpuRectBuffer texture_init;
    s32 next_x_velocity;
    s32 next_y_velocity;

    owner = self->spell.caster;
    owner_base = NODE_HEADER(owner);
    owner_motion = owner_base->position;
    switch (self->spell.phase) {
    case BLOCKABLE_SPELL_BEGIN:
        projectile_sprite->color.word = COLOR_NEUTRAL;
        projectile_sprite->scale_x = projectile_sprite->scale_y = ONE / 2;
        projectile_sprite->source = condition_projectile_sprite_source;
        self->direction = FACING_DIRECTION(owner->creature.facing);
        texture_init.words[0] = RECT_WORD(832, 256);
        texture_init.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(condition_projectile_ellipse_parameters, &texture_init, ELLIPSE_CLEAR_RECT,
                              ELLIPSE_OPAQUE);
        self->spell.phase++;

    /* fallthrough */
    case BLOCKABLE_SPELL_AIM:
        if (get_sprite_attachment_vector(owner_base->sprite->source,
                                         owner_base->sprite, &attach_offset, 0) == NULL) {
            if ((owner_base->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                break;
            }
        }

        motion->x.w.i = owner_motion->x.w.i;
        motion->y.w.i = owner_motion->y.w.i;
        if (owner_base->sprite->flags & SPRITE_OFFSCREEN) {
            motion->z.w.i = owner_motion->z.w.i - 64;
        } else {
            motion->z.w.i = owner_motion->z.w.i + attach_offset.vz;
        }

        if ((*self->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }
        if ((self->flags & DEAMIRROR_SPRITE_REGISTERED) == 0) {
            register_node(NODE_HEADER(self), project_sprite_chain);
            projectile_sprite->tpage_abr = BLEND_ADD;
            projectile_sprite->color.c.r = projectile_sprite->color.c.g = projectile_sprite->color.c.b =
                COLOR_NEUTRAL_LEVEL;
            projectile_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            self->flags |= DEAMIRROR_SPRITE_REGISTERED;
        }

        if (owner->creature.target != NULL) {
            s32 target_coord;
            s32 origin_coord;
            ObjectPosition *target_position;
            SpriteFrameState *owner_sprite;
            ActorRecord *target_actor;
            u8 target_type;
            u8 *height_table;
            u8 tile_coord;
            target_position = NODE_HEADER(owner->creature.target)->position;
            self->target_x = target_position->x.w.i;
            self->target_y = target_position->y.w.i;
            height_table = entity_height_offsets;
            target_actor = owner->creature.target;
            target_type = target_actor->creature.species;
            self->target_z = target_position->z.w.i - (height_table[target_type] + 32);

            owner_sprite = NODE_HEADER(owner)->sprite;
            tile_coord = owner_sprite->tile_x + dir_step_x[self->direction];
            self->current_tile.tile.x = tile_coord;
            self->previous_tile.tile.x = tile_coord;
            tile_coord = owner_sprite->tile_y + dir_step_y[self->direction];
            self->current_tile.tile.y = tile_coord;
            self->previous_tile.tile.y = tile_coord;
            target_coord = owner->creature.target_tile_x;
            origin_coord = owner_sprite->tile_x;
            if (target_coord == origin_coord) {
                target_coord = owner->creature.target_tile_y;
                origin_coord = owner_sprite->tile_y;
            }
            self->tiles_left = abs(target_coord - origin_coord) + 1;
        } else {
            self->tiles_left = SPELL_ASTRAY_TILE_LIMIT;
            self->target_x = motion->x.w.i;
            self->target_y = motion->y.w.i;
            self->target_z = owner->creature.ground_height - 80;
        }
        direction_step = dir_step_x[self->direction];
        motion->velocity_x.w.i = direction_step << 3;
        direction_step = dir_step_y[self->direction];
        motion->velocity_y.w.i = direction_step << 3;
        self->unk_1C = 0;
        self->spell.phase++;
        break;

    case BLOCKABLE_SPELL_TRAVEL:
        velocity = motion->velocity_x.v;
        position = motion->x.v;
        position += velocity;
        motion->x.v = position;
        next_x_velocity = motion->velocity_x.v;
        position = next_x_velocity >> 4;
        next_x_velocity += position;
        velocity = abs(next_x_velocity);
        position = 0x200000;
        over_limit = velocity > position;
        motion->velocity_x.v = next_x_velocity;
        if (over_limit) {
            position = -0x200000;
            if (next_x_velocity > 0) {
                position = 0x200000;
            }
            motion->velocity_x.v = position;
        }
        velocity = motion->velocity_y.v;
        position = motion->y.v;
        position += velocity;
        motion->y.v = position;
        next_y_velocity = motion->velocity_y.v;
        position = next_y_velocity >> 4;
        next_y_velocity += position;
        velocity = abs(next_y_velocity);
        position = 0x200000;
        over_limit = velocity > position;
        motion->velocity_y.v = next_y_velocity;
        if (over_limit) {
            position = -0x200000;
            if (next_y_velocity > 0) {
                position = 0x200000;
            }
            motion->velocity_y.v = position;
        }

        target_height = self->target_z << 16;
        z_pos = motion->z.v;
        z_pos += (target_height - z_pos) >> 3;
        motion->z.v = z_pos;
        create_fading_trail_segment(motion, projectile_sprite);

        self->current_tile.tile.x = motion->x.w.i / TILE_SIZE;
        self->current_tile.tile.y = motion->y.w.i / TILE_SIZE;
        if (self->previous_tile.packed == self->current_tile.packed) {
            break;
        }

        if (owner->creature.target != NULL) {
            if (self->sound_played == MIRROR_CUE_PENDING) {
                if (get_byte_coordinate_chebyshev_distance((u8)self->current_tile.tile.x, (u8)self->current_tile.tile.y,
                                                           (u8)owner->creature.target_tile_x,
                                                           (u8)owner->creature.target_tile_y) < 5) {
                    self->sound_played = MIRROR_CUE_PLAYED;
                    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                }
            }
        }
        if (owner->creature.target != NULL && owner->creature.target_tile_x == self->current_tile.tile.x &&
            owner->creature.target_tile_y == self->current_tile.tile.y) {
            motion->x.w.i = self->target_x;
            motion->y.w.i = self->target_y;
            motion->z.w.i = self->target_z;
            self->spell.phase++;
            break;
        }

        tile_x = self->current_tile.tile.x;
        tile_y = self->current_tile.tile.y;
        steps_left = --self->tiles_left;
        self->previous_tile.tile.x = tile_x;
        self->previous_tile.tile.y = tile_y;
        if (steps_left != 0) {
            path_blocked = is_position_blocked_or_without_floor(
                tile_center(self->current_tile.tile.x), tile_center(self->current_tile.tile.y), motion->z.w.i);
            if (path_blocked == 0) {
                break;
            }
        }
        self->spell.phase = BLOCKABLE_SPELL_MISS;
        break;

    case BLOCKABLE_SPELL_IMPACT:
        spawn_target = owner->creature.target;
        self->child =
            create_target_tint_and_spark_emitter(self, motion, spawn_target->creature.ground_height, spawn_target);
        if (self->child == NULL) {
            break;
        }
        projectile_sprite->flags |= SPRITE_HIDDEN;
        self->spell.phase++;

    /* fallthrough */
    case BLOCKABLE_SPELL_APPLY:
        if ((self->child->flags & NODE_REMOVE) == 0) {
            break;
        }
        target = owner->creature.target;
        if (target != NULL) {
            apply_fire_mirror_unless_reflected(target, self->spell.variant, owner);
        }
        self->spell.phase = BLOCKABLE_SPELL_END;
        break;

    case BLOCKABLE_SPELL_MISS:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        target_height = self->target_z << 16;
        z_pos = motion->z.v;
        z_pos += (target_height - z_pos) >> 3;
        motion->z.v = z_pos;
        red = projectile_sprite->color.c.r;
        green = projectile_sprite->color.c.g;
        blue = projectile_sprite->color.c.b;
        projectile_sprite->color.c.r = red - (red >> 1);
        projectile_sprite->color.c.g = green - (green >> 1);
        projectile_sprite->color.c.b = blue - (blue >> 1);
        create_fading_trail_segment(motion, projectile_sprite);
        if (projectile_sprite->color.c.r >= 2) {
            break;
        }
        self->spell.phase++;
        break;

    case BLOCKABLE_SPELL_END:
        if ((s16)tint_effect_update_count[0] == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(self);
        }
    }
    tint_effect_update_count[0] = 0;
}

/* tint_effect_live_count controls when the target color starts returning to normal. */
#define MIRROR_RESTORE_COUNT_LIMIT 14 /* Start restoring the target when fewer than this many ring parts remain */

/* Fire Mirror limits the target sprite channels while applying the red tint. */
enum MirrorTintLimit {
    MIRROR_TINT_COOL_MIN = 0x40, /* Keep green and blue at or above this level while red rises */
    MIRROR_TINT_RED_MAX = 0xC0, /* Cap red as the target turns red */
};

/* BrighteningFollowerEffectBody.state directs the target tint during the rising spark burst. */
enum MirrorTintState {
    MIRROR_TINT_OVERRIDE_STATUS = 0, /* Suppress normal status tint and start reddening the target */
    MIRROR_TINT_REDDEN = 1, /* Raise red and reduce green and blue while enough ring parts remain */
    MIRROR_TINT_RESTORE = 2, /* Return to neutral and reenable status tint when the last ring part disappears */
};

/* Tints the target red and back while an effect rises from it throwing sparks, then removes the effect. */
void tint_target_red_and_emit_sparks(BrighteningFollowerEffectBody *effect, ObjectPosition *motion) {
    ActorRecord *target;
    SpriteFrameState *sprite;

    tint_effect_update_count[0]++;

    switch (effect->state) {
    case MIRROR_TINT_OVERRIDE_STATUS:
        target = effect->target;
        target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        effect->state++;

    /* fallthrough */
    case MIRROR_TINT_REDDEN:
        sprite = NODE_HEADER(effect->target)->sprite;

        sprite->color.c.r++;
        if ((u32)(sprite->color.c.r & 0xFF) >= 0xC1U) {
            sprite->color.c.r = MIRROR_TINT_RED_MAX;
        }

        sprite->color.c.g--;
        if ((u32)(sprite->color.c.g & 0xFF) < MIRROR_TINT_COOL_MIN) {
            sprite->color.c.g = MIRROR_TINT_COOL_MIN;
        }

        sprite->color.c.b--;
        if ((u32)(sprite->color.c.b & 0xFF) < MIRROR_TINT_COOL_MIN) {
            sprite->color.c.b = MIRROR_TINT_COOL_MIN;
        }

        if (tint_effect_live_count < MIRROR_RESTORE_COUNT_LIMIT) {
            effect->state++;
        }
        break;
    case MIRROR_TINT_RESTORE:
        sprite = NODE_HEADER(effect->target)->sprite;

        sprite->color.c.r -= 4;
        if ((u32)(sprite->color.c.r & 0xFF) < COLOR_NEUTRAL_LEVEL) {
            sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
        }

        sprite->color.c.g += 4;
        if ((u32)(sprite->color.c.g & 0xFF) >= 0x81U) {
            sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
        }

        sprite->color.c.b += 4;
        if ((u32)(sprite->color.c.b & 0xFF) >= 0x81U) {
            sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        }

        if (tint_effect_live_count == 0) {
            effect->target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
            NODE_MARK_REMOVE(effect);
        }
        break;
    }

    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += WORLD_UNITS(-8);
    create_spark_burst_effect(motion);
    effect->burst_count++;
}

/* Create a rising spark emitter that tints the target red and starts a ring above the origin. Return the emitter or
 * NULL. */
void *create_target_tint_and_spark_emitter(TrackingEffect *parent, ObjectPosition *origin, s16 height_limit,
                                           ActorRecord *target) {
    ObjectPosition *position;
    ObjectNodeHeader *object;
    BrighteningFollowerEffectBody *body;

    object = alloc_list_node(NODE_SPRITE, &NODE_HEADER(parent)->next);
    if (object != NULL) {
        position = object->position;
        object->update_callback = tint_target_red_and_emit_sparks;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        position->z.w.i = origin->z.w.i;
        body = NODE_BODY(object);
        body->target = target;
        spawn_ring_effects(position, height_limit);
    }
    return object;
}

/* Steps a spark's animation every second update and removes the spark when the animation ends. */
void update_sprite_every_other_tick(SparkBurstEffectBody *effect, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    u16 ticks = effect->animation_ticks;

    tint_effect_update_count[0]++;
    if (ticks & 1) {
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_ENDED) {
            NODE_MARK_REMOVE(effect);
        }
    }
    effect->animation_ticks++;
}

/* JitteredSparkEffectBody.spawn_mode selects the initial placement and motion of a spark. */
enum MirrorSparkMode {
    MIRROR_SPARK_JITTER_UP = 0, /* Scatter the spark above its source and let it drift upward with jitter */
    MIRROR_SPARK_RADIAL_FALL = 1, /* Send the spark outward from the burst center under gravity */
};

/* Fire Mirror distributes sparks and emitters evenly around a full turn. */
enum MirrorRingGeometry {
    MIRROR_RING_HEADING_SHIFT = 8, /* Shift a ring index into the angle used for placement and outward motion */
    MIRROR_RING_DIRECTIONS = 0x10, /* Space this many directions around the burst and the emitter ring */
    MIRROR_RING_ANGLE_STEP = 0x100, /* Advance the radial burst by one ring interval per spark */
};

/* Creates a visual node at the supplied coordinates with 16 evenly spaced radial effects. */
void *create_spark_burst_effect(ObjectPosition *source_coords) {
    s16 angle;
    s32 effect_index;
    SpriteFrameState *part;
    ObjectPosition *coords;
    ObjectNodeHeader *node;

    node = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = update_sprite_every_other_tick;
        register_node(node, project_sprite_chain);
        coords = node->position;
        coords->x.w.i = source_coords->x.w.i;
        coords->y.w.i = source_coords->y.w.i;
        coords->z.w.i = source_coords->z.w.i;
        part = node->sprite;
        part->scale_x = part->scale_y = ONE;
        part->color.word = COLOR_NEUTRAL;
        select_record_entry_and_value(part, spark_sprite_entries, 0);
        part->tpage_abr = BLEND_ADD;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        angle = rand();
        for (effect_index = 0; effect_index < MIRROR_RING_DIRECTIONS; effect_index++) {
            create_spark_effect(coords, angle, 0x10, MIRROR_SPARK_RADIAL_FALL);
            angle += MIRROR_RING_ANGLE_STEP;
        }
    }
    return node;
}

/* Values of RisingFadingEmitterBody.state. */
enum MirrorEmitterState {
    MIRROR_EMITTER_DELAY = 0, /* Wait for the staggered delay assigned to this position in the ring */
    /* The emitter falls to its height limit and gives off sparks every four ticks before fading */
    MIRROR_EMITTER_RUN = 1,
    MIRROR_EMITTER_FADE = 2, /* Fade until nearly black, then decrement the live count and remove the emitter */
};

/* Advance an effect through its delay, motion, brightness changes, and periodic emissions. */
void update_falling_fading_emitter(RisingFadingEmitterBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    s16 state;
    s32 wave_value;
    s16 frame_count;

    tint_effect_update_count[0]++;
    state = effect->state;
    if (state != MIRROR_EMITTER_FADE) {
        if (state == MIRROR_EMITTER_DELAY) {
            effect->initial_delay--;
            if (effect->initial_delay > 0) {
                return;
            }
            effect->state++;
        }
        frame_count = ++effect->frame_count;
        if (frame_count >= 0x41) {
            effect->state = MIRROR_EMITTER_FADE;
        }
    } else {
        sprite->color.word += 0xFFFBFBFC;
        if (sprite->color.c.r < 4) {
            tint_effect_live_count--;
            NODE_SET_REMOVE(effect);
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
    }
    position->z.v += position->velocity_z.v;
    position->velocity_z.v += WORLD_UNITS(1);
    if (position->z.w.i > effect->height_limit)
        position->z.w.i = effect->height_limit;
    wave_value = rsin(effect->frame_count << 6);
    sprite->color.word += 0x20202;
    sprite->scale_y -= wave_value >> 5;
    if (sprite->color.c.r >= 0x41)
        sprite->color.word = 0x404040;
    advance_sprite_animation_and_textures(sprite);
    if (!(effect->frame_count & 0x1F))
        create_tinted_travel_sprite(position, effect->height_limit, effect->direction_index);
    if (!(effect->frame_count & 3))
        create_spark_effect(position, (effect->direction_index << 24) >> 16, 0x10, MIRROR_SPARK_JITTER_UP);
}

/* Spawns sixteen effects in a ring around the source position. */
void *spawn_ring_effects(ObjectPosition *source_pos, s16 height_limit) {
    s32 effect_index;
    s32 angle;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    RisingFadingEmitterBody *body;

    for (effect_index = 0; effect_index < MIRROR_RING_DIRECTIONS; effect_index++) {
        effect = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
            effect->update_callback = update_falling_fading_emitter;
            register_node(effect, draw_linked_sprites_clipped);
            angle = effect_index << MIRROR_RING_HEADING_SHIFT;
            position = effect->position;
            position->x.w.i = source_pos->x.w.i + (rcos(angle) >> 7);
            position->y.w.i = source_pos->y.w.i + (rsin(angle) >> 7);
            position->z.w.i = source_pos->z.w.i - 256;
            sprite = effect->sprite;
            sprite->scale_x = ONE / 2;
            sprite->scale_y = 0x1CCC;
            sprite->color.word = 0;
            select_record_entry_and_value(sprite, tinted_travel_sprite_data, 0);
            body = NODE_BODY(effect);
            sprite->angle_x = ANGLE_QUARTER_TURN;
            sprite->angle_y = angle - ANGLE_QUARTER_TURN;
            body->direction_index = effect_index;
            body->height_limit = height_limit;
            body->initial_delay = effect_index * 2;
            tint_effect_live_count++;
        }
    }
    return effect;
}

/* Moves and fades an effect, marking it inactive when its brightness falls below the cutoff. */
void move_and_fade_effect(TravelSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 decay_value;
    u8 brightness;
    s32 angle;

    angle = effect->direction_index << MIRROR_RING_HEADING_SHIFT;
    tint_effect_update_count[0]++;
    position->x.v += rcos(angle) * 8;
    position->y.v += rsin(effect->direction_index << MIRROR_RING_HEADING_SHIFT) * 8;
    brightness = sprite->color.c.b - 2;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    if (brightness < 0x20) {
        tint_effect_live_count--;
        /* BYTES: the two marks form one statement; written apart, the counter update is moved between them. */
        do {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        } while (0);
    }
    decay_value = sprite->scale_y;
    sprite->scale_y = decay_value - (decay_value >> 7);
    sprite->scale_x += 8;
}

/* Creates a tall, thin translucent sprite at a position, turned by its index, that moves and fades. */
void *create_tinted_travel_sprite(ObjectPosition *source_pos, s16 height_limit, s16 direction_index) {
    s32 direction;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    TravelSpriteEffectBody *effect_state;

    object = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = move_and_fade_effect;
        register_node(object, draw_linked_sprites_clipped);
        position = object->position;
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        position->z.w.i = source_pos->z.w.i;
        render_state = object->sprite;
        render_state->color.word = COLOR_NEUTRAL;
        render_state->scale_x = ONE / 4;
        render_state->scale_y = 0x1CCC;
        select_record_entry_and_value(render_state, tinted_travel_sprite_data, 0);
        direction = direction_index;
        render_state->angle_y = (direction << MIRROR_RING_HEADING_SHIFT) - ANGLE_QUARTER_TURN;
        render_state->tpage_abr = BLEND_ADD_QUARTER;
        render_state->angle_x = ANGLE_QUARTER_TURN;
        effect_state = NODE_BODY(object);
        effect_state->direction_index = direction_index;
        effect_state->height_limit = height_limit;
        effect_state->double_direction_index = direction * 2;
        tint_effect_live_count++;
    }
    return object;
}

/* Moves a spark along its heading while it is above the floor, and removes it when its steps run out or it goes off
 * screen. */
void update_spark_effect(JitteredSparkEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 y_step;
    s32 z_velocity;
    s32 z_position;
    s32 roll;
    s32 y_motion;
    s32 x_direction;
    s32 y_direction;
    u16 x;
    u16 y;
    s16 probe_z;
    u16 tint_updates;
    u16 *tint_update_counter;

    tint_update_counter = tint_effect_update_count;
    x = position->x.w.i;
    tint_updates = tint_update_counter[0];
    probe_z = position->z.w.i;
    y = position->y.w.i;
    tint_updates++;
    probe_z -= 2;
    tint_update_counter[0] = tint_updates;
    if (position->z.w.i <
        sample_terrain_surface_height(x, y, probe_z)) {
        if (effect->spawn_mode == MIRROR_SPARK_JITTER_UP) {
            x_direction = rcos(effect->heading);
            position->x.v += ((x_direction * effect->remaining_steps) >> 4) + (rand() & 0xFFFF);

            y_direction = rsin(effect->heading);
            y_step = ((y_direction * effect->remaining_steps) >> 4) +
                     (rand() & 0xFFFF);
            position->y.v += y_step;

            roll = rand();
            position->z.v -= 0x20000 + (roll & 0xFFF);
        } else {
            position->x.v += rcos(effect->heading) * effect->remaining_steps * 8;
            y_motion = rsin(effect->heading) *
                       effect->remaining_steps;
            z_velocity = position->velocity_z.v;
            z_position = position->z.v;
            position->z.v = z_position + z_velocity;
            position->velocity_z.v += 0x6000;
            position->y.v += y_motion * 8;
        }
    }

    effect->remaining_steps--;
    if (effect->remaining_steps <= 0 ||
        (sprite->flags & SPRITE_OFFSCREEN)) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Queue projected point primitives from a linked list into the ordering table. */
s32 queue_projected_point_primitives(JitteredSparkEffectBody *node_data, ObjectPosition *position,
                                     SpriteFrameState *sprite) {
    GpuContext *render_state;
    void *packet_cursor;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GpuContext **render_slot = &g_game_work.draw_buffer;
    PointPacket *packet;

    render_state = *render_slot;
    packet_cursor = render_state->packetCursor;
    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_cursor;
    for (;;) {
        ObjectNodeHeader *next_node;
        u16 coord = position->x.w.i;
        scratch->position.vx = coord;
        coord = position->y.w.i;
        scratch->position.vy = coord;
        scratch->position.vz = position->z.w.i;
        packet = scratch->packet_cursor;
        scratch->packet_cursor = packet + 1;
        scratch->sort_depth = RotTransPers(
            &scratch->position, &packet->xy, &scratch->depth_cue, &scratch->gte_flag);
        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            DR_MODE *mode;
            s32 color = sprite->color.word;
            setlen(packet, GPU_TILE_1_LENGTH);
            packet->color.word = color;
            packet->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);
            mode = scratch->packet_cursor;
            scratch->packet_cursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);
            addPrim(&scratch->ordering_table[scratch->sort_depth], mode);
        }
        next_node = NODE_HEADER(node_data)->chain_next;
        if (next_node == NULL) {
            (*render_slot)->packetCursor =
                scratch->packet_cursor;
            return 0;
        }
        node_data = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/* Creates a spark at origin with the given heading and step count. In mode 0 it is scattered by up to 16 units and
 * placed 80 units higher. */
void create_spark_effect(ObjectPosition *origin, s16 heading, s16 remaining_steps, s16 spawn_mode) {
    ObjectNodeHeader *node;

    node = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        ObjectPosition *position;
        s32 spawn_height;
        JitteredSparkEffectBody *body;
        s32 mode_test;

        node->update_callback = update_spark_effect;
        register_node(node, queue_projected_point_primitives);
        mode_test = spawn_mode << 16;
        position = node->position;

        if (mode_test == MIRROR_SPARK_JITTER_UP) {
            position->x.w.i =
                (origin->x.w.i + (rand() & 0x1F)) - 0x10;
            position->y.w.i =
                (origin->y.w.i + (rand() & 0x1F)) - 0x10;
            spawn_height = (u16)origin->z.w.i - 80;
        } else {
            position->x.w.i = origin->x.w.i;
            position->y.w.i = origin->y.w.i;
            spawn_height = (u16)origin->z.w.i;
        }
        position->z.w.i = spawn_height;
        node->sprite->color.c.r = 0xF0;
        body = NODE_BODY(node);

        body->heading = heading;
        body->remaining_steps = remaining_steps;
        body->spawn_mode = spawn_mode;
    }
}

/* Fade the effect color and set completion flags when red falls below eight. */
void fade_effect_color_below_eight(void *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    tint_effect_update_count[0]++;

    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 3);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 3);
    sprite->color.c.b = blue - (blue >> 3);

    if (sprite->color.c.r < 8) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Leaves a fading trail segment behind a projectile, one velocity step long, with the look of the source sprite. */
void *create_fading_trail_segment(ObjectPosition *motion, SpriteFrameState *source_sprite) {
    ObjectPosition *position;
    ObjectNodeHeader *object;
    SpriteFrameState *object_settings;

    object = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = fade_effect_color_below_eight;
        register_node(object, draw_linked_segment_aligned_quads);
        position = object->position;
        position->x.w.i = motion->x.w.i;
        position->y.w.i = motion->y.w.i;
        position->z.w.i = motion->z.w.i;
        position->velocity_x.w.i = motion->x.w.i - motion->velocity_x.w.i;
        position->velocity_y.w.i = motion->y.w.i - motion->velocity_y.w.i;
        position->velocity_z.w.i = motion->z.w.i - motion->velocity_z.w.i;
        object_settings = object->sprite;
        object_settings->scale_x = source_sprite->scale_x;
        object_settings->scale_y = source_sprite->scale_y;
        object_settings->color.word = source_sprite->color.word;
        object_settings->source = source_sprite->source;
        object_settings->flags = source_sprite->flags;
    }
    return object;
}

/* Unless a mirror or shield of the target catches the spell, tries to give the target a Fire Mirror for 2 plus a
 * quarter of variant, with a message. */
void apply_fire_mirror_unless_reflected(ActorRecord *target, u8 variant, ActorRecord *owner_context) {
    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_FIRE, owner_context) == 0) {
        s32 duration = variant >> 2;
        duration += 2;
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success loses its message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if ((set_or_clear_actor_status_slot(target, STATUS_FIRE_MIRROR, duration) << 16) != 0) {
            display_message_after_actor_name(target, dungeon_wind_reflect_gained_tail_message);
        }
    }
}
