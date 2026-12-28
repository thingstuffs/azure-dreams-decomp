#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/audio_commands.h"
/* Terrain-colliding sprites, shaded particles, timed display slots, and staged projectile effects. */
#include "dungeon/effect/particle/propagate_target_flags_effect.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "modules/dungeon_native_abi.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/record_ptrs.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/particle.h"
#include "engine/audio.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/data.h"

void (*const dungeon_198a800_entry)(StagedParticleSpell *, ObjectPosition *, SpriteFrameState *) = update_ice_finger_spell;
const StagedParticleDirectionTable target_effect_direction_steps = {{{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}}};
const RectTable target_particle_texture_rects = {{{832,320,64,64},{832,384,64,64},{832,448,64,64},{896,256,64,64},{896,320,64,64},{896,384,64,64},{896,448,64,64},{832,256,64,64}}};

/* Updates a countdown-driven visual and clears its owner slot when the countdown expires. */
#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/screen.h"

/* Shifts the sprite color toward blue, adjusts its offset, and clears its owner's indexed slot when
   the timer ends. */
void fade_sprite_toward_blue(TimedRectangleChildBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 remaining_ratio;
    u16 ticks_left;

    ticks_left = body->ticks_left - 1;
    remaining_ratio = ((ticks_left << 16) >> 9) /
               body->total_ticks;
    particle_activity = 1;
    body->ticks_left = ticks_left;
    sprite->color.c.b += 4;
    sprite->color.c.r = sprite->color.c.g = remaining_ratio;
    if (sprite->depth_bias >= -6) {
        sprite->depth_bias -= 2;
    }
    if (body->ticks_left <= 0) {
        body->owner->occupied_slots[body->slot_index] = 0;
        NODE_MARK_REMOVE(body);
    }
}

/* Projects each linked point and queues a brightness-scaled shaded tile followed by a draw-mode packet for it. */
s32 draw_linked_points_by_brightness(PointRecord *first_point, ObjectPosition *first_position, SpriteFrameState *unused_sprite)
{
    PointRecord *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    void *packet_start;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *tile;
    DR_MODE *draw_mode;
    GpuContext *final_render_ctx;
    s32 color_value;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    for (;;) {
        tile = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = tile + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &tile->xy,
                                       &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile->color.word = point->color;

            tile->color.c.r = tile->color.c.r * point->brightness / 128;

            tile->color.c.g = tile->color.c.g * point->brightness / 128;

            color_value = tile->color.c.b * point->brightness;
            tile->color.c.b = (color_value / 128);

            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, 0, draw_page, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != 0) {
            point = NODE_BODY(next_node);
            position = next_node->position;
            continue;
        }

        break;
    }

    final_render_ctx = render_state->draw_buffer;
    final_render_ctx->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Dims the point and schedules removal when its brightness reaches zero. */
void fade_out_point(PointRecord *point)
{
    particle_activity = 1;
    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Spawns an effect under its parent with random offsets of up to 15 in X and Y and 31 in Z. The supplied offsets subtract half the jitter range. */
void spawn_jittered_point_child(ObjectNodeHeader *parent, s32 direction, s32 color, s32 brightness,
                   s16 x_offset, s16 y_offset, s16 z_offset) {
    ObjectNodeHeader *spawned;
    PointRecord *state;
    s32 jitter;

    /* the parent's next slot is the list head the new node links behind */
    spawned = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (spawned != 0) {
        spawned->update_callback = fade_out_point;
        /* The sum is stored through a (u16) cast because the original does it so; the cast also keeps the code before
         * the next rand call matching. */
        jitter = rand();
        spawned->position->x.w.i =
            (u16)(parent->position->x.w.i +
            (jitter & 0xF) + (x_offset - 8));
        jitter = rand();
        spawned->position->y.w.i =
            (u16)(parent->position->y.w.i +
            (jitter & 0xF) + (y_offset - 8));
        state = NODE_BODY(spawned);
        jitter = rand();
        spawned->position->z.w.i =
            (u16)(parent->position->z.w.i +
            (jitter & 0x1F) + (z_offset - 0x10));
        state->direction = direction;
        state->brightness = brightness;
        register_node(spawned, draw_linked_points_by_brightness);
        state->color = color;
    }
}

/* Update effect motion, collisions, sprite fading and growth, and expiration. */
void advance_colliding_particle_sprite(RandomizedPalettedSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 height;
    s32 brightness;
    u16 collide_x;
    u16 collide_y;
    s32 collide_z;

    position->x.v += effect->velocity_x;
    effect->velocity_x += effect->accel_x;
    collide_x = position->x.w.i;
    collide_y = position->y.w.i;
    collide_z = position->z.w.i;
    particle_activity = 1;
    if ((sample_terrain_surface_height(collide_x, collide_y, collide_z) < TERRAIN_NO_FLOOR) &&
        (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i, position->z.w.i) != 0)) {
        /* The acceleration is already part of the velocity here, so the subtraction would take back too much; harmless,
         * because no sprite with this callback gets an acceleration in x or y. */
        position->x.v -= effect->velocity_x;
        effect->velocity_x = 0;
        effect->accel_x = 0;
    }
    position->y.v += effect->velocity_y;
    effect->velocity_y += effect->accel_y;
    if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i) < TERRAIN_NO_FLOOR)
        && (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i, position->z.w.i) != 0)) {
        position->y.v -= effect->velocity_y;
        effect->velocity_y = 0;
        effect->accel_y = 0;
    }
    position->z.v += effect->velocity_z;
    effect->velocity_z += effect->accel_z;
    effect->velocity_x = (effect->velocity_x * 0x60) / 100;
    effect->velocity_y = (effect->velocity_y * 0x60) / 100;
    height = position->z.w.i;
    if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 0x10)
        < height) {
        effect->velocity_z = 0;
        position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            position->z.w.i - 4) - 0x11;
        position->z.w.frac = 0;
        if (effect->bounced == 0) {
            effect->bounced = 1;
            effect->velocity_x = (((rand() & 0x7F) << 0xB) + (-0x20000)) * 2;
            effect->velocity_y = (((rand() & 0x7F) << 0xB) + (-0x20000)) * 2;
        }
    }
    brightness = (effect->remaining_ticks << 7) / effect->initial_ticks;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    effect->animation_ticks++;
    if (effect->animation_ticks == 3) {
        advance_sprite_animation_and_textures(sprite);
        effect->animation_ticks = 0;
    }
    sprite->scale_x += 0xC8;
    if (sprite->scale_x >= 0x1001) {
        sprite->scale_x = ONE;
    }
    sprite->scale_y += 0xC8;
    if (sprite->scale_y >= 0x1001) {
        sprite->scale_y = ONE;
    }
    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect);
    }
}

   /* Advance motion, resolve collisions, and mark expired objects for removal. */
void advance_terrain_colliding_sprite(LingeringBallisticSpriteBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 height;

    particle_activity = 1; motion->ticks_left--;
    advance_sprite_animation_and_textures(sprite);
    position->x.v += motion->velocity_x;
    motion->velocity_x += motion->accel_x;
    if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
        position->z.w.i) != 0) {
        /* The acceleration is already part of the velocity here, so the subtraction would take back too much; harmless,
         * because no sprite with this callback gets an acceleration in x or y. */
        position->x.v -= motion->velocity_x;
        motion->velocity_x = 0;
        motion->accel_x = 0;
    }
    position->y.v += motion->velocity_y;
    motion->velocity_y += motion->accel_y;
    if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
        position->z.w.i) != 0) {
        position->y.v -= motion->velocity_y;
        motion->velocity_y = 0;
        motion->accel_y = 0;
    }
    position->z.v += motion->velocity_z;
    motion->velocity_z += motion->accel_z;
    height = position->z.w.i;
    if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                       position->z.w.i - 4) - 0x10) < height) {
        motion->velocity_x = motion->velocity_y = motion->velocity_z = 0;
        position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                               position->z.w.i - 4) - 0x11;
        position->z.w.frac = 0;
        motion->ticks_left = 0;
    }
    if (motion->ticks_left <= 0) {
        NODE_MARK_REMOVE(motion);
    }
}

/* Dim the effect's color and flag completion when its countdown expires. */
void fade_staged_rectangle_sprite(StagedRectangleSpriteBody *effect, s32 unused, SpriteFrameState *sprite) {
    u16 ticks_left = effect->ticks_left;

    particle_activity = 1;
    ticks_left -= 1;
    effect->ticks_left = ticks_left;

    if (sprite->color.c.r >= 65) {
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 64;
    }

    if (sprite->color.c.r != 0) {
        s32 shade = sprite->color.c.b - 5;

        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
    }

    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates an effect with randomized position offsets and initializes its rendering state. */
void create_randomized_paletted_sprite(void *unused_owner, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, s16 x, s16 y, s16 z) {
    ObjectNodeHeader *node;
    RandomizedPalettedSpriteBody *state;
    SpriteFrameState *render;
    ObjectPosition *position;
    s16 size;
    s32 jitter;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        state = NODE_BODY(node);
        size = (rand() & 7) + 0x20;
        state->remaining_ticks = size;
        state->initial_ticks = size;
        node->update_callback = advance_colliding_particle_sprite;
        register_node(node, project_sprite_chain);
        render = node->sprite;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr = BLEND_ADD_QUARTER;
        render->flags |= SPRITE_FLIP_Y;
        render->depth_bias = 0;
        position = node->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        position->x.w.i += view_reference_entity.x.w.i;
        position->y.w.i += view_reference_entity.y.w.i;
        position->z.w.i += view_reference_entity.z.w.i;
        jitter = rand() & 0x1F;
        position->x.w.i -= 0x10;
        position->x.w.i += jitter;
        jitter = rand() & 0x1F;
        position->y.w.i -= 0x10;
        position->y.w.i += jitter;
        jitter = rand() & 0x1F;
        position->z.w.i -= 0x10;
        position->z.w.i += jitter;
        state->velocity_z = rand();
        state->accel_z = 0x1000;
        render = node->sprite;
        render->scale_x = ONE * 3 / 4;
        render->scale_y = ONE * 3 / 4;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->clut = CLUT_ID(240, 503);
        render->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render, effect_sprite_sources, 0);
    }
}



/* Spawns a sprite effect with randomized position and motion based on the source direction. */
void create_lingering_ballistic_sprite(StagedParticleSpell *spell, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y,
                   s16 offset_z)
{
    StagedParticleDirectionTable direction_points;
    ObjectNodeHeader *effect;
    LingeringBallisticSpriteBody *motion;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    SignedPair16 *directions;
    SignedPair16 *direction;
    s32 direction_index;

    direction_points = target_effect_direction_steps;
    directions = direction_points.steps;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        motion = NODE_BODY(effect);
        motion->ticks_left = 0xF;
        effect->update_callback = advance_terrain_colliding_sprite;
        register_node(effect, project_sprite_chain);

        sprite = effect->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->angle_z = (rand() & 7) << 9;
        sprite->depth_bias = 0;

        position = effect->position;
        position->x.w.i = offset_x;
        position->y.w.i = offset_y;
        position->z.w.i = offset_z;
        position->x.w.i += view_reference_entity.x.w.i;
        position->y.w.i += view_reference_entity.y.w.i;
        position->z.w.i += view_reference_entity.z.w.i;

        position->x.w.i += (rand() & 0x3F) - 0x20;
        position->y.w.i += (rand() & 0x3F) - 0x20;
        position->z.w.i += (rand() & 0x3F) - 0x40;

        motion->velocity_z = -0x60000;
        motion->accel_z = 0x20000;
        direction = directions;
        direction_index = spell->table_index;
        direction += direction_index;
        motion->velocity_x = direction->x << 18;
        direction = directions;
        direction_index = spell->table_index;
        direction += direction_index;
        motion->velocity_y = direction->y << 18;

        motion->velocity_x +=
            -0x80000 + ((rand() & 0x3FFF) << 6);
        motion->velocity_y +=
            -0x80000 + ((rand() & 0x3FFF) << 6);
        motion->velocity_z +=
            -0x80000 + ((rand() & 0x3FFF) << 6);

        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->color.c.r = sprite->color.c.g =
            sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(224, 503);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}




/* Spawns an effect with randomized position and direction-based motion. */
void create_brief_ballistic_sprite(StagedParticleSpell *spell, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, s16 x, s16 y,
                   s16 z)
{
    StagedParticleDirectionTable points;
    ObjectNodeHeader *effect;
    LingeringBallisticSpriteBody *motion;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    SignedPair16 *point_base;
    SignedPair16 *point;
    s32 point_index;

    points = target_effect_direction_steps;
    point_base = points.steps;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        motion = NODE_BODY(effect);
        motion->ticks_left = 0x4;
        effect->update_callback = advance_terrain_colliding_sprite;
        register_node(effect, project_sprite_chain);

        sprite = effect->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->angle_z = (rand() & 7) << 9;
        sprite->depth_bias = 0;

        position = effect->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        position->x.w.i += view_reference_entity.x.w.i;
        position->y.w.i += view_reference_entity.y.w.i;
        position->z.w.i += view_reference_entity.z.w.i;

        position->x.w.i += (rand() & 0x3F) - 0x20;
        position->y.w.i += (rand() & 0x3F) - 0x20;
        position->z.w.i += (rand() & 0x3F) - 0x40;

        motion->velocity_z = -0x60000;
        motion->accel_z = 0x20000;
        point = point_base;
        point_index = spell->table_index;
        point += point_index;
        motion->velocity_x = point->x << 18;
        point = point_base;
        point_index = spell->table_index;
        point += point_index;
        motion->velocity_y = point->y << 18;

        motion->velocity_x +=
            -0x80000 + ((rand() & 0x3FFF) << 6);
        motion->velocity_y +=
            -0x80000 + ((rand() & 0x3FFF) << 6);
        motion->velocity_z +=
            -0x80000 + ((rand() & 0x3FFF) << 6);

        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g =
            sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(224, 503);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, fading_sprite_entries, 0);
    }
}


   /* The timed rectangle effect reads the player position from the primary actor's node header. */

/* Creates an object in the first free rectangle slot and marks completion when the timer expires. */
void spawn_blue_player_afterimage(StagedRectangleSpriteBody *owner) {
    s16 center[2];
    RectTable slot_rects;
    s16 slot;
    ObjectNodeHeader *child;
    TimedRectangleChildBody *child_work;
    SpriteFrameState *display;
    ObjectPosition *source_vector;
    ObjectPosition *child_vector;

    slot_rects = target_particle_texture_rects;

    particle_activity = 1;

    slot = 0;
    while (slot < 8 && owner->occupied_slots[slot] != 0) {
        slot++;
    }

    if (slot != 8) {
        owner->occupied_slots[slot] = 1;
        center[0] = slot_rects.rect[slot].x + (slot_rects.rect[slot].w >> 1);
        center[1] = slot_rects.rect[slot].y + 0x30;
        draw_transformed_sprite_with_clip_rect(primary_actor_record, &slot_rects.rect[slot], center, 1, 1);

        child = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (child != 0) {
            child_work = NODE_BODY(child);
            child_work->ticks_left = 7;
            child_work->total_ticks = 7;
            child_work->slot_index = slot;
            child_work->owner = owner;
            child->update_callback = fade_sprite_toward_blue;
            register_node(child, project_sprite_chain);

            display = child->sprite;
            display->depth_bias = 4;
            display->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

            source_vector = NODE_HEADER(primary_actor_record)->position;
            child_vector = child->position;
            child_vector->x.v = source_vector->x.v;
            child_vector->y.v = source_vector->y.v;
            child_vector->z.v = source_vector->z.v;

            display = child->sprite;
            display->scale_x = display->scale_y = ONE;
            display->color.c.r = display->color.c.g = display->color.c.b = COLOR_NEUTRAL_LEVEL;

            __builtin_memcpy(&child_work->part, &staged_particle_sprite_data, sizeof(child_work->part));
            display->source = &child_work->part;
            child_work->part.u0 = slot_rects.rect[slot].x - 0x40;
            child_work->part.v0 = slot_rects.rect[slot].y;
        }
    }

    owner->ticks_left--;
    if (owner->ticks_left <= 0) {
        NODE_MARK_REMOVE(owner);
    }
}


   /* The staged rectangle reads its source position pointer from the header preceding the source body. */

/* Creates a display object at the source position with zero scale and color. */
void create_blue_player_afterimage_spawner(StagedParticleSpell *spell, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *object;
    StagedRectangleSpriteBody *object_state;
    SpriteFrameState *display;
    ObjectPosition *source_pos;
    ObjectPosition *object_pos;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        object_state = NODE_BODY(object);
        object_state->ticks_left = 0xB;
        object_state->source = spell;
        object->update_callback = spawn_blue_player_afterimage;
        register_node(object, project_sprite_chain);

        display = object->sprite;
        display->tpage_abr = BLEND_ADD;
        display->depth_bias = 0;
        display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        source_pos = NODE_HEADER(spell)->position;
        object_pos = object->position;
        object_pos->x.v = source_pos->x.v;
        object_pos->y.v = source_pos->y.v;
        object_pos->z.v = source_pos->z.v;

        display = object->sprite;
        display->scale_y = 0;
        display->scale_x = 0;
        display->color.c.b = 0;
        display->color.c.g = 0;
        display->color.c.r = 0;

        __builtin_memcpy(&object_state->part, &staged_particle_sprite_data, sizeof(object_state->part));
        display->source = &object_state->part;
    }
}

   /* Enlarge the sprite, step its texture every third tick for the first 18 and remove it when its time is up. */
void expand_and_animate_sprite_effect(StagedParticleEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    effect->ticks_left--;
    sprite->scale_x += 0x7C;
    sprite->scale_y += 0x54;
    particle_activity = 1;
    effect->frame_ticks++;
    if (effect->frame_ticks == 3) {
        effect->elapsed_ticks++;
        if (effect->elapsed_ticks < 7) {
            effect->frame_ticks = 0;
            effect->part.u0 += 0x18;
            if ((effect->part.u0 & 0xFF) == 0x60) {
                effect->part.u0 = 0;
                effect->part.v0 += 0x20;
            }
        }
    }
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

   /* Shrink the sprite, step its texture back and remove it when its time is up. */
void shrink_effect_and_step_texture(StagedParticleEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    effect->ticks_left--;
    sprite->scale_x -= 0x300;
    sprite->scale_y -= ONE / 8;
    effect->part.u0 -= 0x18;
    if ((effect->part.u0 & 0xFF) == 0xE8) {
        effect->part.u0 = 0x18;
        effect->part.v0 -= 0x20;
    }
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

   /* Moves the projectile against the terrain, shrinks it and throws off a particle each tick, until its time is up, it
    * meets the ground or it leaves the screen. */
void advance_particle_emitting_projectile(StagedParticleEffectBody *body, ObjectPosition *position, struct SpriteFrameState *render_state)
{
    s32 height;
    s16 scale_x;
    s16 scale_y;
    s32 collide_x;
    s32 collide_y;
    s32 collide_z;

    position->x.v += body->velocity_x;
    body->velocity_x += body->accel_x;
    collide_x = (u16)position->x.w.i;
    collide_y = (u16)position->y.w.i;
    collide_z = position->z.w.i;
    particle_activity = 1;
    if (is_position_blocked_or_without_floor(collide_x, collide_y, collide_z) != 0) {
        /* The acceleration is already part of the velocity here, so the subtraction would take back too much; harmless,
         * because no sprite with this callback gets an acceleration in x or y. */
        position->x.v -= body->velocity_x;
        body->velocity_x = 0;
        body->accel_x = 0;
    }

    position->y.v += body->velocity_y;
    body->velocity_y += body->accel_y;
    if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
                           position->z.w.i) != 0) {
        position->y.v -= body->velocity_y;
        body->velocity_y = 0;
        body->accel_y = 0;
    }

    position->z.v += body->velocity_z;
    body->velocity_z += body->accel_z;

    height = position->z.w.i;
    if (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                           position->z.w.i - 4) - 0x10 < height) {
        body->velocity_x = body->velocity_y = body->velocity_z = 0;
        position->z.w.i =
            sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                          position->z.w.i - 4) - 0x11;
        position->z.w.frac = 0;
        body->ticks_left = 0;
    }

    if (body->elapsed_ticks++ >= 3) {
        scale_x = render_state->scale_x;
        scale_y = render_state->scale_y;
        scale_x -= 0x100;
        if (scale_x < 0) {
            scale_x = 0;
        }
        scale_y -= 0x100;
        if (scale_y < 0) {
            scale_y = 0;
        }
        render_state->scale_x = scale_x;
        render_state->scale_y = scale_y;
    }

    create_randomized_paletted_sprite(body, position, render_state,
                  position->x.w.i - view_reference_entity.x.w.i,
                  position->y.w.i - view_reference_entity.y.w.i,
                  position->z.w.i - view_reference_entity.z.w.i);

    if (--body->ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }

    if (render_state->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}

   /* Move the effect with collision checks, shrink its sprite, and expire it when finished. */
void shrink_particle_emitting_projectile(StagedParticleEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 check_x;
    u16 check_y;
    s32 check_z;
    s32 height;
    s16 age;
    s16 reduced_scale_x;
    s16 reduced_scale_y;
    s16 scale_x;
    s16 next_scale_y;

    position->x.v += effect->velocity_x;
    effect->velocity_x += effect->accel_x;

    check_x = position->x.w.i;
    check_y = position->y.w.i;
    check_z = position->z.w.i;
    particle_activity = 1;
    if (is_position_blocked_or_without_floor(check_x, check_y, check_z) != 0) {
        /* The acceleration is already part of the velocity here, so the subtraction would take back too much; harmless,
         * because no sprite with this callback gets an acceleration in x or y. */
        position->x.v -= effect->velocity_x;
        effect->velocity_x = 0;
        effect->accel_x = 0;
    }
    position->y.v += effect->velocity_y;
    effect->velocity_y += effect->accel_y;
    if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
        position->z.w.i) != 0) {
        position->y.v -= effect->velocity_y;
        effect->velocity_y = 0;
        effect->accel_y = 0;
    }
    position->z.v += effect->velocity_z;
    effect->velocity_z += effect->accel_z;

    height = position->z.w.i;
    if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i,
        position->z.w.i - 4) - 0x10) < height) {
        effect->velocity_x = effect->velocity_y = effect->velocity_z = 0;
        position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4)
        - 0x11;
        position->z.w.frac = 0;
        effect->ticks_left = 0;
    }
    age = effect->elapsed_ticks++;
    if (age >= 3) {
        scale_x = sprite->scale_x;
        next_scale_y = sprite->scale_y;
        reduced_scale_x = scale_x - 0x100;
        scale_x = reduced_scale_x;
        if (reduced_scale_x < 0) {
            scale_x = 0;
        }
        reduced_scale_y = next_scale_y - 0x100;
        next_scale_y = reduced_scale_y;
        if (reduced_scale_y < 0) {
            next_scale_y = 0;
        }
        if ((next_scale_y == 0) || (scale_x == 0)) {
            effect->ticks_left = 0;
        }
        sprite->scale_x = scale_x;
        sprite->scale_y = next_scale_y;
    }
    create_randomized_paletted_sprite(effect, position, sprite,
        position->x.w.i - view_reference_entity.x.w.i,
        position->y.w.i - view_reference_entity.y.w.i,
        position->z.w.i - view_reference_entity.z.w.i);
    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect);
    }
}

/* spell.phase of the spell. */
enum StagedParticlesPhase {
    STAGED_PARTICLES_BEGIN = 0,
    STAGED_PARTICLES_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the rectangle */
    STAGED_PARTICLES_CAST = 2, /* create the parts of the effect in 45 ticks */
    STAGED_PARTICLES_SCATTER = 3, /* throw particles from the player in the first four of 17 ticks, fewer without a target; no damage; with the player off screen go on at once */
    STAGED_PARTICLES_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Update the staged particle effect and clear its actor state when it finishes. */
void update_ice_finger_spell(StagedParticleSpell *work, ObjectPosition *position_arg, SpriteFrameState *sprite_arg)
{
    StagedParticleDirectionTable offsets;
    ObjectNodeHeader *effect;
    SpriteFrameState *sprite;
    StagedParticleEffectBody *motion;
    s32 particle_index;
    ObjectPosition *pos;
    PlayerRecord *player;
    ActorRecord *actor;
    ActorRecord *effect_actor;
    u16 direction_index;
    s16 init_timer;
    s32 spawn_timer;
    u32 random;
    u16 local_y;

    offsets = target_effect_direction_steps;
    work->counter++;
    switch (work->spell.phase) {
    case STAGED_PARTICLES_BEGIN:
        player = (PlayerRecord *)primary_actor_record;
        init_timer = 33;
        player->trail_sprite_source = 0;
        player->actor.action_timer = init_timer;
        linked_effect_chain_count[0] = 6;
        particle_activity = 1;
        work->spell.phase++;
    /* fallthrough */
    case STAGED_PARTICLES_WAIT_RELEASE:
        if ((*work->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        effect_actor = primary_actor_record;
        work->timer = 45;
        effect_actor->action_data.halves.high--;
        effect_actor->tail.player.attack_spell_id = work->spell.spell_id;
        actor = primary_actor_record;
        direction_index = FACING_DIRECTION(actor->creature.facing);
        work->spell.phase++;
        work->counter = 0;
        work->table_index = direction_index;
        create_blue_player_afterimage_spawner(work, position_arg, sprite_arg);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        drain_audio_commands_and_service_channels();
        return;

    case STAGED_PARTICLES_CAST:
        if (work->timer < 39) {
            if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, (SVECTOR *)&work->x, 0)) {
                if (work->timer == 38) {
                    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                    if (effect != 0) {
                        motion = NODE_BODY(effect);
                        motion->ticks_left = 33;
                        effect->update_callback = expand_and_animate_sprite_effect;
                        register_node(effect, project_sprite_chain);
                        sprite = effect->sprite;
                        sprite->tpage_abr = BLEND_ADD;
                        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        sprite->depth_bias = -4;
                        pos = effect->position;
                        pos->x.w.i = work->x;
                        local_y = work->y;
                        pos->y.w.i = local_y;
                        pos->z.w.i = work->z;
                        pos->x.w.i += view_reference_entity.x.w.i;
                        pos->y.w.i += view_reference_entity.y.w.i;
                        pos->z.w.i += view_reference_entity.z.w.i;
                        sprite->scale_x = 0x900;
                        sprite->scale_y = 0x604;
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                        motion->part = staged_particle_small_sprite_source;
                        sprite->source = &motion->part;
                    }
                }

                if (work->timer < 6) {
                    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                    if (effect != 0) {
                        StagedRectangleSpriteBody *rectangle = NODE_BODY(effect);

                        rectangle->ticks_left = 1;
                        effect->update_callback = fade_staged_rectangle_sprite;
                        register_node(effect, project_sprite_chain);
                        sprite = effect->sprite;
                        sprite->tpage_abr = BLEND_ADD;
                        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        sprite->depth_bias = -4;
                        pos = effect->position;
                        pos->x.w.i = work->x;
                        local_y = work->y;
                        pos->y.w.i = local_y;
                        pos->z.w.i = work->z;
                        pos->x.w.i += view_reference_entity.x.w.i;
                        pos->y.w.i += view_reference_entity.y.w.i;
                        pos->z.w.i += view_reference_entity.z.w.i;
                        sprite->scale_x = ONE * 3 / 2;
                        sprite->scale_y = ONE;
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                        rectangle->part = staged_particle_wide_sprite_source;
                        sprite->source = &rectangle->part;
                    }
                }

                if (work->timer < 7) {
                    for (particle_index = 0; particle_index < 2; particle_index++) {
                        create_randomized_paletted_sprite(work, position_arg, sprite_arg, work->x, work->y, work->z);
                    }
                }
                if (work->timer < 3) {
                    particle_index = 0;
                    work->mid_x = (work->x + work->old_x) / 2;
                    work->mid_y = (work->y + work->old_y) / 2;
                    work->mid_z = (work->z + work->old_z) / 2;
                    for (; particle_index < 2; particle_index++) {
                        create_randomized_paletted_sprite(work, position_arg, sprite_arg,
                            work->mid_x, work->mid_y, work->mid_z);
                    }
                }
                work->old_x = work->x;
                work->old_y = work->y;
                work->old_z = work->z;
            }
        }
        work->timer--;
        if (work->timer > 0) {
            return;
        }
        work->timer = 16;
        work->spell.phase++;
        return;

    case STAGED_PARTICLES_SCATTER:
        if (primary_actor_record->creature.target != 0) {
            if (work->timer >= 13) {
                if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, (SVECTOR *)&work->x,
                    0)) {
                    for (particle_index = 0; particle_index < 4; particle_index++) {
                        create_lingering_ballistic_sprite(work, position_arg, sprite_arg, work->x, work->y, work->z);
                    }
                    for (particle_index = 0; particle_index < 4; particle_index++) {
                        create_brief_ballistic_sprite(work, position_arg, sprite_arg, work->x, work->y, work->z);
                    }
                    spawn_timer = work->timer;
                    if (spawn_timer == 16) {
                        effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                        if (effect != 0) {
                            motion = NODE_BODY(effect);
                            motion->ticks_left = 30;
                            motion->initial_ticks = 30;
                            effect->update_callback = advance_particle_emitting_projectile;
                            register_node(effect, project_sprite_chain);
                            sprite = effect->sprite;
                            sprite->tpage_abr = BLEND_ADD;
                            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                            motion->velocity_z = 0xFFF20000;
                            motion->accel_z = 0x00020000;
                            motion->velocity_x = offsets.steps[work->table_index].x << 19;
                            motion->velocity_y = offsets.steps[work->table_index].y << 19;
                            random = rand();
                            motion->velocity_x += 0xFFFC0000 + ((random & 0x1FFF) << 6);
                            random = rand();
                            motion->velocity_y += 0xFFFC0000 + ((random & 0x1FFF) << 6);
                            random = rand();
                            motion->velocity_z += 0xFFFC0000 + ((random & 0x1FFF) << 6);
                            pos = effect->position;
                            pos->x.w.i = work->x;
                            local_y = work->y;
                            pos->y.w.i = local_y;
                            pos->z.w.i = work->z - 16;
                            pos->x.w.i += view_reference_entity.x.w.i;
                            pos->y.w.i += view_reference_entity.y.w.i;
                            pos->z.w.i += view_reference_entity.z.w.i;
                            sprite->scale_x = sprite->scale_y = ONE;
                            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                            motion->part = staged_particle_square_sprite_source;
                            sprite->source = &motion->part;
                        }
                        if (work->timer == spawn_timer) {
                            effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                            if (effect != 0) {
                                motion = NODE_BODY(effect);
                                motion->ticks_left = 30;
                                motion->initial_ticks = 30;
                                effect->update_callback = shrink_particle_emitting_projectile;
                                register_node(effect, project_sprite_chain);
                                sprite = effect->sprite;
                                sprite->tpage_abr = BLEND_ADD;
                                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                                motion->velocity_z = 0xFFF20000;
                                motion->accel_z = 0x00020000;
                                motion->velocity_x = offsets.steps[work->table_index].x << 18;
                                motion->velocity_y = offsets.steps[work->table_index].y << 18;
                                random = rand();
                                motion->velocity_x += 0xFFF80000 + ((random & 0x3FFF) << 6);
                                random = rand();
                                motion->velocity_y += 0xFFF80000 + ((random & 0x3FFF) << 6);
                                random = rand();
                                motion->velocity_z += 0xFFF80000 + ((random & 0x3FFF) << 6);
                                pos = effect->position;
                                pos->x.w.i = work->x;
                                local_y = work->y;
                                pos->y.w.i = local_y;
                                pos->z.w.i = work->z - 16;
                                pos->x.w.i += view_reference_entity.x.w.i;
                                pos->y.w.i += view_reference_entity.y.w.i;
                                pos->z.w.i += view_reference_entity.z.w.i;
                                sprite->scale_x = sprite->scale_y = ONE;
                                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                                motion->part = staged_particle_square_sprite_source;
                                sprite->source = &motion->part;
                            }
                        }
                    }
                }
            }
        } else {
            if (work->timer == 16) {
                effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (effect != 0) {
                    motion = NODE_BODY(effect);
                    motion->ticks_left = 7;
                    motion->initial_ticks = 7;
                    effect->update_callback = shrink_effect_and_step_texture;
                    register_node(effect, project_sprite_chain);
                    sprite = effect->sprite;
                    sprite->tpage_abr = BLEND_ADD;
                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    pos = effect->position;
                    pos->x.w.i = work->x;
                    local_y = work->y;
                    pos->y.w.i = local_y;
                    pos->z.w.i = work->z;
                    pos->x.w.i += view_reference_entity.x.w.i;
                    pos->y.w.i += view_reference_entity.y.w.i;
                    pos->z.w.i += view_reference_entity.z.w.i;
                    sprite->scale_x = ONE * 3 / 2;
                    sprite->scale_y = ONE;
                    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                    motion->part = staged_particle_wide_sprite_source;
                    sprite->source = &motion->part;
                }
            }
            if (work->timer >= 13) {
                for (particle_index = 0; particle_index < 2; particle_index++) {
                    create_randomized_paletted_sprite(work, position_arg, sprite_arg,
                        work->x, work->y, work->z - 8);
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            work->timer--;
            if (work->timer >= 0) {
                return;
            }
        }
        work->spell.phase = STAGED_PARTICLES_WAIT_PARTS;
        return;

    case STAGED_PARTICLES_WAIT_PARTS:
        if (particle_activity == 0) {
            g_dungeon_status.active_actor = 0;
            reference_tile_object.depth_bias = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(work);
            return;
        }
        particle_activity = 0;
    }
}
