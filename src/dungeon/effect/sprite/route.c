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

void (*const dungeon_18ee800_entry)(B32_818CFB74_State *, ObjectPosition *, SpriteFrameState *) = follow_entity_effect_and_cleanup;
const B32_818CFB74_PackedOffsets sprite_route_direction_offsets = {{{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,65504},{0,65504},{32,65504}}};
#include "shared/gpu_packets.h"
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
#include "common.h"
#include "shared/game_work.h"

   /* Project linked nodes and enqueue shaded point primitives with their draw modes. */
s32 project_linked_shaded_points(JitteredTerrainSeekingPointBody *start_node, ObjectPosition *start_coords)
{
    GameWork *state_page;
    LinkedPointScratch *scratch;
    GpuContext *render_state;
    GpuContext *final_state;
    PointPacket *packet_end;
    PointPacket *packet;
    JitteredTerrainSeekingPointBody *node;
    ObjectPosition *coords;
    ObjectNodeHeader *prev_entry;
    u32 depth_index;
    u16 coord_x;

    node = start_node;
    coords = start_coords;
    state_page = &g_game_work;
    render_state = g_game_work.draw_buffer;
    scratch = (LinkedPointScratch *)0x1F800000;

    scratch->cursor = render_state->packetCursor;
    scratch->ot = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];

    for (;;) {
        coord_x = coords->x.w.i;
        packet = scratch->cursor;
        scratch->x = coord_x;
        scratch->y = coords->y.w.i;
        scratch->z = coords->z.w.i;
        scratch->cursor = packet + 1;

        depth_index = RotTransPers(scratch, &packet->data, &scratch->xy,
                             &scratch->depth);
        scratch->index = depth_index;

        if (depth_index < 0x1E0) {
            s32 color_or_tpage;
            s32 texture_depth;
            s32 blend_mode;
            u32 page_x;
            s32 opcode;
            PointPacket *mode_packet;

            *(u32 *)&packet->r = node->color;
            color_or_tpage = packet->r * node->brightness;
            if (color_or_tpage < 0) {
                color_or_tpage += 0xFF;
            }
            packet->r = color_or_tpage >> 8;

            color_or_tpage = packet->g * node->brightness;
            if (color_or_tpage < 0) {
                color_or_tpage += 0xFF;
            }
            packet->g = color_or_tpage >> 8;

            color_or_tpage = packet->b * node->brightness;
            if (color_or_tpage < 0) {
                color_or_tpage += 0xFF;
                texture_depth = 0;
            } else {
                texture_depth = 0;
            }
            blend_mode = 1;
            packet->b = color_or_tpage >> 8;
            ((u8 *)&packet->tag)[3] = 2;
            opcode = 0x6A;
            page_x = texture_depth;
            packet->code = opcode;

            ((GpuLinkTag *)packet)->addr =
                ((GpuLinkTag *)((u8 *)(scratch->ot) + (scratch->index * 4)))->addr;
            {
                u32 *ot_entry;
                u32 ot_tag;
                u32 packet_addr;

                ot_entry = (u32 *)(scratch->index << 2);
                ot_entry = (u32 *)((u32)ot_entry +
                                (u32)scratch->ot);
                ot_tag = *ot_entry;
                *ot_entry = ((u32)((ot_tag & 0xFF000000) | ((u32)((u32)packet & 0x00FFFFFF))));
            }

            mode_packet = scratch->cursor;
            scratch->cursor = mode_packet + 1;
            color_or_tpage = GetTPage(texture_depth, blend_mode, page_x, texture_depth);
            SetDrawMode(mode_packet, 0, 0, (u16)color_or_tpage, 0);

            ((GpuLinkTag *)mode_packet)->addr =
                ((GpuLinkTag *)((u8 *)(scratch->ot) + (scratch->index * 4)))->addr;
            mode_packet = (PointPacket *)((u32)mode_packet & 0x00FFFFFF);
            (*(u32 *)((u8 *)(scratch->ot) + (scratch->index * 4))) =
                ((*(u32 *)((u8 *)(scratch->ot) + (scratch->index * 4))) & 0xFF000000) |
                (u32)mode_packet;
        }

        prev_entry = NODE_HEADER(node)->chain_next;
        node = NODE_BODY(prev_entry);
        if (prev_entry == 0) {
            break;
        }
        coords = prev_entry->position;
    }

    final_state = state_page->draw_buffer;
    packet_end = scratch->cursor;
    final_state->packetCursor = packet_end;
    return 0;
}
#include "shared/object_flags.h"


/* Raises the source toward its height limit and flags the object when its counter expires. */
void advance_jittered_effect_toward_terrain(JitteredTerrainSeekingPointBody *object_data, ObjectPosition *source_data)
{
    JitteredTerrainSeekingPointBody *object = object_data;
    ObjectPosition *source = source_data;
    u16 x;
    u16 y;
    u16 z;
    u16 probe_z;
    s32 height_limit;
    s32 random_value;

    z = source->z.w.i;
    x = source->x.w.i;
    y = source->y.w.i;
    probe_z = z + 2;
    linked_point_effect_updated[0] = 1;
    height_limit = sample_terrain_surface_height(x, y, (s16)probe_z);
    if (source->z.w.i < height_limit) {
        random_value = rand();
        source->z.v += 0x20000 + (random_value & 0xFFF);
    }

    object->brightness -= 8;
    if (object->brightness <= 0) {
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

#ifndef NULL
#define NULL 0
#endif

   /* held_arg0 in func_80024358 */

   /* dest1 in func_80024358 */

   /* dest2 in func_80024358 */

   /* call_obj in func_80024358 */

   /* dest3 in func_80024358 */




/* Creates an object at a randomized offset from the source and initializes its fields. */
void create_jittered_terrain_seeking_point(
    void *source,
    s16 field_34,
    s32 field_28,
    s16 field_52,
    s16 offset_x,
    s16 offset_y,
    s16 offset_z)
{
    ObjectNodeHeader *source_obj = source;
    u32 saved_field_28 = field_28;
    s16 saved_field_52 = field_52;
    ObjectNodeHeader *object_cursor;
    JitteredTerrainSeekingPointBody *fields;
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

    object_cursor = allocate_list_node(0x211, (ObjectNodeHeader **)source_obj);
    if (object_cursor != NULL) {
        object_cursor->update_callback = advance_jittered_effect_toward_terrain;
        jitter_x = rand() & 0x1F;
        position_x = source_obj->position->x.w.i;
        dest_x = object_cursor->position;
        position_x += jitter_x;
        bias_x = offset_x - 0x10;
        position_x += bias_x;
        dest_x->x.w.i = (s16)position_x;

        jitter_y = rand() & 0x1F;
        position_y = source_obj->position->y.w.i;
        dest_y = object_cursor->position;
        position_y += jitter_y;
        bias_y = offset_y - 0x10;
        position_y += bias_y;
        dest_y->y.w.i = (s16)position_y;

        jitter_z = rand();
        init_data = project_linked_shaded_points;
        jitter_z &= 0x1F;
        position_z = source_obj->position->z.w.i;
        fields = NODE_BODY(object_cursor);
        dest_z = object_cursor->position;
        position_z += jitter_z;
        bias_z = offset_z - 0x10;
        position_z += bias_z;
        dest_z->z.w.i = (s16)position_z;
        fields->unk_14 = field_34;
        fields->brightness = saved_field_52;
        register_node(object_cursor, init_data);
        fields->color = saved_field_28;
    }
}


/* Advance position and object state, then flag completion on timeout or object status. */
void move_and_grow_timed_sprite(GrowingTimedSpriteBody *state, ObjectPosition *position, SpriteFrameState *object)
{
    s32 position_z;
    s32 step_z;
    u16 ticks_left;

    position->x.v += state->velocity_x;
    position->y.v += state->velocity_y;
    position_z = position->z.v;
    step_z = state->velocity_z;
    linked_point_effect_updated[0] = 1;
    position->z.v = position_z + step_z;
    advance_sprite_animation_and_textures(object);

    object->scale_x += 0x80;
    object->scale_y += 0x80;

    ticks_left = state->remaining - 1;
    state->remaining = ticks_left;
    if ((s16)ticks_left <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

    if (object->flags & 0x8000) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Decrement the record counter and set completion flags when it reaches zero. */
void tick_route_effect_countdown(ChasingStarEffectBody *record)
{
    u16 counter;

    counter = record->remaining;
    linked_point_effect_updated[0] = 1;
    counter--;
    record->remaining = counter;
    if ((counter << 16) <= 0) {
        NODE_HEADER(record)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_height_query.h"



   /* the 0x2 bytes before arg0 in func_800245C8, addressed as arg0[-1] */




/* Updates effect motion, collisions, animation, scale, and expiration. */
void advance_damped_ground_sliding_sprite(SlidingGroundSpriteBody *state, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 x;
    u16 y;
    s32 current_z;
    u16 frame_count;
    u16 scale_x;
    u16 scale_y;
    u16 life_left;
    s32 collision_z;

    position->x.v += state->velocity_x;
    state->velocity_x += state->accel_x;
    x = position->x.w.i;
    y = position->y.w.i;
    if ((check_left_tile_and_center_height(x, y,
                       (collision_z = position->z.w.i, linked_point_effect_updated[0] = 1, collision_z)) << 0x10) != 0) {
        position->x.v -= state->velocity_x;
        state->velocity_x = 0;
        state->accel_x = 0;
    }
    position->y.v += state->velocity_y;
    state->velocity_y += state->accel_y;
    x = position->x.w.i;
    y = position->y.w.i;
    if ((check_left_tile_and_center_height(x, y, position->z.w.i) << 0x10) != 0) {
        position->y.v -= state->velocity_y;
        state->velocity_y = 0;
        state->accel_y = 0;
    }
    position->z.v += state->velocity_z;
    {
        s32 accel_z = state->accel_z;
        state->velocity_z += accel_z;
    }
    state->velocity_x = (s32) ((state->velocity_x * 0x60) / 100);
    state->velocity_y = (s32) ((state->velocity_y * 0x60) / 100);
    current_z = position->z.w.i;
    x = position->x.w.i;
    y = position->y.w.i;
    if ((sample_terrain_surface_height(x, y, position->z.w.i - 4) - 0x10) < current_z) {
        state->velocity_z = 0;
        x = position->x.w.i;
        y = position->y.w.i;
        position->z.w.i = (sample_terrain_surface_height(x, y, position->z.w.i - 4) - 0x11);
        position->z.w.frac = 0;
        if (state->hit_ground == 0) {
            state->hit_ground = 1;
            state->velocity_x = (s32) ((((rand() & 0x7F) << 0xB) + 0xFFFE0000) * 3);
            state->velocity_y = (s32) ((((rand() & 0x7F) << 0xB) + 0xFFFE0000) * 3);
        }
    }
    frame_count = state->frame_count + 1;
    state->frame_count = frame_count;
    if (!(frame_count & 3)) {
        advance_sprite_animation_and_textures(sprite);
    }
    scale_x = sprite->scale_x + 0x64;
    sprite->scale_x = scale_x;
    if ((u32) (scale_x & 0xFFFF) >= 0x1001U) {
        sprite->scale_x = 0x1000U;
    }
    scale_y = sprite->scale_y + 0x64;
    sprite->scale_y = scale_y;
    if ((u32) (scale_y & 0xFFFF) >= 0x1001U) {
        sprite->scale_y = 0x1000U;
    }
    life_left = state->ticks_left - 1;
    state->ticks_left = life_left;
    if ((life_left << 0x10) <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    if (sprite->flags & 0x8000) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"

   /* entity in update_chasing_star_effect */

   /* pos in update_chasing_star_effect */

   /* star in update_chasing_star_effect */

   /* gfx in update_chasing_star_effect */

   /* a local view in update_chasing_star_effect */

   /* obj in update_chasing_star_effect */

   /* p in update_chasing_star_effect */

   /* env in update_chasing_star_effect */

extern B32_818CF0E8_Vec12 chasing_star_first_trail_sprite_command;
extern B32_818CF0E8_Vec12 chasing_star_second_sparkle_sprite_commands;
#include "dungeon/effect/sprite/directional_entries.h"

/* Per-frame chasing-star step: drift toward the player, steer around the map and spawn the two trailing sprites. */
void update_chasing_star_effect(ChasingStarMotionBody *star_body, ObjectPosition *pos, SpriteFrameState *gfx)
{
    ObjectPosition *star;
    B32_818CF0E8_S_818CF0E8_7 *env;
    ObjectNodeHeader *obj;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    s32 loop_count;
    s32 dv;
    s32 av;
    u16 flags;
    s16 cnt;
    s32 r;
    s32 b;
    u8 *src;
    void *w1;
    u32 hi;
    ChasingStarEffectBody *countdown;

    linked_point_effect_updated[0] = 1;
    env = star_body->caster;
    if (star_body->phase == 0) {
        loop_count = 0;
        loop_0: {
            s32 a3v;
            s32 rv;
            rv = rand();
            w1 = NODE_HEADER(star_body);
            src = (u8 *)(0xC0C0C0);
            a3v = (rv & 0xFF) | 0x80;
            create_jittered_terrain_seeking_point(w1, star_body->direction, (s32)src, a3v, 0, 0, 0);
            loop_count += 1;
        } if (loop_count < 4) goto loop_0;
        if ((check_adjacent_tile_height_clearance(pos->x.w.i, pos->y.w.i,
                           pos->z.w.i, star_body->target) << 0x10) != 0) {
            star_body->spell_state->advance86 = 1;
            NODE_HEADER(star_body)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        if (star_body->has_target != 0) {
            u16 a2v;
            u16 a1v;
            star = NODE_HEADER(star_body->target)->position;
            if (pos->z.v < star->z.v + (s32)0xFF800000) {
                star_body->velocity_z /= 2;
            }
            {
            s32 d;
            s32 aw;
            d = pos->x.w.i;
            d -= star->x.w.i;
            aw = d;
            aw = abs(aw);
            if (aw < 8) {
                s32 a;
                s32 lim;
                s32 x_speed;
                lim = 0x40000;
                x_speed = star_body->velocity_x;
                a = x_speed;
                a = abs(a);
                if (a > lim) {
                    star_body->velocity_x = x_speed / 2;
                }
            } else if (star_body->velocity_x == 0) {
                s32 nv = -0x200000;
                if (d <= 0) {
                    nv = 0x200000;
                }
                star_body->velocity_x = nv;
            }
            }
            {
            s32 d;
            s32 aw;
            d = pos->y.w.i;
            d -= star->y.w.i;
            aw = (d >= 0) ? d : (0 - d);
            if (aw < 8) {
                s32 v;
                s32 a;
                s32 lim;
                lim = 0x40000;
                v = star_body->velocity_y;
                a = v;
                a = abs(a);
                if (a > lim) {
                    star_body->velocity_y = v / 2;
                }
            } else if (star_body->velocity_y == 0) {
                s32 nv = -0x200000;
                if (d <= 0) {
                    nv = 0x200000;
                }
                star_body->velocity_y = nv;
            }
            }
            {
                s32 aw;
                s32 d;
                s32 st;
                a2v = pos->x.w.i;
                d = pos->x.w.i;
                a1v = star->x.w.i;
                st = star->x.w.i;
                d -= st;
                aw = (d >= 0) ? d : (0 - d);
                if (aw >= 0xC1) {
                    pos->x.v += star_body->velocity_x;
                } else if (aw >= 4) {
                    pos->x.v += (star_body->velocity_x * aw) / 192;
                } else if (star_body->target_tile_x != star_body->caster_tile_x) {
                    s32 one;
                    one = 1;
                    star_body->phase = one;
                    star_body->counter = 0;
                }
                if (star_body->target_tile_x != star_body->caster_tile_x) {
                    s32 v = star_body->velocity_x;
                    if (v > 0) {
                        if ((s32)(a1v << 0x10) <= (s32)(a2v << 0x10)) {
                            star_body->phase = 1;
                            star_body->counter = 0;
                        }
                    } else if (v < 0) {
                        if ((s32)(a2v << 0x10) <= (s32)(a1v << 0x10)) {
                            star_body->phase = 1;
                            star_body->counter = 0;
                        }
                    }
                }
            }
            {
                s32 aw;
                s32 d;
                s32 st;
                a2v = pos->y.w.i;
                d = pos->y.w.i;
                a1v = star->y.w.i;
                st = star->y.w.i;
                d -= st;
                aw = (d >= 0) ? d : (0 - d);
                if (aw >= 0xC1) {
                    pos->y.v += star_body->velocity_y;
                } else if (aw >= 4) {
                    pos->y.v += (star_body->velocity_y * aw) / 192;
                } else if (star_body->target_tile_y != star_body->caster_tile_y) {
                    s32 one;
                    one = 1;
                    star_body->phase = one;
                    star_body->counter = 0;
                }
                if (star_body->target_tile_y != star_body->caster_tile_y) {
                    s32 v = star_body->velocity_y;
                    if (v > 0) {
                        if ((s32)(a1v << 0x10) <= (s32)(a2v << 0x10)) {
                            star_body->phase = 1;
                            star_body->counter = 0;
                        }
                    } else if (v < 0) {
                        if ((s32)(a2v << 0x10) <= (s32)(a1v << 0x10)) {
                            star_body->phase = 1;
                            star_body->counter = 0;
                        }
                    }
                }
            }
            {
                s32 aw;
                s32 d;
                s32 st;
                if (star_body->velocity_x != 0) {
                    a2v = pos->x.w.i;
                    a1v = star->x.w.i;
                } else {
                    a2v = pos->y.w.i;
                    a1v = star->y.w.i;
                }
                d = (s16)a2v;
                st = (s16)a1v;
                d -= st;
                aw = abs(d);
                if (aw >= 0xC1) {
                    pos->z.v += star_body->velocity_z;
                } else if (aw >= 4) {
                    pos->z.v += (star_body->velocity_z * aw) / 192;
                }
            }
        } else {
            star_body->steps_left = star_body->steps_left - 1;
            pos->x.v += star_body->velocity_x;
            pos->y.v += star_body->velocity_y;
            pos->z.v += star_body->velocity_z;
            if (star_body->steps_left <= 0) {
                star_body->spell_state->advance86 = 1;
                NODE_HEADER(star_body)->flags |= 0x8000;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                return;
            }
        }
    }
    if (star_body->phase == 1) {
        if (star_body->counter == 0) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            drain_audio_commands_and_service_channels();
        }
        cnt = star_body->counter + 1;
        star_body->counter = cnt;
        if (cnt >= 0xF) {
            star_body->counter = 0;
            star_body->phase++;
        }
    }
    if (star_body->phase == 2) {
        star_body->counter++;
        gfx->scale_x -= 0x32;
        gfx->scale_y -= 0x32;
        obj = allocate_flagged_object_node(0x212);
        {
            SlidingGroundSpriteBody *child = NODE_BODY(obj);
            if (obj != 0) {
            child->ticks_left = 0x34;
            obj->update_callback = advance_damped_ground_sliding_sprite;
            register_node(obj, project_sprite_chain);
            sprite = obj->sprite;
            sprite->flags |= 0xC;
            sprite->tpage_abr = 0x60;
            sprite->flags |= 2;
            motion = obj->position;
            {
                s32 r2;
                s32 b2;
                r2 = rand() & 0x1F;
                b2 = (u16)pos->x.w.i - 0x10;
                b2 += r2;
                motion->x.w.i = b2;
            }
            {
                s32 r2;
                s32 b2;
                r2 = rand() & 0x1F;
                b2 = (u16)pos->y.w.i - 0x10;
                b2 += r2;
                motion->y.w.i = b2;
            }
            motion->z.w.i = pos->z.w.i;
            child->velocity_z = rand() + 0x30000;
            child->accel_z = 0x6000;
            sprite = obj->sprite;
            sprite->scale_x = 0x800;
            sprite->scale_y = 0x800;
            sprite->color.c.b = 0x80;
            sprite->color.c.g = 0x80;
            sprite->color.c.r = 0x80;
            flags = sprite->flags | 0x100;
            sprite->clut = 0x7DCF;
            sprite->flags = flags;
            select_record_entry_and_value(sprite, effect_sprite_sources, 0);
            }
        }
        if ((star_body->counter & 3) == 1) {
            obj = allocate_flagged_object_node(0x212);
            {
            w1 = (NODE_BODY(obj));
            if (obj != 0) {
                ((GrowingTimedSpriteBody *)w1)->remaining = 0x14;
                obj->update_callback = move_and_grow_timed_sprite;
                register_node(obj, project_sprite_chain);
                sprite = obj->sprite;
                flags = sprite->flags | 0xC;
                sprite->tpage_abr = 0;
                sprite->flags = flags;
                motion = obj->position;
                star = NODE_HEADER(star_body->target)->position;
                {
                    s32 r2;
                    s32 b2;
                    r2 = rand() & 0x1F;
                    b2 = (u16)star->x.w.i - 0x10;
                    b2 += r2;
                motion->x.w.i = b2;
                }
                {
                    s32 r2;
                    s32 b2;
                    r2 = rand() & 0x1F;
                    b2 = (u16)star->y.w.i - 0x10;
                    b2 += r2;
                motion->y.w.i = b2;
                }
                {
                    s32 r2;
                    s32 b2;
                    r2 = (rand() & 0x3F) + 0x20;
                    b2 = (u16)star->z.w.i;
                    b2 -= r2;
                    motion->z.w.i = b2;
                }
                sprite = obj->sprite;
                sprite->scale_x = 0x800;
                sprite->scale_y = 0x800;
                ((GrowingTimedSpriteBody *)w1)->velocity_z = rand() + (s32)0xFFFE0000;
                sprite->color.c.b = 0x80;
                sprite->color.c.g = 0x80;
                sprite->color.c.r = 0x80;
                flags = sprite->flags | 0x100;
                sprite->clut = 0x7DC0;
                sprite->flags = flags;
                select_record_entry_and_value(sprite, directional_sprite_entries, 0);
            }
            }
        }
        if (star_body->counter >= 0x29) {
            star_body->counter = 0;
            star_body->phase++;
            if (try_trigger_target_record_effect(env->target, 2, env) == 0) {
                s32 a2v;
                s32 a1v;
                s32 rr;
                rr = (generate_random_value() & 3) + 2;
                a2v = (star_body->spell_variant >> 2) + rr;
                a1v = 0x10;
                if (current_spell_effect_variant == 0xFF) {
                    a1v = 0xFF;
                }
                try_apply_confusion_status(star_body->target, a1v, a2v);
            }
        }
    }
    if (star_body->phase == 3) {
        star_body->counter++;
        gfx->scale_x -= 0x32;
        gfx->scale_y -= 0x32;
        if (star_body->counter >= 0x15) {
            star_body->spell_state->advance86 = 1;
            NODE_HEADER(star_body)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
    }
    obj = allocate_flagged_object_node(0x12);
    if (obj != 0) {
        countdown = NODE_BODY(obj);
        countdown->remaining = 1;
        obj->update_callback = tick_route_effect_countdown;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        flags = sprite->flags | 0xC;
        sprite->tpage_abr = 0x60;
        sprite->flags = flags;
        motion = obj->position;
        motion->x.w.i = pos->x.w.i;
        motion->y.w.i = pos->y.w.i;
        motion->z.w.i = pos->z.w.i;
        sprite = obj->sprite;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->depth_bias = -1;
        sprite->color.c.r = gfx->color.c.r;
        sprite->color.c.g = gfx->color.c.g;
        sprite->color.c.b = gfx->color.c.b;
        hi = rand() & 0xFFF;
        sprite->angle_z = hi;
        *(B32_818CF0E8_Vec12 *)((u8 *)obj + 0x40) = chasing_star_first_trail_sprite_command;
        sprite->source = (u8 *)obj + 0x40;
    }
    obj = allocate_flagged_object_node(0x12);
    if (obj != 0) {
        countdown = NODE_BODY(obj);
        countdown->remaining = 1;
        obj->update_callback = tick_route_effect_countdown;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        flags = sprite->flags | 0xC;
        sprite->tpage_abr = 0x60;
        sprite->flags = flags;
        motion = obj->position;
        motion->x.w.i = pos->x.w.i;
        motion->y.w.i = pos->y.w.i;
        motion->z.w.i = pos->z.w.i;
        sprite = obj->sprite;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->depth_bias = -2;
        sprite->color.c.r = gfx->color.c.r;
        sprite->color.c.g = gfx->color.c.g;
        sprite->color.c.b = gfx->color.c.b;
        hi = rand() & 0xFFF;
        sprite->angle_z = hi;
        *(B32_818CF0E8_Vec12 *)((u8 *)obj + 0x40) = chasing_star_second_sparkle_sprite_commands;
        sprite->source = (u8 *)obj + 0x40;
    }
    gfx->angle_z = rand() & 0xFFF;
}
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"

extern B32_818CFB74_PackedTemplate chasing_star_sprite_commands_template;

/* Spawns and follows an entity effect, then completes its delayed cleanup. */
void follow_entity_effect_and_cleanup(B32_818CFB74_State *state, ObjectPosition *position, SpriteFrameState *graphic)
{
    B32_818CFB74_ShortVec delta;
    B32_818CFB74_PackedOffsets offsets;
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
    u32 flags_or_result;

    entity = state->spell.caster;
    offsets = sprite_route_direction_offsets;
    state_index = state->spell.phase;
    header = NODE_HEADER(entity);
    source = header->position;
    switch (state_index) {
    case 0:
        graphic->color.word = 0x00808080;
        graphic->scale_y = 0x1000;
        graphic->scale_x = 0x1000;
        select_record_entry_and_value(graphic, directional_sprite_entries, 0);
        flags = (u16)entity->facing;
        linked_point_effect_updated[0] = 1;
        next_state = ((u16)(state->spell.phase));
        variant_bits = (flags >> 9) & 7;
        next_state++;
        state->variant7E = variant_bits;
        state->spell.phase = next_state;

    case 1:
        flags_or_result = get_sprite_attachment_vector(header->sprite->source,
            header->sprite, &delta, 0);
        if (flags_or_result == 0) {
            if (!(header->sprite->flags & 0x8000)) {
                break;
            }
        }
        position->x.w.i = source->x.w.i;
        position->y.w.i = source->y.w.i;
        source_z = source->z.w.i;
        position->z.w.i = source_z;

        if (!(header->sprite->flags & 0x8000)) {
            position->x.w.i += delta.x;
            position->y.w.i += delta.y;
            position->z.w.i += delta.z;
        } else {
            position->z.w.i = source_z - 64;
        }

        advance = *state->spell.context & 0x80;
        if (advance != 0) {
            state->counter84 = 0;
            state->spell.phase++;
        }
        break;

    case 2:
    {
        SpriteFrameState *room;
        ChasingStarMotionBody *data;
        s32 coord_or_variant;
        s32 offset_x;
        s32 offset_y;
        s16 steps;
        ObjectPosition *path_position;
        s32 path_z;

        spawn = allocate_flagged_object_node(0x12);
        if (spawn != 0) {
            offset_x = offsets.entry[(s16)state->variant7E].x;
            offset_x <<= 16;
            data = NODE_BODY(spawn);
            data->velocity_x = offset_x;
            offset_y = offsets.entry[(s16)state->variant7E].y;
            data->caster = entity;
            data->velocity_y = offset_y << 16;
            data->target = entity->target;
            data->spell_state = state;
            data->spell_variant = state->spell.variant;
            data->direction = state->variant7E;

            room = NODE_HEADER(entity)->sprite;
            state->valueA0 = room->tile_x + (u8)dir_step_x[(s16)state->variant7E];
            coord_or_variant = (s16)state->variant7E;
            state->valueA1 = room->tile_y + (u8)dir_step_y[coord_or_variant];

            if (entity->target != 0) {
                s32 target_coord;
                data->target_tile_x = (s8)entity->target_tile_x;
                data->target_tile_y = (s8)entity->target_tile_y;
                data->caster_tile_x = room->tile_x;
                data->caster_tile_y = room->tile_y;
                data->has_target = 1;

                flags_or_result = (u32)((s8)entity->target_tile_x);
                target_coord = room->tile_x;
                if ((s32)flags_or_result != target_coord) {
                    flags_or_result = (u32)(((s32)flags_or_result) - (target_coord));
                } else {
                    flags_or_result = (u32)((s8)entity->target_tile_y);
                    target_coord = room->tile_y;
                    flags_or_result = (u32)(((s32)flags_or_result) - (target_coord));
                }
                if ((s32)flags_or_result < 0) {
                    data->counter = -(s32)flags_or_result * 2;
                } else {
                    data->counter = (s32)flags_or_result * 2;
                }

                path_position = NODE_HEADER(entity->target)->position;
                steps = data->counter;
                if (steps != 0) {
                    path_z = path_position->z.v;
                    data->velocity_z =
                        (path_z - position->z.v + (s32)0xFF800000) /
                        (steps - 1);
                }
            } else {
                data->counter = 0x20;
                data->steps_left = 0x20;
                data->has_target = 0;
            }

            state->advance86 = 0;
            spawn->update_callback = update_chasing_star_effect;
            register_node(spawn, project_sprite_chain);
            graphic = spawn->sprite;
            graphic->tpage_abr = 0;
            graphic->flags |= 0xC;
            spawn_position = spawn->position;
            spawn_position->x.v = position->x.v;
            spawn_position->y.v = position->y.v;
            spawn_position->z.v = position->z.v;
            graphic = spawn->sprite;
            graphic->color.c.b = 0x80;
            graphic->color.c.g = 0x80;
            graphic->color.c.r = 0x80;
            graphic->scale_y = 0x1000;
            graphic->scale_x = 0x1000;
            data->sprite_template = chasing_star_sprite_commands_template;
            graphic->source = &data->sprite_template;
            state->spawnA8 = spawn;
            state->savedPositionAC = spawn_position;
            state->sentinel88 = 99;
        }
        state->spell.phase++;
        break;
    }

    case 3:
    {

        if (state->sentinel88 == 99) {
            spawn = state->spawnA8;
            spawn_position = state->savedPositionAC;
            if (spawn->flags & 0x8000) {
                state->sentinel88 = 0;
            } else {
                position->x.v = spawn_position->x.v;
                position->y.v = spawn_position->y.v;
                position->z.v = spawn_position->z.v;
            }
        }
        advance = state->advance86;
    }

        if (advance != 0) {
            state->counter84 = 0;
            state->spell.phase++;
        }
        break;

    case 4:
    {
        s32 pending;
        s32 ticks;

        ticks = ((u16)(state->counter84));
        state->counter84 = ticks + 1;
        if ((s16)(ticks + 1) >= 11) {
            pending = linked_point_effect_updated[0];
            state->counter84 = ticks;
            if (pending == 0) {
                g_dungeon_status.active_actor = 0;
                NODE_HEADER(state)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            } else {
                linked_point_effect_updated[0] = 0;
            }
        }
        break;
    }

    }
}
