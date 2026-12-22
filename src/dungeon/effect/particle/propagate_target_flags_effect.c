#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect.h"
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
#include "records/Rec_D_80082E80.h"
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
#include "dungeon/data.h"

void (*const dungeon_198a800_entry)(StagedParticleSpell *, s32, s32) = update_staged_particle_effect;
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
    remaining_ratio = (s32)((s32)(ticks_left << 16) >> 9) /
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
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Projects each linked point and queues a brightness-scaled shaded tile followed by a draw-mode packet for it. */
s32 draw_flagged_particle_points(PointRecord *first_point, ObjectPosition *first_position)
{
    PointRecord *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    u32 addr_mask = 0x00FFFFFF;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    PointPacket *packet_start;
    u32 tag_mask = 0xFF000000;
    LinkedPointScratch *scratch =
        (LinkedPointScratch *)0x1F800000;
    PointPacket *tile;
    PointPacket *draw_mode;
    GpuContext *final_render_ctx;
    s32 color_value;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ot = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->cursor = packet_start;

    for (;;) {
        tile = scratch->cursor;
        scratch->x = position->x.w.i;
        scratch->y = position->y.w.i;
        scratch->z = position->z.w.i;
        scratch->cursor = tile + 1;
        scratch->index = RotTransPers(scratch, &tile->data,
                                       &scratch->xy, &scratch->depth);

        if (scratch->index < 0x1E0U) {
            __builtin_memcpy(&tile->r, &point->color, sizeof(point->color));

            tile->r = tile->r * point->brightness / 128;

            tile->g = tile->g * point->brightness / 128;

            color_value = (s32)tile->b * point->brightness;
            tile->b = (color_value / 128);

            setlen(tile, 2);
            tile->code = 0x6A;
            addPrim(&scratch->ot[scratch->index], tile);

            draw_mode = scratch->cursor;
            scratch->cursor = draw_mode + 1;
            draw_page = GetTPage(0, 1, 0, 0);
            SetDrawMode(draw_mode, 0, 0, (u16)draw_page, 0);

            addPrim(&scratch->ot[scratch->index], draw_mode);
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
    final_render_ctx->packetCursor = scratch->cursor;
    return 0;
}

/* Dims the point and schedules removal when its brightness reaches zero. */
void count_down_effect_by_eight(PointRecord *point)
{
    particle_activity = 1;
    point->brightness -= 8;
    if ((s16)point->brightness <= 0) {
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
    spawned = allocate_list_node(0x211, &parent->next);
    if (spawned != 0) {
        spawned->update_callback = count_down_effect_by_eight;
        /* The sum is done unsigned and stored through a (u16) cast because the original does it so; the cast
         * also keeps the code before the next rand call matching. */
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
        register_node(spawned, draw_flagged_particle_points);
        state->color = color;
    }
}

/* Update effect motion, collisions, sprite fading and growth, and expiration. */
void advance_colliding_particle_sprite(RandomizedPalettedSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 height;
    s32 brightness;
    u16 scale_x;
    u16 scale_y;
    u16 collide_x;
    u16 collide_y;
    s32 collide_z;

    position->x.v = (s32) (position->x.v + effect->velocity_x);
    effect->velocity_x = (s32) (effect->velocity_x + effect->accel_x);
    collide_x = position->x.w.i;
    collide_y = position->y.w.i;
    collide_z = position->z.w.i;
    particle_activity = 1;
    if ((sample_terrain_surface_height(collide_x, collide_y, collide_z) < 0x200) &&
        (check_left_tile_and_center_height(position->x.w.i, position->y.w.i, position->z.w.i) != 0)) {
        /* BUG: the acceleration was already added above, so this subtracts more than the move added. A blocked
         * sprite ends one acceleration step away from where it started, here in x and below in y. */
        position->x.v = (s32) (position->x.v - effect->velocity_x);
        effect->velocity_x = 0;
        effect->accel_x = 0;
    }
    position->y.v = (s32) (position->y.v + effect->velocity_y);
    effect->velocity_y = (s32) (effect->velocity_y + effect->accel_y);
    if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i) < 0x200)
        && (check_left_tile_and_center_height(position->x.w.i, position->y.w.i, position->z.w.i) != 0)) {
        position->y.v = (s32) (position->y.v - effect->velocity_y);
        effect->velocity_y = 0;
        effect->accel_y = 0;
    }
    position->z.v = (s32) (position->z.v + effect->velocity_z);
    effect->velocity_z += effect->accel_z;
    effect->velocity_x = (s32) ((effect->velocity_x * 0x60) / 100);
    effect->velocity_y = (s32) ((effect->velocity_y * 0x60) / 100);
    height = position->z.w.i;
    if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 0x10)
        < height) {
        effect->velocity_z = 0;
        position->z.w.i = (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            (u16) position->z.w.i - 4) - 0x11);
        position->z.w.frac = 0;
        if (effect->bounced == 0) {
            effect->bounced = 1;
            effect->velocity_x = (s32) ((((rand() & 0x7F) << 0xB) + (-0x20000)) * 2);
            effect->velocity_y = (s32) ((((rand() & 0x7F) << 0xB) + (-0x20000)) * 2);
        }
    }
    brightness = (s32) (effect->remaining_ticks << 7) / effect->initial_ticks;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    effect->animation_ticks++;
    if ((s16) effect->animation_ticks == 3) {
        advance_sprite_animation_and_textures(sprite);
        effect->animation_ticks = 0;
    }
    sprite->scale_x += 0xC8;
    if ((u32) ((s16)sprite->scale_x & 0xFFFF) >= 0x1001U) {
        sprite->scale_x = 0x1000;
    }
    sprite->scale_y += 0xC8;
    if ((u32) ((s16)sprite->scale_y & 0xFFFF) >= 0x1001U) {
        sprite->scale_y = 0x1000;
    }
    effect->remaining_ticks--;
    if ((s16)effect->remaining_ticks <= 0) {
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
    if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
        position->z.w.i) != 0) {
        /* BUG: the acceleration was already added above, so this subtracts more than the move added. A blocked
         * sprite ends one acceleration step away from where it started, here in x and below in y. */
        position->x.v -= motion->velocity_x;
        motion->velocity_x = 0;
        motion->accel_x = 0;
    }
    position->y.v += motion->velocity_y;
    motion->velocity_y += motion->accel_y;
    if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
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
    if ((s16)motion->ticks_left <= 0) {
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

    if ((s16)effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates an effect with randomized position offsets and initializes its rendering state. */
void create_randomized_paletted_sprite(void *unused_0, void *unused_1, void *unused_2, s16 x, s16 y, s16 z) {
    ObjectNodeHeader *node;
    RandomizedPalettedSpriteBody *state;
    SpriteFrameState *render;
    ObjectPosition *position;
    s16 size;
    s32 jitter;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        state = NODE_BODY(node);
        size = (rand() & 7) + 0x20;
        state->remaining_ticks = size;
        state->initial_ticks = size;
        node->update_callback = advance_colliding_particle_sprite;
        register_node(node, project_sprite_chain);
        render = node->sprite;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr = 0x60;
        render->flags |= SPRITE_FLIP_Y;
        render->depth_bias = 0;
        position = node->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        position->x.w.i += ((u16)view_reference_entity.x.w.i);
        position->y.w.i += ((u16)view_reference_entity.y.w.i);
        position->z.w.i += ((u16)view_reference_entity.z.w.i);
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
        render->scale_x = 0xC00;
        render->scale_y = 0xC00;
        render->color.c.r = render->color.c.g = render->color.c.b = 0x80;
        render->clut = 0x7DCF;
        render->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render, effect_sprite_sources, 0);
    }
}



/* Spawns a sprite effect with randomized position and motion based on the source direction. */
void create_lingering_ballistic_sprite(StagedParticleSpell *spell, s32 unused_1, s32 unused_2, s16 offset_x, s16 offset_y,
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
    directions = direction_points.p;
    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        motion = NODE_BODY(effect);
        motion->ticks_left = 0xF;
        effect->update_callback = advance_terrain_colliding_sprite;
        register_node(effect, project_sprite_chain);

        sprite = effect->sprite;
        sprite->tpage_abr = 0x20;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->angle_z = (((s16)rand()) & 7) << 9;
        sprite->depth_bias = 0;

        position = effect->position;
        position->x.w.i = offset_x;
        position->y.w.i = offset_y;
        position->z.w.i = offset_z;
        position->x.w.i += ((u16)view_reference_entity.x.w.i);
        position->y.w.i += ((u16)view_reference_entity.y.w.i);
        position->z.w.i += ((u16)view_reference_entity.z.w.i);

        position->x.w.i += (((s16)rand()) & 0x3F) - 0x20;
        position->y.w.i += (((s16)rand()) & 0x3F) - 0x20;
        position->z.w.i += (((s16)rand()) & 0x3F) - 0x40;

        motion->velocity_z = -0x60000;
        motion->accel_z = 0x20000;
        direction = directions;
        direction_index = spell->table_index;
        direction += direction_index;
        motion->velocity_x = direction->x << 18;
        direction = directions;
        direction_index = spell->table_index;
        direction += direction_index;
        motion->velocity_y = (u16)direction->y << 18;

        motion->velocity_x +=
            -0x80000 + ((((s16)rand()) & 0x3FFF) << 6);
        motion->velocity_y +=
            -0x80000 + ((((s16)rand()) & 0x3FFF) << 6);
        motion->velocity_z +=
            -0x80000 + ((((s16)rand()) & 0x3FFF) << 6);

        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = 0x800;
        sprite->color.c.r = sprite->color.c.g =
            sprite->color.c.b = 0x80;
        sprite->clut = 0x7DCE;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}




/* Spawns an effect with randomized position and direction-based motion. */
void create_brief_ballistic_sprite(StagedParticleSpell *spell, s32 unused_1, s32 unused_2, s16 x, s16 y,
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
    point_base = points.p;
    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        motion = NODE_BODY(effect);
        motion->ticks_left = 0x4;
        effect->update_callback = advance_terrain_colliding_sprite;
        register_node(effect, project_sprite_chain);

        sprite = effect->sprite;
        sprite->tpage_abr = 0x20;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->angle_z = (((s16)rand()) & 7) << 9;
        sprite->depth_bias = 0;

        position = effect->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        position->x.w.i += ((u16)view_reference_entity.x.w.i);
        position->y.w.i += ((u16)view_reference_entity.y.w.i);
        position->z.w.i += ((u16)view_reference_entity.z.w.i);

        position->x.w.i += (((s16)rand()) & 0x3F) - 0x20;
        position->y.w.i += (((s16)rand()) & 0x3F) - 0x20;
        position->z.w.i += (((s16)rand()) & 0x3F) - 0x40;

        motion->velocity_z = -0x60000;
        motion->accel_z = 0x20000;
        point = point_base;
        point_index = spell->table_index;
        point += point_index;
        motion->velocity_x = point->x << 18;
        point = point_base;
        point_index = spell->table_index;
        point += point_index;
        motion->velocity_y = (u16)point->y << 18;

        motion->velocity_x +=
            -0x80000 + ((((s16)rand()) & 0x3FFF) << 6);
        motion->velocity_y +=
            -0x80000 + ((((s16)rand()) & 0x3FFF) << 6);
        motion->velocity_z +=
            -0x80000 + ((((s16)rand()) & 0x3FFF) << 6);

        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = 0x1000;
        sprite->color.c.r = sprite->color.c.g =
            sprite->color.c.b = 0x80;
        sprite->clut = 0x7DCE;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, fading_sprite_entries, 0);
    }
}


   /* The timed rectangle effect reads the player position from the primary actor's node header. */

/* Creates an object in the first free rectangle slot and marks completion when the timer expires. */
void create_timed_rectangle_effect(StagedRectangleSpriteBody *owner) {
    s16 center[2];
    RectTable slot_rects;
    s16 slot;
    ObjectNodeHeader *child;
    TimedRectangleChildBody *child_work;
    SpriteFrameState *display;
    ObjectPosition *source_vector;
    ObjectPosition *child_vector;
    u16 ticks_left;

    slot_rects = target_particle_texture_rects;

    particle_activity = 1;

    slot = 0;
    while (slot < 8 && owner->occupied_slots[slot] != 0) {
        slot++;
    }

    if (slot != 8) {
        owner->occupied_slots[slot] = 1;
        center[0] = slot_rects.rect[slot].x + ((s16)slot_rects.rect[slot].w >> 1);
        center[1] = slot_rects.rect[slot].y + 0x30;
        draw_transformed_sprite_with_clip_rect(primary_actor_record, &slot_rects.rect[slot], center, 1, 1);

        child = allocate_flagged_object_node(0x212);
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
            display->scale_x = display->scale_y = 0x1000;
            display->color.c.r = display->color.c.g = display->color.c.b = 0x80;

            __builtin_memcpy(&child_work->part, &staged_particle_sprite_data, sizeof(child_work->part));
            display->source = &child_work->part;
            child_work->part.u0 = (u8)slot_rects.rect[slot].x - 0x40;
            child_work->part.v0 = slot_rects.rect[slot].y;
        }
    }

    owner->ticks_left--;
    if ((s16)owner->ticks_left <= 0) {
        NODE_MARK_REMOVE(owner);
    }
}


   /* The staged rectangle reads its source position pointer from the header preceding the source body. */

/* Creates a display object at the source position with zero scale and color. */
void create_staged_rectangle_sprite(StagedParticleSpell *spell, s32 unused_position, s32 unused_render) {
    ObjectNodeHeader *object;
    StagedRectangleSpriteBody *object_state;
    SpriteFrameState *display;
    ObjectPosition *source_pos;
    ObjectPosition *object_pos;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        object_state = NODE_BODY(object);
        object_state->ticks_left = 0xB;
        object_state->source = spell;
        object->update_callback = create_timed_rectangle_effect;
        register_node(object, project_sprite_chain);

        display = object->sprite;
        display->tpage_abr = 0x20;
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

   /* Advance the effect animation, offset its sprite, and mark it expired when its lifetime ends. */
void expand_and_animate_sprite_effect(StagedParticleEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 frame_ticks;

    effect->ticks_left--;
    sprite->scale_x += 0x7C;
    sprite->scale_y += 0x54;
    particle_activity = 1;
    effect->frame_ticks++;
    if ((s16)effect->frame_ticks == 3) {
        effect->elapsed_ticks++;
        if ((s16)effect->elapsed_ticks < 7) {
            effect->frame_ticks = 0;
            effect->part.u0 += 0x18;
            if ((effect->part.u0 & 0xFF) == 0x60) {
                effect->part.u0 = 0;
                effect->part.v0 += 0x20;
            }
        }
    }
    if ((s16)effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

   /* Advance the effect animation and flag completion when its countdown expires. */
void shrink_effect_and_step_texture(StagedParticleEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    effect->ticks_left--;
    sprite->scale_x -= 0x300;
    sprite->scale_y -= 0x200;
    effect->part.u0 -= 0x18;
    if ((effect->part.u0 & 0xFF) == 0xE8) {
        effect->part.u0 = 0x18;
        effect->part.v0 -= 0x20;
    }
    if ((s16)effect->ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

   /* Updates and renders a shrinking object with collision and lifetime checks. */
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
    if (check_left_tile_and_center_height(collide_x, collide_y, collide_z) != 0) {
        /* BUG: the acceleration was already added above, so this subtracts more than the move added. A blocked
         * sprite ends one acceleration step away from where it started, here in x and below in y. */
        position->x.v -= body->velocity_x;
        body->velocity_x = 0;
        body->accel_x = 0;
    }

    position->y.v += body->velocity_y;
    body->velocity_y += body->accel_y;
    if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
                           position->z.w.i) != 0) {
        position->y.v -= body->velocity_y;
        body->velocity_y = 0;
        body->accel_y = 0;
    }

    position->z.v += body->velocity_z;
    body->velocity_z += body->accel_z;

    height = position->z.w.i;
    if ((s16)sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                           position->z.w.i - 4) - 0x10 < height) {
        body->velocity_x = body->velocity_y = body->velocity_z = 0;
        position->z.w.i =
            sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                          position->z.w.i - 4) - 0x11;
        position->z.w.frac = 0;
        body->ticks_left = 0;
    }

    if ((s16)body->elapsed_ticks++ >= 3) {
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
                  (s16)(position->x.w.i - ((u16)view_reference_entity.x.w.i)),
                  (s16)(position->y.w.i - ((u16)view_reference_entity.y.w.i)),
                  (s16)(position->z.w.i - ((u16)view_reference_entity.z.w.i)));

    if ((s16)--body->ticks_left <= 0) {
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
    u16 age;
    u16 reduced_scale_x;
    u16 reduced_scale_y;
    s16 scale_x;
    s16 next_scale_y;

    position->x.v += effect->velocity_x;
    effect->velocity_x += effect->accel_x;

    check_x = position->x.w.i;
    check_y = position->y.w.i;
    check_z = position->z.w.i;
    particle_activity = 1;
    if (check_left_tile_and_center_height(check_x, check_y, check_z) != 0) {
        /* BUG: the acceleration was already added above, so this subtracts more than the move added. A blocked
         * sprite ends one acceleration step away from where it started, here in x and below in y. */
        position->x.v -= effect->velocity_x;
        effect->velocity_x = 0;
        effect->accel_x = 0;
    }
    position->y.v += effect->velocity_y;
    effect->velocity_y += effect->accel_y;
    if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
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
    if ((s16)age >= 3) {
        scale_x = sprite->scale_x;
        next_scale_y = sprite->scale_y;
        reduced_scale_x = scale_x - 0x100;
        scale_x = reduced_scale_x;
        if ((s16)reduced_scale_x < 0) {
            scale_x = 0;
        }
        reduced_scale_y = next_scale_y - 0x100;
        next_scale_y = reduced_scale_y;
        if ((s16)reduced_scale_y < 0) {
            next_scale_y = 0;
        }
        if ((next_scale_y == 0) || (scale_x == 0)) {
            effect->ticks_left = 0;
        }
        sprite->scale_x = scale_x;
        sprite->scale_y = next_scale_y;
    }
    create_randomized_paletted_sprite(effect, position, sprite,
        (s16)(position->x.w.i - ((u16)view_reference_entity.x.w.i)),
        (s16)(position->y.w.i - ((u16)view_reference_entity.y.w.i)),
        (s16)(position->z.w.i - ((u16)view_reference_entity.z.w.i)));
    effect->ticks_left--;
    if ((s16)effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Update the staged particle effect and clear its actor state when it finishes. */
void update_staged_particle_effect(StagedParticleSpell *work, s32 position_arg, s32 sprite_arg)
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
    u16 *pending_effect_count;
    u16 dungeon_count;
    u8 object_kind;
    s16 init_timer;
    s32 spawn_timer;
    u32 random;
    u16 local_y;

    offsets = target_effect_direction_steps;
    work->counter++;
    switch (work->spell.phase) {
    case 0:
        player = (PlayerRecord *)primary_actor_record;
        init_timer = 33;
        player->trail_sprite_source = 0;
        player->actor.action_timer = init_timer;
        linked_effect_chain_count[0] = 6;
        particle_activity = 1; work->spell.phase++;
    /* fallthrough */
    case 1:
        if ((*work->spell.context & 0x80) == 0) {
            return;
        }
        effect_actor = primary_actor_record;
        work->timer = 45;
        /* The counter occupies the unsigned high half of the action scratch word. */
        pending_effect_count = (u16 *)&effect_actor->action_data + 1;
        dungeon_count = *pending_effect_count;
        dungeon_count--;
        *pending_effect_count = dungeon_count;
        object_kind = work->spell.spell_id;
        effect_actor->tail.player.attack_spell_id = object_kind;
        actor = primary_actor_record;
        direction_index = (actor->facing >> 9) & 7;
        work->spell.phase++;
        work->counter = 0;
        work->table_index = direction_index;
        create_staged_rectangle_sprite(work, position_arg, sprite_arg);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        drain_audio_commands_and_service_channels();
        return;

    case 2:
        if (work->timer < 39) {
            if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, (SVECTOR *)&work->x, 0)) {
                if (work->timer == 38) {
                    effect = allocate_flagged_object_node(0x212);
                    if (effect != 0) {
                        motion = NODE_BODY(effect);
                        motion->ticks_left = 33;
                        effect->update_callback = expand_and_animate_sprite_effect;
                        register_node(effect, project_sprite_chain);
                        sprite = effect->sprite;
                        sprite->tpage_abr = 32;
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
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
                        motion->part = staged_particle_small_sprite_source;
                        sprite->source = &motion->part;
                    }
                }

                if (work->timer < 6) {
                    effect = allocate_flagged_object_node(0x212);
                    if (effect != 0) {
                        StagedRectangleSpriteBody *rectangle = NODE_BODY(effect);

                        rectangle->ticks_left = 1;
                        effect->update_callback = fade_staged_rectangle_sprite;
                        register_node(effect, project_sprite_chain);
                        sprite = effect->sprite;
                        sprite->tpage_abr = 32;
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
                        sprite->scale_x = 0x1800;
                        sprite->scale_y = 0x1000;
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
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

    case 3:
        if (primary_actor_record->target != 0) {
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
                        effect = allocate_flagged_object_node(0x212);
                        if (effect != 0) {
                            motion = NODE_BODY(effect);
                            motion->ticks_left = 30;
                            motion->initial_ticks = 30;
                            effect->update_callback = advance_particle_emitting_projectile;
                            register_node(effect, project_sprite_chain);
                            sprite = effect->sprite;
                            sprite->tpage_abr = 32;
                            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                            motion->velocity_z = (s32)0xFFF20000;
                            motion->accel_z = 0x00020000;
                            motion->velocity_x = (s32)offsets.p[work->table_index].x << 19;
                            motion->velocity_y = (u16)offsets.p[work->table_index].y << 19;
                            random = func_80069EF8();
                            motion->velocity_x += (s32)0xFFFC0000 + ((random & 0x1FFF) << 6);
                            random = func_80069EF8();
                            motion->velocity_y += (s32)0xFFFC0000 + ((random & 0x1FFF) << 6);
                            random = func_80069EF8();
                            motion->velocity_z += (s32)0xFFFC0000 + ((random & 0x1FFF) << 6);
                            pos = effect->position;
                            pos->x.w.i = work->x;
                            local_y = work->y;
                            pos->y.w.i = local_y;
                            pos->z.w.i = work->z - 16;
                            pos->x.w.i += view_reference_entity.x.w.i;
                            pos->y.w.i += view_reference_entity.y.w.i;
                            pos->z.w.i += view_reference_entity.z.w.i;
                            sprite->scale_x = sprite->scale_y = 0x1000;
                            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
                            motion->part = staged_particle_square_sprite_source;
                            sprite->source = &motion->part;
                        }
                        if (work->timer == spawn_timer) {
                            effect = allocate_flagged_object_node(0x212);
                            if (effect != 0) {
                                motion = NODE_BODY(effect);
                                motion->ticks_left = 30;
                                motion->initial_ticks = 30;
                                effect->update_callback = shrink_particle_emitting_projectile;
                                register_node(effect, project_sprite_chain);
                                sprite = effect->sprite;
                                sprite->tpage_abr = 32;
                                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                                motion->velocity_z = (s32)0xFFF20000;
                                motion->accel_z = 0x00020000;
                                motion->velocity_x = (s32)offsets.p[work->table_index].x << 18;
                                motion->velocity_y = (u16)offsets.p[work->table_index].y << 18;
                                random = func_80069EF8();
                                motion->velocity_x += (s32)0xFFF80000 + ((random & 0x3FFF) << 6);
                                random = func_80069EF8();
                                motion->velocity_y += (s32)0xFFF80000 + ((random & 0x3FFF) << 6);
                                random = func_80069EF8();
                                motion->velocity_z += (s32)0xFFF80000 + ((random & 0x3FFF) << 6);
                                pos = effect->position;
                                pos->x.w.i = work->x;
                                local_y = work->y;
                                pos->y.w.i = local_y;
                                pos->z.w.i = work->z - 16;
                                pos->x.w.i += view_reference_entity.x.w.i;
                                pos->y.w.i += view_reference_entity.y.w.i;
                                pos->z.w.i += view_reference_entity.z.w.i;
                                sprite->scale_x = sprite->scale_y = 0x1000;
                                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
                                motion->part = staged_particle_square_sprite_source;
                                sprite->source = &motion->part;
                            }
                        }
                    }
                }
            }
        } else {
            if (work->timer == 16) {
                effect = allocate_flagged_object_node(0x212);
                if (effect != 0) {
                    motion = NODE_BODY(effect);
                    motion->ticks_left = 7;
                    motion->initial_ticks = 7;
                    effect->update_callback = shrink_effect_and_step_texture;
                    register_node(effect, project_sprite_chain);
                    sprite = effect->sprite;
                    sprite->tpage_abr = 32;
                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    pos = effect->position;
                    pos->x.w.i = work->x;
                    local_y = work->y;
                    pos->y.w.i = local_y;
                    pos->z.w.i = work->z;
                    pos->x.w.i += view_reference_entity.x.w.i;
                    pos->y.w.i += view_reference_entity.y.w.i;
                    pos->z.w.i += view_reference_entity.z.w.i;
                    sprite->scale_x = 0x1800;
                    sprite->scale_y = 0x1000;
                    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
                    motion->part = staged_particle_wide_sprite_source;
                    sprite->source = &motion->part;
                }
            }
            if (work->timer >= 13) {
                for (particle_index = 0; particle_index < 2; particle_index++) {
                    create_randomized_paletted_sprite(work, position_arg, sprite_arg,
                        work->x, work->y, (s16)(work->z - 8));
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            work->timer--;
            if (work->timer >= 0) {
                return;
            }
        }
        work->spell.phase = 4;
        return;

    case 4:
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
