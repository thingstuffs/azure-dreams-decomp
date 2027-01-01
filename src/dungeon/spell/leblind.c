#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
/* Shaded particles, terrain collisions, chasing-star trails, and owner-following effects. */
#include "dungeon/spell/leblind.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "dungeon/data.h"
#include "dungeon/effect/sprite/directional_entries.h"
#include "shared/dungeon_status.h"
#include "shared/actor_property_flags.h"
#include "shared/dir_step.h"

#define STAR_PARTS_IDLE 0

void (*const leblind_entry)(ChasingStarSpellBody *, ObjectPosition *, SpriteFrameState *) = update_leblind_spell;
const SpriteDirectionSteps sprite_route_direction_offsets = { { { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, 65504 }, { 0, 65504 }, { 32, 65504 } } };

s32 project_linked_shaded_points(PointRecord *start_node, ObjectPosition *start_coords) {
    GameWork *game_work;
    SpriteQuadScratch *scratch;
    GpuContext *render_state;
    GpuContext *final_state;
    void *packet_end;
    PointPacket *packet;
    PointRecord *node;
    ObjectPosition *coords;
    ObjectNodeHeader *next_node;
    u32 depth_index;
    u16 coord_x;

    node = start_node;
    coords = start_coords;
    game_work = &g_game_work;
    render_state = g_game_work.draw_buffer;
    scratch = SPRITE_SCRATCH;

    scratch->packet_cursor = render_state->packetCursor;
    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];

    for (;;) {
        coord_x = coords->x.w.i;
        packet = scratch->packet_cursor;
        scratch->position.vx = coord_x;
        scratch->position.vy = coords->y.w.i;
        scratch->position.vz = coords->z.w.i;
        scratch->packet_cursor = packet + 1;

        depth_index = RotTransPers(&scratch->position, &packet->xy, &scratch->depth_cue,
                                   &scratch->gte_flag);
        scratch->sort_depth = depth_index;

        if (depth_index < GPU_ORDER_DEPTH_COUNT) {
            s32 color_or_tpage;
            s32 texture_depth;
            s32 blend_mode;
            u32 page_x;
            s32 opcode;
            DR_MODE *mode_packet;

            packet->color.word = node->color;
            packet->color.c.r = packet->color.c.r * node->brightness / 256;

            packet->color.c.g = packet->color.c.g * node->brightness / 256;

            color_or_tpage = packet->color.c.b * node->brightness;
            if (color_or_tpage < 0) {
                color_or_tpage += 0xFF;
                texture_depth = TEXTURE_4BIT;
            } else {
                texture_depth = TEXTURE_4BIT;
            }
            blend_mode = BLEND_RATE_ADD;
            packet->color.c.b = color_or_tpage >> 8;
            setlen(packet, GPU_TILE_1_LENGTH);
            opcode = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            page_x = texture_depth;
            packet->color.c.cd = opcode;

            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            color_or_tpage = GetTPage(texture_depth, blend_mode, page_x, texture_depth);
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, color_or_tpage, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], mode_packet);
        }

        next_node = NODE_HEADER(node)->chain_next;
        node = NODE_BODY(next_node);
        if (next_node == NULL) {
            break;
        }
        coords = next_node->position;
    }

    final_state = game_work->draw_buffer;
    packet_end = scratch->packet_cursor;
    final_state->packetCursor = packet_end;
    return 0;
}

/* Lets the point sink while it is above the ground, dims it and removes it when its brightness runs out. */
void update_jittered_effect_toward_terrain(PointRecord *point, ObjectPosition *position) {
    u16 x;
    u16 y;
    u16 z;
    u16 probe_z;
    s32 height_limit;
    s32 random_value;

    z = position->z.w.i;
    x = position->x.w.i;
    y = position->y.w.i;
    probe_z = z + 2;
    linked_point_effect_updated[0] = 1;
    height_limit = sample_terrain_surface_height(x, y, probe_z);
    if (position->z.w.i < height_limit) {
        random_value = rand();
        position->z.v += 0x20000 + (random_value & 0xFFF);
    }

    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Creates an object at a randomized offset from the source and initializes its fields. */
void create_jittered_terrain_seeking_point(
    ObjectNodeHeader *source,
    s16 direction,
    s32 point_color,
    s16 brightness,
    s16 offset_x,
    s16 offset_y,
    s16 offset_z) {
    u32 color = point_color;
    ObjectNodeHeader *object_cursor;
    PointRecord *point;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 bias_x;
    s16 bias_y;
    s16 bias_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    s32 (*draw_callback)(PointRecord *, ObjectPosition *);
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    object_cursor = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source->next);
    if (object_cursor != NULL) {
        object_cursor->update_callback = update_jittered_effect_toward_terrain;
        jitter_x = rand() & 0x1F;
        position_x = source->position->x.w.i;
        dest_x = object_cursor->position;
        position_x += jitter_x;
        bias_x = offset_x - 16;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = source->position->y.w.i;
        dest_y = object_cursor->position;
        position_y += jitter_y;
        bias_y = offset_y - 16;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        draw_callback = project_linked_shaded_points;
        jitter_z &= 0x1F;
        position_z = source->position->z.w.i;
        point = NODE_BODY(object_cursor);
        dest_z = object_cursor->position;
        position_z += jitter_z;
        bias_z = offset_z - 16;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        point->direction = direction;
        point->brightness = brightness;
        register_node(object_cursor, draw_callback);
        point->color = color;
    }
}

/* Advance position and object state, then flag completion on timeout or object status. */
void move_and_grow_timed_sprite(GrowingTimedSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 position_z;
    s32 step_z;

    position->x.v += body->velocity_x;
    position->y.v += body->velocity_y;
    position_z = position->z.v;
    step_z = body->velocity_z;
    linked_point_effect_updated[0] = 1;
    position->z.v = position_z + step_z;
    advance_sprite_animation_and_textures(sprite);

    sprite->scale_x += 0x80;
    sprite->scale_y += 0x80;

    body->remaining--;
    if (body->remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}

/* Decrement the record counter and set completion flags when it reaches zero. */
void tick_route_effect_countdown(ChasingStarEffectBody *body) {
    s16 counter;

    counter = body->remaining;
    linked_point_effect_updated[0] = 1;
    counter--;
    body->remaining = counter;
    if (counter <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Updates effect motion, collisions, animation, scale, and expiration. */
void update_damped_ground_sliding_sprite(SlidingGroundSpriteBody *body, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    u16 x;
    u16 y;
    s32 current_z;
    s32 collision_z;

    position->x.v += body->velocity_x;
    body->velocity_x += body->accel_x;
    x = position->x.w.i;
    y = position->y.w.i;
    if (is_position_blocked_or_without_floor(
            x, y, (collision_z = position->z.w.i, linked_point_effect_updated[0] = 1, collision_z)) != 0) {
        /* The acceleration is already part of the velocity here, so the subtraction would take back too much; harmless,
         * because no sprite with this callback gets an acceleration in x or y. */
        position->x.v -= body->velocity_x;
        body->velocity_x = 0;
        body->accel_x = 0;
    }
    position->y.v += body->velocity_y;
    body->velocity_y += body->accel_y;
    x = position->x.w.i;
    y = position->y.w.i;
    if (is_position_blocked_or_without_floor(x, y, position->z.w.i) != 0) {
        position->y.v -= body->velocity_y;
        body->velocity_y = 0;
        body->accel_y = 0;
    }
    position->z.v += body->velocity_z;
    body->velocity_z += body->accel_z;
    body->velocity_x = (body->velocity_x * 0x60) / 100;
    body->velocity_y = (body->velocity_y * 0x60) / 100;
    current_z = position->z.w.i;
    x = position->x.w.i;
    y = position->y.w.i;
    if ((sample_terrain_surface_height(x, y, position->z.w.i - 4) - 0x10) < current_z) {
        body->velocity_z = 0;
        x = position->x.w.i;
        y = position->y.w.i;
        position->z.w.i = (sample_terrain_surface_height(x, y, position->z.w.i - 4) - 17);
        position->z.w.frac = 0;
        if (body->hit_ground == 0) {
            body->hit_ground = 1;
            body->velocity_x = (((rand() & 0x7F) << 11) + (-0x20000)) * 3;
            body->velocity_y = (((rand() & 0x7F) << 11) + (-0x20000)) * 3;
        }
    }
    body->frame_count++;
    if (!(body->frame_count & 3)) {
        advance_sprite_animation_and_textures(sprite);
    }
    sprite->scale_x += 0x64;
    if (sprite->scale_x >= 0x1001) {
        sprite->scale_x = ONE;
    }
    sprite->scale_y += 0x64;
    if (sprite->scale_y >= 0x1001) {
        sprite->scale_y = ONE;
    }
    body->ticks_left--;
    if (body->ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}

static __inline__ void configure_star_trail(SpriteFrameState *sprite, SpriteFrameState *gfx,
                                            ChasingStarEffectBody *trail, s32 depth_bias, SpritePartTexture *part) {
    sprite->scale_x = sprite->scale_y = ONE;
    sprite->depth_bias = depth_bias;
    sprite->color.c.r = gfx->color.c.r;
    sprite->color.c.g = gfx->color.c.g;
    sprite->color.c.b = gfx->color.c.b;
    sprite->angle_z = rand() & ANGLE_MASK;
    trail->part = *part;
    sprite->source = &trail->part;
}

/* Values of ChasingStarMotionBody.phase. */
enum ChasingStarMotionPhase {
    STAR_MOTION_CHASE = 0, /* Trail sparks while closing on the target or fly straight until a miss ends the shot */
    STAR_MOTION_PAUSE = 1, /* The star stays 15 ticks at the target, the tick of the arrival included */
    /* Shrink and scatter sprites for 41 ticks, then try to confuse the target unless reflected */
    STAR_MOTION_SCATTER = 2,
    STAR_SHRINK_AWAY = 3, /* Shrink in 21 steps, the first of them with the last scatter */
};

/* Per-frame chasing-star step: fly at the caster's target and try to confuse it, or
 * fly straight ahead for up to 32 steps without one, and spawn the two trailing sprites. */
void update_chasing_star_and_try_confusion(ChasingStarMotionBody *star_body, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    ObjectPosition *target_position;
    ActorRecord *caster;
    ObjectNodeHeader *child_node;
    SpriteFrameState *child_sprite;
    ObjectPosition *child_motion;
    s32 loop_count;
    /* The parent header for the point emitter, then the growing sprite body. */
    void *node_or_body;
    ChasingStarEffectBody *countdown;

    linked_point_effect_updated[0] = 1;
    caster = star_body->caster;
    if (star_body->phase == STAR_MOTION_CHASE) {
        s32 roll;

        loop_count = 0;
spawn_jittered_star_point:
        roll = rand();
        node_or_body = NODE_HEADER(star_body);
        create_jittered_terrain_seeking_point(node_or_body, star_body->direction, COLOR_BRIGHT_GRAY,
                                              (roll & 0xFF) | 0x80, 0,
                                              0, 0);
        loop_count++;
        if (loop_count < 4) goto spawn_jittered_star_point;
        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i, position->z.w.i, star_body->target) !=
            0) {
            star_body->spell_state->child_finished = 1;
            NODE_MARK_REMOVE(star_body);
            return;
        }
        if (star_body->has_target != 0) {
            s32 offset_x;
            s32 axis_distance;
            s32 offset_y;
            s32 distance_x;
            s32 distance_y;
            s16 star_coord;
            s16 target_coord;
            target_position = NODE_HEADER(star_body->target)->position;
            if (position->z.v < target_position->z.v - 0x800000) {
                star_body->velocity_z /= 2;
            }
            offset_x = position->x.w.i - target_position->x.w.i;
            if (abs(offset_x) < 8) {
                if (abs(star_body->velocity_x) > 0x40000) {
                    star_body->velocity_x /= 2;
                }
            } else if (star_body->velocity_x == 0) {
                star_body->velocity_x = offset_x > 0 ? -0x200000 : 0x200000;
            }
            offset_y = position->y.w.i - target_position->y.w.i;
            if (abs(offset_y) < 8) {
                if (abs(star_body->velocity_y) > 0x40000) {
                    star_body->velocity_y /= 2;
                }
            } else if (star_body->velocity_y == 0) {
                star_body->velocity_y = offset_y > 0 ? -0x200000 : 0x200000;
            }
            star_coord = position->x.w.i;
            target_coord = target_position->x.w.i;
            distance_x = abs(star_coord - target_coord);
            if (distance_x >= 193) {
                position->x.v += star_body->velocity_x;
            } else if (distance_x >= 4) {
                position->x.v += (star_body->velocity_x * distance_x) / 192;
            } else if (star_body->target_tile_x != star_body->caster_tile_x) {
                star_body->phase = STAR_MOTION_PAUSE;
                star_body->phase_ticks = 0;
            }
            if (star_body->target_tile_x != star_body->caster_tile_x) {
                s32 v = star_body->velocity_x;
                if (v > 0) {
                    if (target_coord <= star_coord) {
                        star_body->phase = STAR_MOTION_PAUSE;
                        star_body->phase_ticks = 0;
                    }
                } else if (v < 0) {
                    if (star_coord <= target_coord) {
                        star_body->phase = STAR_MOTION_PAUSE;
                        star_body->phase_ticks = 0;
                    }
                }
            }
            star_coord = position->y.w.i;
            target_coord = target_position->y.w.i;
            distance_y = abs(star_coord - target_coord);
            if (distance_y >= 193) {
                position->y.v += star_body->velocity_y;
            } else if (distance_y >= 4) {
                position->y.v += (star_body->velocity_y * distance_y) / 192;
            } else if (star_body->target_tile_y != star_body->caster_tile_y) {
                star_body->phase = STAR_MOTION_PAUSE;
                star_body->phase_ticks = 0;
            }
            if (star_body->target_tile_y != star_body->caster_tile_y) {
                s32 v = star_body->velocity_y;
                if (v > 0) {
                    if (target_coord <= star_coord) {
                        star_body->phase = STAR_MOTION_PAUSE;
                        star_body->phase_ticks = 0;
                    }
                } else if (v < 0) {
                    if (star_coord <= target_coord) {
                        star_body->phase = STAR_MOTION_PAUSE;
                        star_body->phase_ticks = 0;
                    }
                }
            }
            if (star_body->velocity_x != 0) {
                star_coord = position->x.w.i;
                target_coord = target_position->x.w.i;
            } else {
                star_coord = position->y.w.i;
                target_coord = target_position->y.w.i;
            }
            axis_distance = abs(star_coord - target_coord);
            if (axis_distance >= 193) {
                position->z.v += star_body->velocity_z;
            } else if (axis_distance >= 4) {
                position->z.v += (star_body->velocity_z * axis_distance) / 192;
            }
        } else {
            star_body->steps_left--;
            position->x.v += star_body->velocity_x;
            position->y.v += star_body->velocity_y;
            position->z.v += star_body->velocity_z;
            if (star_body->steps_left <= 0) {
                star_body->spell_state->child_finished = 1;
                NODE_MARK_REMOVE(star_body);
                return;
            }
        }
    }
    if (star_body->phase == STAR_MOTION_PAUSE) {
        if (star_body->phase_ticks == 0) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            drain_audio_commands_and_service_channels();
        }
        star_body->phase_ticks++;
        if (star_body->phase_ticks >= 0xF) {
            star_body->phase_ticks = 0;
            star_body->phase++;
        }
    }
    if (star_body->phase == STAR_MOTION_SCATTER) {
        SlidingGroundSpriteBody *child;

        star_body->phase_ticks++;
        sprite->scale_x -= 0x32;
        sprite->scale_y -= 0x32;
        child_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child = NODE_BODY(child_node);
        if (child_node != NULL) {
            child->ticks_left = 52;
            child_node->update_callback = update_damped_ground_sliding_sprite;
            register_node(child_node, project_sprite_chain);
            child_sprite = child_node->sprite;
            child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_sprite->tpage_abr = BLEND_ADD_QUARTER;
            child_sprite->flags |= SPRITE_FLIP_Y;
            child_motion = child_node->position;
            child_motion->x.w.i = position->x.w.i + ((rand() & 0x1F) - 0x10);
            child_motion->y.w.i = position->y.w.i + ((rand() & 0x1F) - 0x10);
            child_motion->z.w.i = position->z.w.i;
            child->velocity_z = rand() + 0x30000;
            child->accel_z = 0x6000;
            child_sprite = child_node->sprite;
            child_sprite->scale_y = child_sprite->scale_x = ONE / 2;
            child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
            child_sprite->flags |= SPRITE_OWN_CLUT;
            select_record_entry_and_value(child_sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        }
        if ((star_body->phase_ticks & 3) == 1) {
            GrowingTimedSpriteBody *growing;

            child_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);

            node_or_body = NODE_BODY(child_node);
            growing = node_or_body;
            if (child_node != NULL) {
                growing->remaining = 0x14;
                child_node->update_callback = move_and_grow_timed_sprite;
                register_node(child_node, project_sprite_chain);
                child_sprite = child_node->sprite;
                child_sprite->tpage_abr = 0;
                child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                child_motion = child_node->position;
                target_position = NODE_HEADER(star_body->target)->position;
                child_motion->x.w.i = target_position->x.w.i + ((rand() & 0x1F) - 0x10);
                child_motion->y.w.i = target_position->y.w.i + ((rand() & 0x1F) - 0x10);
                child_motion->z.w.i = target_position->z.w.i - (u8)((rand() & 0x3F) + 0x20);
                child_sprite = child_node->sprite;
                child_sprite->scale_y = child_sprite->scale_x = ONE / 2;
                growing->velocity_z = rand() - 0x20000;
                child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                child_sprite->clut = CLUT_ID(0, DUNGEON_EFFECT_CLUT_Y);
                child_sprite->flags |= SPRITE_OWN_CLUT;
                select_record_entry_and_value(child_sprite, directional_sprite_entries, 0);
            }
        }
        if (star_body->phase_ticks >= 0x29) {
            star_body->phase_ticks = 0;
            star_body->phase++;
            if (try_reflect_spell_with_mirror(caster->creature.target, ACTOR_ELEMENT_WATER, caster) == 0) {
                s16 random_bonus = (generate_random_value() & 3) + 2;
                s32 duration = (star_body->spell_variant >> 2) + random_bonus;

                try_apply_confusion_status(star_body->target,
                                           current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL
                                               ? CONFUSION_ALWAYS
                                               : CONFUSION_SPELL_THRESHOLD,
                                           duration);
            }
        }
    }
    if (star_body->phase == STAR_SHRINK_AWAY) {
        star_body->phase_ticks++;
        sprite->scale_x -= 0x32;
        sprite->scale_y -= 0x32;
        if (star_body->phase_ticks >= 0x15) {
            star_body->spell_state->child_finished = 1;
            NODE_MARK_REMOVE(star_body);
            return;
        }
    }
    child_node = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (child_node != NULL) {
        countdown = NODE_BODY(child_node);
        countdown->remaining = 1;
        child_node->update_callback = tick_route_effect_countdown;
        register_node(child_node, project_sprite_chain);
        child_sprite = child_node->sprite;
        child_sprite->tpage_abr = BLEND_ADD_QUARTER;
        child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        child_motion = child_node->position;
        child_motion->x.w.i = position->x.w.i;
        child_motion->y.w.i = position->y.w.i;
        child_motion->z.w.i = position->z.w.i;
        configure_star_trail(child_node->sprite, sprite, countdown, -1,
                             &chasing_star_first_trail_sprite_command);
    }
    child_node = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (child_node != NULL) {
        countdown = NODE_BODY(child_node);
        countdown->remaining = 1;
        child_node->update_callback = tick_route_effect_countdown;
        register_node(child_node, project_sprite_chain);
        child_sprite = child_node->sprite;
        child_sprite->tpage_abr = BLEND_ADD_QUARTER;
        child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        child_motion = child_node->position;
        child_motion->x.w.i = position->x.w.i;
        child_motion->y.w.i = position->y.w.i;
        child_motion->z.w.i = position->z.w.i;
        configure_star_trail(child_node->sprite, sprite, countdown, -2,
                             &chasing_star_second_sparkle_sprite_commands);
    }
    sprite->angle_z = rand() & ANGLE_MASK;
}

/* spell.phase of the spell with the chasing star. */
enum ChasingStarSpellPhase {
    CHASING_STAR_BEGIN = 0,
    CHASING_STAR_AT_CASTER = 1, /* stay at the caster until it lets the spell go */
    CHASING_STAR_LAUNCH = 2, /* create the star */
    CHASING_STAR_FOLLOW = 3, /* follow the star */
    CHASING_STAR_FINISH = 4, /* wait until no part was updated, then remove */
};

/* ChasingStarSpellBody.follow_marker controls whether the spell copies the star position. */
enum StarFollowMarker {
    STAR_FOLLOW_DETACHED = 0, /* Stop following the star when its node leaves */
    STAR_FOLLOW_POSITION = 99, /* Copy the live star position into the spell each frame */
};

/* Spawns and follows an entity effect, then completes its delayed cleanup. */
void update_leblind_spell(ChasingStarSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    SpriteFrameState *star_sprite;
    SVECTOR delta;
    SpriteDirectionSteps offsets;
    ActorRecord *caster;
    ObjectNodeHeader *header;
    ObjectPosition *source;
    ObjectNodeHeader *spawn;
    u16 next_state;
    u16 source_z;
    u32 facing;
    u32 direction;
    s32 state_index;
    ObjectPosition *spawn_position;

    caster = body->spell.caster;
    offsets = sprite_route_direction_offsets;
    state_index = body->spell.phase;
    header = NODE_HEADER(caster);
    source = header->position;
    switch (state_index) {
    case CHASING_STAR_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, directional_sprite_entries, 0);
        facing = (u16)caster->creature.facing;
        linked_point_effect_updated[0] = 1;
        next_state = body->spell.phase;
        direction = FACING_DIRECTION(facing);
        next_state++;
        body->direction = direction;
        body->spell.phase = next_state;

    /* fallthrough */
    case CHASING_STAR_AT_CASTER:
        if (get_sprite_attachment_vector(header->sprite->source, header->sprite, &delta, 0) == NULL) {
            if (!(header->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }
        position->x.w.i = source->x.w.i;
        position->y.w.i = source->y.w.i;
        source_z = source->z.w.i;
        position->z.w.i = source_z;

        if (!(header->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += delta.vx;
            position->y.w.i += delta.vy;
            position->z.w.i += delta.vz;
        } else {
            position->z.w.i = source_z - 64;
        }

        if (*body->spell.context & ACTION_SPELL_RELEASED) {
            body->cleanup_ticks = 0;
            body->spell.phase++;
        }
        break;

    case CHASING_STAR_LAUNCH: {
        SpriteFrameState *caster_sprite;
        ChasingStarMotionBody *star_body;
        s32 offset_x;
        s32 offset_y;
        ObjectPosition *target_position;

        spawn = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (spawn != NULL) {
            offset_x = offsets.entries[body->direction].x;
            offset_x <<= 16;
            star_body = NODE_BODY(spawn);
            star_body->velocity_x = offset_x;
            offset_y = offsets.entries[body->direction].y;
            star_body->caster = caster;
            star_body->velocity_y = offset_y << 16;
            star_body->target = caster->creature.target;
            star_body->spell_state = body;
            star_body->spell_variant = body->spell.variant;
            star_body->direction = body->direction;

            caster_sprite = NODE_HEADER(caster)->sprite;
            body->next_tile_x = caster_sprite->tile_x + dir_step_x[body->direction];
            body->next_tile_y = caster_sprite->tile_y + dir_step_y[body->direction];

            if (caster->creature.target != NULL) {
                s32 caster_tile;
                s32 tile_delta;
                star_body->target_tile_x = caster->creature.target_tile_x;
                star_body->target_tile_y = caster->creature.target_tile_y;
                star_body->caster_tile_x = caster_sprite->tile_x;
                star_body->caster_tile_y = caster_sprite->tile_y;
                star_body->has_target = 1;

                tile_delta = caster->creature.target_tile_x;
                caster_tile = caster_sprite->tile_x;
                if (tile_delta != caster_tile) {
                    tile_delta -= caster_tile;
                } else {
                    tile_delta = caster->creature.target_tile_y;
                    caster_tile = caster_sprite->tile_y;
                    tile_delta -= caster_tile;
                }
                if (tile_delta < 0) {
                    star_body->phase_ticks = -tile_delta * 2;
                } else {
                    star_body->phase_ticks = tile_delta * 2;
                }

                target_position = NODE_HEADER(caster->creature.target)->position;
                if (star_body->phase_ticks != 0) {
                    star_body->velocity_z =
                        (target_position->z.v - position->z.v + (s32)0xFF800000) /
                        (star_body->phase_ticks - 1);
                }
            } else {
                star_body->phase_ticks = 0x20;
                star_body->steps_left = 0x20;
                star_body->has_target = 0;
            }

            body->child_finished = 0;
            spawn->update_callback = update_chasing_star_and_try_confusion;
            register_node(spawn, project_sprite_chain);
            star_sprite = spawn->sprite;
            star_sprite->tpage_abr = 0;
            star_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spawn_position = spawn->position;
            spawn_position->x.v = position->x.v;
            spawn_position->y.v = position->y.v;
            spawn_position->z.v = position->z.v;
            star_sprite = spawn->sprite;
            star_sprite->color.c.r = star_sprite->color.c.g = star_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            star_sprite->scale_x = star_sprite->scale_y = ONE;
            star_body->sprite_template = chasing_star_sprite_commands_template;
            star_sprite->source = &star_body->sprite_template;
            body->star = spawn;
            body->star_position = spawn_position;
            body->follow_marker = STAR_FOLLOW_POSITION;
        }
        body->spell.phase++;
        break;
    }

    case CHASING_STAR_FOLLOW:
        if (body->follow_marker == STAR_FOLLOW_POSITION) {
            spawn = body->star;
            spawn_position = body->star_position;
            if (spawn->flags & NODE_REMOVE) {
                body->follow_marker = STAR_FOLLOW_DETACHED;
            } else {
                position->x.v = spawn_position->x.v;
                position->y.v = spawn_position->y.v;
                position->z.v = spawn_position->z.v;
            }
        }
        if (body->child_finished != 0) {
            body->cleanup_ticks = 0;
            body->spell.phase++;
        }
        break;

    case CHASING_STAR_FINISH: {
        s32 child_updated;
        s32 ticks;

        ticks = body->cleanup_ticks;
        body->cleanup_ticks = ticks + 1;
        if ((s16)(ticks + 1) >= 11) {
            child_updated = linked_point_effect_updated[0];
            body->cleanup_ticks = ticks;
            if (child_updated == STAR_PARTS_IDLE) {
                g_dungeon_status.active_actor = NULL;
                NODE_MARK_REMOVE(body);
            } else {
                linked_point_effect_updated[0] = 0;
            }
        }
        break;
    }
    }
}
