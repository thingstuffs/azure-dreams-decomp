#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
/* Shaded particles, terrain collisions, chasing-star trails, and owner-following effects. */
#include "dungeon/effect/sprite/route.h"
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

void (*const dungeon_18ee800_entry)(ChasingStarSpellBody *, ObjectPosition *, SpriteFrameState *) = update_leblind_spell;
const SpriteDirectionSteps sprite_route_direction_offsets = {{{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,65504},{0,65504},{32,65504}}};
/* Project each
 * node in
 * the routed
 * chain,
 * scale its
 * tile color
 * and link
 * the tile
 * and
 * draw-mode packet
 * into its
 * depth bucket. */

   /* Project linked nodes and enqueue shaded point primitives with their draw modes. */
s32 project_linked_shaded_points(PointRecord *start_node, ObjectPosition *start_coords)
{
    GameWork *state_page;
    SpriteQuadScratch *scratch;
    GpuContext *render_state;
    GpuContext *final_state;
    void *packet_end;
    PointPacket *packet;
    PointRecord *node;
    ObjectPosition *coords;
    ObjectNodeHeader *prev_entry;
    u32 depth_index;
    u16 coord_x;

    node = start_node;
    coords = start_coords;
    state_page = &g_game_work;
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
                texture_depth = 0;
            } else {
                texture_depth = 0;
            }
            blend_mode = BLEND_RATE_ADD;
            packet->color.c.b = color_or_tpage >> 8;
            setlen(packet, GPU_TILE_1_LENGTH);
            opcode = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            page_x = texture_depth;
            packet->color.c.code = opcode;


            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            color_or_tpage = GetTPage(texture_depth, blend_mode, page_x, texture_depth);
            SetDrawMode(mode_packet, 0, 0, color_or_tpage, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], mode_packet);
        }

        prev_entry = NODE_HEADER(node)->chain_next;
        node = NODE_BODY(prev_entry);
        if (prev_entry == 0) {
            break;
        }
        coords = prev_entry->position;
    }

    final_state = state_page->draw_buffer;
    packet_end = scratch->packet_cursor;
    final_state->packetCursor = packet_end;
    return 0;
}


/* Lets the point sink while it is above the ground, dims it and removes it when its brightness runs out. */
void advance_jittered_effect_toward_terrain(PointRecord *object_data, ObjectPosition *position)
{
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

    object_data->brightness -= 8;
    if (object_data->brightness <= 0) {
        NODE_MARK_REMOVE(object_data);
    }
}





/* Creates an object at a randomized offset from the source and initializes its fields. */
void create_jittered_terrain_seeking_point(
    ObjectNodeHeader *source,
    s16 field_34,
    s32 field_28,
    s16 field_52,
    s16 offset_x,
    s16 offset_y,
    s16 offset_z)
{
    u32 color = field_28;
    ObjectNodeHeader *object_cursor;
    PointRecord *fields;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 bias_x;
    s16 bias_y;
    s16 bias_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    void *init_data;
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    object_cursor = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source->next);
    if (object_cursor != NULL) {
        object_cursor->update_callback = advance_jittered_effect_toward_terrain;
        jitter_x = rand() & 0x1F;
        position_x = source->position->x.w.i;
        dest_x = object_cursor->position;
        position_x += jitter_x;
        bias_x = offset_x - 0x10;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = source->position->y.w.i;
        dest_y = object_cursor->position;
        position_y += jitter_y;
        bias_y = offset_y - 0x10;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        init_data = project_linked_shaded_points;
        jitter_z &= 0x1F;
        position_z = source->position->z.w.i;
        fields = NODE_BODY(object_cursor);
        dest_z = object_cursor->position;
        position_z += jitter_z;
        bias_z = offset_z - 0x10;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        fields->direction = field_34;
        fields->brightness = field_52;
        register_node(object_cursor, init_data);
        fields->color = color;
    }
}


/* Advance position and object state, then flag completion on timeout or object status. */
void move_and_grow_timed_sprite(GrowingTimedSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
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
void tick_route_effect_countdown(ChasingStarEffectBody *body)
{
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
void advance_damped_ground_sliding_sprite(SlidingGroundSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 x;
    u16 y;
    s32 current_z;
    s32 collision_z;

    position->x.v += body->velocity_x;
    body->velocity_x += body->accel_x;
    x = position->x.w.i;
    y = position->y.w.i;
    if (is_position_blocked_or_without_floor(x, y,
                       (collision_z = position->z.w.i, linked_point_effect_updated[0] = 1, collision_z)) != 0) {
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
        position->z.w.i = (sample_terrain_surface_height(x, y, position->z.w.i - 4) - 0x11);
        position->z.w.frac = 0;
        if (body->hit_ground == 0) {
            body->hit_ground = 1;
            body->velocity_x = (((rand() & 0x7F) << 0xB) + (-0x20000)) * 3;
            body->velocity_y = (((rand() & 0x7F) << 0xB) + (-0x20000)) * 3;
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



/* Per-frame chasing-star step: drift toward the player, steer around the map and spawn the two trailing sprites. */
void update_chasing_star_and_try_confusion(ChasingStarMotionBody *star_body, ObjectPosition *pos, SpriteFrameState *gfx)
{
    ObjectPosition *star;
    ActorRecord *caster;
    ObjectNodeHeader *obj;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    s32 loop_count;
    /* The parent header for the point emitter, then the growing sprite body. */
    void *node_or_body;
    ChasingStarEffectBody *countdown;

    linked_point_effect_updated[0] = 1;
    caster = star_body->caster;
    if (star_body->phase == 0) {
        s32 rv;

        loop_count = 0;
        spawn_jittered_star_point:
        rv = rand();
        node_or_body = NODE_HEADER(star_body);
        create_jittered_terrain_seeking_point(node_or_body, star_body->direction, 0xC0C0C0, (rv & 0xFF) | 0x80, 0,
            0, 0);
        loop_count++;
        if (loop_count < 4) goto spawn_jittered_star_point;
        if (is_over_floor_gap_without_target(pos->x.w.i, pos->y.w.i, pos->z.w.i, star_body->target) != 0) {
            star_body->spell_state->child_finished = 1;
            NODE_MARK_REMOVE(star_body);
            return;
        }
        if (star_body->has_target != 0) {
            s32 d_3;
            s32 aw_2;
            s32 d_4;
            s32 aw_5;
            s32 d_5;
            s32 aw_6;
            s32 d_6;
            s16 a2v;
            s16 a1v;
            star = NODE_HEADER(star_body->target)->position;
            if (pos->z.v < star->z.v - 0x800000) {
                star_body->velocity_z /= 2;
            }
            d_3 = pos->x.w.i - star->x.w.i;
            if (abs(d_3) < 8) {
                if (abs(star_body->velocity_x) > 0x40000) {
                    star_body->velocity_x /= 2;
                }
            } else if (star_body->velocity_x == 0) {
                star_body->velocity_x = d_3 > 0 ? -0x200000 : 0x200000;
            }
            d_4 = pos->y.w.i - star->y.w.i;
            if (abs(d_4) < 8) {
                if (abs(star_body->velocity_y) > 0x40000) {
                    star_body->velocity_y /= 2;
                }
            } else if (star_body->velocity_y == 0) {
                star_body->velocity_y = d_4 > 0 ? -0x200000 : 0x200000;
            }
            a2v = pos->x.w.i;
            d_5 = pos->x.w.i;
            a1v = star->x.w.i;
            d_5 -= star->x.w.i;
            aw_5 = (d_5 >= 0) ? d_5 : (0 - d_5);
            if (aw_5 >= 0xC1) {
                pos->x.v += star_body->velocity_x;
            } else if (aw_5 >= 4) {
                pos->x.v += (star_body->velocity_x * aw_5) / 192;
            } else if (star_body->target_tile_x != star_body->caster_tile_x) {
                star_body->phase = 1;
                star_body->counter = 0;
            }
            if (star_body->target_tile_x != star_body->caster_tile_x) {
                s32 v = star_body->velocity_x;
                if (v > 0) {
                    if (a1v <= a2v) {
                        star_body->phase = 1;
                        star_body->counter = 0;
                    }
                } else if (v < 0) {
                    if (a2v <= a1v) {
                        star_body->phase = 1;
                        star_body->counter = 0;
                    }
                }
            }
            a2v = pos->y.w.i;
            d_6 = pos->y.w.i;
            a1v = star->y.w.i;
            d_6 -= star->y.w.i;
            aw_6 = (d_6 >= 0) ? d_6 : (0 - d_6);
            if (aw_6 >= 0xC1) {
                pos->y.v += star_body->velocity_y;
            } else if (aw_6 >= 4) {
                pos->y.v += (star_body->velocity_y * aw_6) / 192;
            } else if (star_body->target_tile_y != star_body->caster_tile_y) {
                star_body->phase = 1;
                star_body->counter = 0;
            }
            if (star_body->target_tile_y != star_body->caster_tile_y) {
                s32 v = star_body->velocity_y;
                if (v > 0) {
                    if (a1v <= a2v) {
                        star_body->phase = 1;
                        star_body->counter = 0;
                    }
                } else if (v < 0) {
                    if (a2v <= a1v) {
                        star_body->phase = 1;
                        star_body->counter = 0;
                    }
                }
            }
            if (star_body->velocity_x != 0) {
                a2v = pos->x.w.i;
                a1v = star->x.w.i;
            } else {
                a2v = pos->y.w.i;
                a1v = star->y.w.i;
            }
            aw_2 = abs(a2v - a1v);
            if (aw_2 >= 0xC1) {
                pos->z.v += star_body->velocity_z;
            } else if (aw_2 >= 4) {
                pos->z.v += (star_body->velocity_z * aw_2) / 192;
            }
        } else {
            star_body->steps_left--;
            pos->x.v += star_body->velocity_x;
            pos->y.v += star_body->velocity_y;
            pos->z.v += star_body->velocity_z;
            if (star_body->steps_left <= 0) {
                star_body->spell_state->child_finished = 1;
                NODE_MARK_REMOVE(star_body);
                return;
            }
        }
    }
    if (star_body->phase == 1) {
        if (star_body->counter == 0) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            drain_audio_commands_and_service_channels();
        }
        star_body->counter++;
        if (star_body->counter >= 0xF) {
            star_body->counter = 0;
            star_body->phase++;
        }
    }
    if (star_body->phase == 2) {
        SlidingGroundSpriteBody *child;

        star_body->counter++;
        gfx->scale_x -= 0x32;
        gfx->scale_y -= 0x32;
        obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child = NODE_BODY(obj);
        if (obj != 0) {
            child->ticks_left = 0x34;
            obj->update_callback = advance_damped_ground_sliding_sprite;
            register_node(obj, project_sprite_chain);
            sprite = obj->sprite;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->flags |= SPRITE_FLIP_Y;
            motion = obj->position;
            motion->x.w.i = pos->x.w.i + ((rand() & 0x1F) - 0x10);
            motion->y.w.i = pos->y.w.i + ((rand() & 0x1F) - 0x10);
            motion->z.w.i = pos->z.w.i;
            child->velocity_z = rand() + 0x30000;
            child->accel_z = 0x6000;
            sprite = obj->sprite;
            sprite->scale_y = sprite->scale_x = ONE / 2;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->clut = CLUT_ID(240, 503);
            sprite->flags |= SPRITE_OWN_CLUT;
            select_record_entry_and_value(sprite, effect_sprite_sources, 0);
        }
        if ((star_body->counter & 3) == 1) {
            GrowingTimedSpriteBody *growing;

            obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);

            node_or_body = NODE_BODY(obj);
            growing = node_or_body;
            if (obj != 0) {
                growing->remaining = 0x14;
                obj->update_callback = move_and_grow_timed_sprite;
                register_node(obj, project_sprite_chain);
                sprite = obj->sprite;
                sprite->tpage_abr = 0;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                motion = obj->position;
                star = NODE_HEADER(star_body->target)->position;
                motion->x.w.i = star->x.w.i + ((rand() & 0x1F) - 0x10);
                motion->y.w.i = star->y.w.i + ((rand() & 0x1F) - 0x10);
                motion->z.w.i = star->z.w.i - (u8)((rand() & 0x3F) + 0x20);
                sprite = obj->sprite;
                sprite->scale_y = sprite->scale_x = ONE / 2;
                growing->velocity_z = rand() - 0x20000;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                sprite->clut = CLUT_ID(0, 503);
                sprite->flags |= SPRITE_OWN_CLUT;
                select_record_entry_and_value(sprite, directional_sprite_entries, 0);
            }
        }
        if (star_body->counter >= 0x29) {
            star_body->counter = 0;
            star_body->phase++;
            if (try_reflect_spell_with_mirror(caster->creature.target, ACTOR_ELEMENT_WATER, caster) == 0) {
                s16 random_bonus = (generate_random_value() & 3) + 2;
                s32 value = (star_body->spell_variant >> 2) + random_bonus;

                try_apply_confusion_status(star_body->target, current_spell_effect_variant == 0xFF ? 0xFF : 0x10,
                    value);
            }
        }
    }
    if (star_body->phase == 3) {
        star_body->counter++;
        gfx->scale_x -= 0x32;
        gfx->scale_y -= 0x32;
        if (star_body->counter >= 0x15) {
            star_body->spell_state->child_finished = 1;
            NODE_MARK_REMOVE(star_body);
            return;
        }
    }
    obj = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (obj != 0) {
        countdown = NODE_BODY(obj);
        countdown->remaining = 1;
        obj->update_callback = tick_route_effect_countdown;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        motion = obj->position;
        motion->x.w.i = pos->x.w.i;
        motion->y.w.i = pos->y.w.i;
        motion->z.w.i = pos->z.w.i;
        sprite = obj->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->depth_bias = -1;
        sprite->color.c.r = gfx->color.c.r;
        sprite->color.c.g = gfx->color.c.g;
        sprite->color.c.b = gfx->color.c.b;
        sprite->angle_z = rand() & ANGLE_MASK;
        countdown->part = chasing_star_first_trail_sprite_command;
        sprite->source = &countdown->part;
    }
    obj = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (obj != 0) {
        countdown = NODE_BODY(obj);
        countdown->remaining = 1;
        obj->update_callback = tick_route_effect_countdown;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        motion = obj->position;
        motion->x.w.i = pos->x.w.i;
        motion->y.w.i = pos->y.w.i;
        motion->z.w.i = pos->z.w.i;
        sprite = obj->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->depth_bias = -2;
        sprite->color.c.r = gfx->color.c.r;
        sprite->color.c.g = gfx->color.c.g;
        sprite->color.c.b = gfx->color.c.b;
        sprite->angle_z = rand() & ANGLE_MASK;
        countdown->part = chasing_star_second_sparkle_sprite_commands;
        sprite->source = &countdown->part;
    }
    gfx->angle_z = rand() & ANGLE_MASK;
}


/* spell.phase of the spell with the chasing star. */
enum ChasingStarSpellPhase {
    CHASING_STAR_BEGIN = 0,
    CHASING_STAR_AT_CASTER = 1, /* stay at the caster until it lets the spell go */
    CHASING_STAR_LAUNCH = 2, /* create the star */
    CHASING_STAR_FOLLOW = 3, /* follow the star */
    CHASING_STAR_FINISH = 4, /* wait until no part was updated, then remove */
};

/* Spawns and follows an entity effect, then completes its delayed cleanup. */
void update_leblind_spell(ChasingStarSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    SVECTOR delta;
    SpriteDirectionSteps offsets;
    ActorRecord *entity;
    ObjectNodeHeader *header;
    ObjectPosition *source;
    ObjectNodeHeader *spawn;
    u16 next_state;
    u16 source_z;
    u32 flags;
    u32 variant_bits;
    s32 advance;
    s32 state_index;
    ObjectPosition *spawn_position;

    entity = body->spell.caster;
    offsets = sprite_route_direction_offsets;
    state_index = body->spell.phase;
    header = NODE_HEADER(entity);
    source = header->position;
    switch (state_index) {
    case CHASING_STAR_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, directional_sprite_entries, 0);
        flags = (u16)entity->creature.facing;
        linked_point_effect_updated[0] = 1;
        next_state = body->spell.phase;
        variant_bits = FACING_DIRECTION(flags);
        next_state++;
        body->direction = variant_bits;
        body->spell.phase = next_state;

    /* fallthrough */
    case CHASING_STAR_AT_CASTER:
        if (get_sprite_attachment_vector(header->sprite->source, header->sprite, &delta, 0) == 0) {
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

        advance = *body->spell.context & ACTION_SPELL_RELEASED;
        if (advance != 0) {
            body->cleanup_ticks = 0;
            body->spell.phase++;
        }
        break;

    case CHASING_STAR_LAUNCH:
    {
        SpriteFrameState *room;
        ChasingStarMotionBody *data;
        s32 offset_x;
        s32 offset_y;
        s16 steps;
        ObjectPosition *path_position;

        spawn = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (spawn != 0) {
            offset_x = offsets.entries[body->direction].x;
            offset_x <<= 16;
            data = NODE_BODY(spawn);
            data->velocity_x = offset_x;
            offset_y = offsets.entries[body->direction].y;
            data->caster = entity;
            data->velocity_y = offset_y << 16;
            data->target = entity->creature.target;
            data->spell_state = body;
            data->spell_variant = body->spell.variant;
            data->direction = body->direction;

            room = NODE_HEADER(entity)->sprite;
            body->next_tile_x = room->tile_x + dir_step_x[body->direction];
            body->next_tile_y = room->tile_y + dir_step_y[body->direction];

            if (entity->creature.target != 0) {
                s32 target_coord;
                s32 tile_delta;
                data->target_tile_x = entity->creature.target_tile_x;
                data->target_tile_y = entity->creature.target_tile_y;
                data->caster_tile_x = room->tile_x;
                data->caster_tile_y = room->tile_y;
                data->has_target = 1;

                tile_delta = entity->creature.target_tile_x;
                target_coord = room->tile_x;
                if (tile_delta != target_coord) {
                    tile_delta -= target_coord;
                } else {
                    tile_delta = entity->creature.target_tile_y;
                    target_coord = room->tile_y;
                    tile_delta -= target_coord;
                }
                if (tile_delta < 0) {
                    data->counter = -tile_delta * 2;
                } else {
                    data->counter = tile_delta * 2;
                }

                path_position = NODE_HEADER(entity->creature.target)->position;
                steps = data->counter;
                if (steps != 0) {
                    data->velocity_z =
                        (path_position->z.v - position->z.v + (s32)0xFF800000) /
                        (steps - 1);
                }
            } else {
                data->counter = 0x20;
                data->steps_left = 0x20;
                data->has_target = 0;
            }

            body->child_finished = 0;
            spawn->update_callback = update_chasing_star_and_try_confusion;
            register_node(spawn, project_sprite_chain);
            sprite = spawn->sprite;
            sprite->tpage_abr = 0;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spawn_position = spawn->position;
            spawn_position->x.v = position->x.v;
            spawn_position->y.v = position->y.v;
            spawn_position->z.v = position->z.v;
            sprite = spawn->sprite;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = ONE;
            data->sprite_template = chasing_star_sprite_commands_template;
            sprite->source = &data->sprite_template;
            body->star = spawn;
            body->star_position = spawn_position;
            body->follow_marker = 99;
        }
        body->spell.phase++;
        break;
    }

    case CHASING_STAR_FOLLOW:
        if (body->follow_marker == 99) {
            spawn = body->star;
            spawn_position = body->star_position;
            if (spawn->flags & NODE_REMOVE) {
                body->follow_marker = 0;
            } else {
                position->x.v = spawn_position->x.v;
                position->y.v = spawn_position->y.v;
                position->z.v = spawn_position->z.v;
            }
        }
        advance = body->child_finished;

        if (advance != 0) {
            body->cleanup_ticks = 0;
            body->spell.phase++;
        }
        break;

    case CHASING_STAR_FINISH:
    {
        s32 pending;
        s32 ticks;

        ticks = body->cleanup_ticks;
        body->cleanup_ticks = ticks + 1;
        if ((s16)(ticks + 1) >= 11) {
            pending = linked_point_effect_updated[0];
            body->cleanup_ticks = ticks;
            if (pending == 0) {
                g_dungeon_status.active_actor = 0;
                NODE_MARK_REMOVE(body);
            } else {
                linked_point_effect_updated[0] = 0;
            }
        }
        break;
    }

    }
}
