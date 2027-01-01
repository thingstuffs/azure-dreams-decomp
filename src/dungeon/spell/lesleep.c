#include "common.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/rand.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/dungeon_effect_views.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "engine/graphics.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/spell/lasleep/orb_trail_and_scatter.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"

/* The spell LeSleep: a pulsing ball flies to the target and leaves a trail of particles; there a bolt covers the
 * target, moves it up and down, and tries to put it to sleep unless a mirror reflects the spell. The other routines
 * draw and move the bolt and the particles. */

/* Build textured strips and queue visible quads. */
/* Draw each linked effect with its own depth offset. */

/* pulsing_bolt_effect_updated is set by the spell and its child callbacks while they run; the spell is removed once
 * it stays clear. */

#define STRIP_HALF_COUNT 2

void (*const lesleep_entry)(TravelingSpellBody *, ObjectPosition *, SpriteFrameState *) =
    update_lesleep_spell;

/* SPRITE_PART_LAST occupies the sign bit of the flags byte. */
static __inline__ s32 is_last_sprite_part(s8 flags) {
    return flags < 0;
}

/* Projects waving sprite strips, queues visible textured quads, and invokes custom part callbacks. */
static void draw_textured_effect_parts(BoltBurst *geometry, ObjectPosition *position, SpriteFrameState *sprite,
                                       s32 depth_offset) {
    SpriteQuadScratch *layout;
    SpritePartCommand *part;
    SpriteQuadPacket *packet;
    s32 angle;
    s32 half;
    s16 strip_x;
    MATRIX rotation;
    s16 top_x[STRIP_HALF_COUNT];
    s16 bottom_x[STRIP_HALF_COUNT];
    s16 top_y[STRIP_HALF_COUNT];
    s16 bottom_y[STRIP_HALF_COUNT];
    s16 depth_bias;
    u16 end_column;
    s16 column;
    s32 texture_u;
    GpuContext *graphics;
    s32 column_or_x;
    s32 packed_uv;
    s32 texture_value;
    s32 first_column;
    GameWork *work;

    work = &g_game_work;
    graphics = work->draw_buffer;
    layout = SPRITE_SCRATCH;

    layout->ordering_table = &graphics->orderTag[GPU_ORDER_DEPTH_BASE];
    layout->matrix_D0.t[0] = position->x.w.i;
    layout->matrix_D0.t[1] = position->y.w.i;
    layout->matrix_D0.t[2] = position->z.w.i;
    packet = graphics->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;
    depth_bias = depth_offset;
    PushMatrix();
    layout->input.vx = sprite->scale_x * 2;
    layout->input.vy = sprite->scale_y * 2;
    layout->input.vz = ONE * 2;
    layout->angles.vx = sprite->angle_x;
    layout->angles.vz = sprite->angle_z;
    layout->angles.vy = sprite->angle_y;
    RotMatrix(&layout->angles, &layout->matrix_D0);
    ReadRotMatrix(&rotation);
    CompMatrix(&rotation, &layout->matrix_D0, &layout->matrix_50);
    ScaleMatrix(&layout->matrix_50, &layout->input);
    SetTransMatrix(&layout->matrix_50);
    SetRotMatrix(&layout->matrix_50);
    part = sprite->source;
    layout->sprite_flags = sprite->flags;

    for (;; part++) {
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            SpritePartCommand *first_part;
            s32 half_height_offset;

            angle = geometry->angle;
            first_column = part->data.texture.u0;
            texture_value = first_column + part->data.texture.width;
            first_part = sprite->source;
            end_column = texture_value;
            column = first_column;
            strip_x = first_part->offset_x;
            for (half = 0; half < STRIP_HALF_COUNT; half++) {
                top_x[half] = bottom_x[half] = top_y[half] = bottom_y[half] = 0x7D00;
            }

            do {
                column_or_x = column;
                texture_u = column_or_x;
                for (half = 0; half < STRIP_HALF_COUNT; half++) {
                    s32 left_z;
                    s32 right_z;
                    s16 edge_x;
                    s16 edge_y;

                    part = sprite->source;
                    if (half == 0) {
                        s32 half_height;
                        s32 texture_v;
                        layout->uv_u_start = texture_u;
                        texture_v = part->data.texture.v0;
                        layout->uv_u_extent = 1;
                        layout->uv_v_start = texture_v;
                        half_height = part->data.texture.height >> 1;
                        layout->uv_v_extent = half_height;
                    } else {
                        s32 half_height;
                        s32 texture_v;
                        layout->uv_u_start = texture_u;
                        texture_v = part->data.texture.v0;
                        half_height_offset = part->data.texture.height;
                        layout->uv_u_extent = 1;
                        half_height_offset = (u32)half_height_offset >> 1;
                        texture_v += half_height_offset;
                        layout->uv_v_start = texture_v;
                        half_height = part->data.texture.height >> 1;
                        layout->uv_v_extent = half_height;
                    }
                    left_z = (rsin(angle) * geometry->amplitude) >> 16;
                    layout->vertices[0].vz = layout->vertices[2].vz = left_z;
                    angle += geometry->angle_step;
                    if (angle > ANGLE_FULL_TURN) {
                        angle -= ANGLE_FULL_TURN;
                    }
                    right_z = (rsin(angle) * geometry->amplitude) >> 16;
                    layout->vertices[1].vz = layout->vertices[3].vz = right_z;
                    angle -= geometry->angle_step;
                    if (angle < 0) {
                        angle += ANGLE_FULL_TURN;
                    }
                    if ((part->flags ^ layout->sprite_flags) & SPRITE_PART_FLIP_X) {
                        edge_x = -strip_x;
                        layout->vertices[0].vx = layout->vertices[2].vx = edge_x;
                        edge_x -= layout->uv_u_extent;
                    } else {
                        edge_x = strip_x;
                        layout->vertices[0].vx = layout->vertices[2].vx = edge_x;
                        edge_x += layout->uv_u_extent;
                    }
                    layout->vertices[1].vx = layout->vertices[3].vx = edge_x;
                    if ((part->flags ^ layout->sprite_flags) & SPRITE_PART_FLIP_Y) {
                        if (half == 0) {
                            edge_y = -part->offset_y;
                            layout->vertices[0].vy = layout->vertices[1].vy = edge_y;
                            edge_y -= layout->uv_v_extent;
                            layout->vertices[2].vy = layout->vertices[3].vy = edge_y;
                        } else {
                            edge_y = -part->offset_y - layout->uv_v_extent;
                            layout->vertices[0].vy = layout->vertices[1].vy = edge_y;
                            edge_y -= layout->uv_v_extent;
                            layout->vertices[2].vy = layout->vertices[3].vy = edge_y;
                        }
                    } else {
                        if (half == 0) {
                            edge_y = part->offset_y;
                            layout->vertices[0].vy = layout->vertices[1].vy = edge_y;
                            edge_y += layout->uv_v_extent;
                            layout->vertices[2].vy = layout->vertices[3].vy = edge_y;
                        } else {
                            edge_y = part->offset_y + layout->uv_v_extent;
                            layout->vertices[0].vy = layout->vertices[1].vy = edge_y;
                            edge_y += layout->uv_v_extent;
                            layout->vertices[2].vy = layout->vertices[3].vy = edge_y;
                        }
                    }
                    layout->sort_depth =
                        (RotAverage4(&layout->vertices[0], &layout->vertices[1], &layout->vertices[2],
                                     &layout->vertices[3], &packet->xy0.word, &packet->xy1.word, &packet->xy2.word,
                                     &packet->xy3.word, &layout->depth_cue, &layout->gte_flag) -
                         depth_bias) -
                        6;
                    if (top_x[half] != 0x7D00) {
                        packet->xy0.parts.x = top_x[half];
                        packet->xy0.parts.y = top_y[half];
                        packet->xy2.parts.x = bottom_x[half];
                        packet->xy2.parts.y = bottom_y[half];
                    }
                    top_x[half] = packet->xy1.parts.x;
                    bottom_x[half] = packet->xy3.parts.x;
                    top_y[half] = packet->xy1.parts.y;
                    bottom_y[half] = packet->xy3.parts.y;
                    if (layout->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
                        if (SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                            SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                            SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                            SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y)) {
                            s32 render_flags;

                            /* Only the packet length byte changes here. */
                            setlen(packet, GPU_POLY_FT4_LENGTH);
                            sprite->flags &= ~SPRITE_OFFSCREEN;
                            layout->uv_u_extent += layout->uv_u_start;
                            if (layout->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                                layout->uv_u_extent--;
                            }
                            layout->uv_v_extent += layout->uv_v_start;
                            if (layout->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                                layout->uv_v_extent--;
                            }
                            layout->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                            layout->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
                            if (layout->sprite_flags & SPRITE_OWN_CLUT) {
                                packet->tex0.halves.attr = sprite->clut;
                            } else {
                                packet->tex0.halves.attr = sprite->clut + part->clut;
                            }
                            packet->tex0.halves.uv = layout->uv_v_start + layout->uv_u_start;
                            packet->tex1.halves.uv = layout->uv_v_start + layout->uv_u_extent;
                            if (sprite->tpage_abr) {
                                packet->tex1.halves.attr = sprite->tpage_abr + (part->tpage & ~BLEND_MASK);
                            } else {
                                packet->tex1.halves.attr = part->tpage;
                            }
                            packed_uv = (u16)layout->uv_v_extent;
                            packed_uv += (u16)layout->uv_u_start;
                            packet->tex2.halves.uv = packed_uv;
                            packed_uv = (u16)layout->uv_v_extent;
                            texture_value = (u16)layout->uv_u_extent;
                            column_or_x = packet->xy0.parts.x;
                            packed_uv += texture_value;
                            packet->tex3.halves.uv = packed_uv;
                            if (packet->xy3.parts.x < column_or_x) {
                                packet->tex1.bytes.u--;
                                packet->tex3.bytes.u--;
                            }
                            if (packet->xy0.parts.y > packet->xy3.parts.y) {
                                packet->tex2.bytes.v--;
                                packet->tex3.bytes.v--;
                            }
                            texture_value = part->code;
                            sprite->color.c.cd = texture_value;
                            render_flags = layout->sprite_flags;
                            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                                if (render_flags & SPRITE_SEMI_TRANS) {
                                    sprite->color.c.cd |= GPU_CODE_SEMI_TRANS;
                                } else {
                                    sprite->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
                                }
                            }
                            packet->color.word = sprite->color.word;
                            addPrim(&layout->ordering_table[layout->sort_depth], packet);
                            packet++;
                        }
                    }
                }
                angle += geometry->angle_step;
                if (angle > ANGLE_FULL_TURN) {
                    angle -= ANGLE_FULL_TURN;
                }
                column++;
                strip_x += 1;
            } while (column != end_column);
        } else {
            SpritePartCallback callback;

            callback = part->data.callback;
            if (callback != NULL) {
                callback(geometry, position, sprite, part);
            }
        }
        if (is_last_sprite_part(part->flags)) {
            break;
        }
    }
    PopMatrix();
    work->draw_buffer->packetCursor = packet;
}

/* Draws textured parts for every linked effect node using each node's position, appearance, and depth
   bias. */
static s32 draw_linked_bolt_bursts(BoltBurst *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;
    for (;;) {
        draw_textured_effect_parts(body, position, sprite, sprite->depth_bias);
        node = NODE_HEADER(body)->chain_next;
        if (node == NULL) {
            break;
        }
        body = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
    return 0;
}

/* Project each linked point and queue a pixel at valid depth, scaling its color by its brightness. */
static s32 draw_linked_shaded_tiles(JitteredCountdownParticleBody *first_point, ObjectPosition *first_position,
                                    SpriteFrameState *unused_sprite) {
    JitteredCountdownParticleBody *point = first_point;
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
            tile->color.word = point->color.word;

            tile->color.c.r = tile->color.c.r * point->brightness / COLOR_NEUTRAL_LEVEL;

            tile->color.c.g = tile->color.c.g * point->brightness / COLOR_NEUTRAL_LEVEL;

            color_value = tile->color.c.b * point->brightness;
            tile->color.c.b = (color_value / COLOR_NEUTRAL_LEVEL);

            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, draw_page, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != NULL) {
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

/* Maps a random low bit to either -1 or 1. */
static s32 choose_random_sign(void) {
    s32 sign;

    sign = rand() & 1;
    if (sign == 0) {
        sign = -1;
    }
    return sign;
}

/*
 * Dims the particle by 12 and marks it for removal when its brightness runs out; also sets
 * pulsing_bolt_effect_updated.
 */
static void fade_jittered_particle(JitteredCountdownParticleBody *body) {
    pulsing_bolt_effect_updated = 1;
    body->brightness -= 12;
    if (body->brightness <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

static inline s16 jitter_by_sixteen(s32 origin, s16 offset, s32 sample) {
    s16 position = origin + sample;
    s16 shift = offset - 0x10;

    return position + shift;
}

/* Creates a shaded particle at a jittered source offset and stores the supplied countdown and
   rendering values. */
static void create_jittered_countdown_effect(
    ObjectNodeHeader *parent, s16 direction, u32 color, s16 brightness,
    s16 x_offset, s16 y_offset, s16 z_offset) {
    ObjectNodeHeader *object;
    JitteredCountdownParticleBody *point;

    object = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (object != NULL) {
        s32 x_jitter;
        s32 y_jitter;
        s32 z_jitter;
        s32 x_pos;
        s32 y_pos;
        s32 z_pos;
        ObjectPosition *x_dest;
        ObjectPosition *y_dest;
        ObjectPosition *z_dest;

        object->update_callback = fade_jittered_particle;

        x_jitter = rand() & 0x1F;
        x_pos = (u16)parent->position->x.w.i;
        x_dest = object->position;
        x_dest->x.w.i = jitter_by_sixteen(x_pos, x_offset, x_jitter);
        y_jitter = rand() & 0x1F;
        y_pos = (u16)parent->position->y.w.i;
        y_dest = object->position;
        y_dest->y.w.i = jitter_by_sixteen(y_pos, y_offset, y_jitter);

        point = NODE_BODY(object);
        z_jitter = rand() & 0x1F;
        z_pos = (u16)parent->position->z.w.i;
        z_dest = object->position;
        z_dest->z.w.i = jitter_by_sixteen(z_pos, z_offset, z_jitter);
        point->direction = direction;
        point->brightness = brightness;
        register_node(object, draw_linked_shaded_tiles);
        point->rise_step = -0x2000;
        point->color.word = color;
    }
}

/* Bob the target without letting it sink past the terrain, and grow and fade the bolt sprite. Restore player
 * tracking at the end if the burst diverted the camera. */
static void update_bobbing_target_bolt_burst(BoltBurst *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 initialized;
    s16 fade_ticks;
    s16 height_limit;
    s16 ticks_left;
    s16 angle;
    s16 step;
    s32 fade_numerator;
    s32 fade_level;
    s32 wave_height;
    s32 height_offset;
    u16 angle_step;
    u16 scale;
    u16 init_flag;
    GameView *view;
    ObjectPosition *transform;
    ViewSlotWork *view_state;

    pulsing_bolt_effect_updated = 1;
    view = &g_game_work.view;
    view_state = &view->slot[VIEW_SLOT_POSITION].work.tracking;
    initialized = effect->initialized;
    init_flag = effect->initialized;
    if (initialized == 0) {
        effect->initialized = init_flag + 1;
        transform = NODE_HEADER(effect->target)->position;
        effect->position_snapshot = *transform;
        if ((view_state->position_source == &view_reference_entity) && (effect->target == primary_actor_record)) {
            view_state->position_source = &effect->position_snapshot;
            effect->restore_camera = BOLT_RESTORE_REFERENCE;
        }
    }
    effect->angle_step = 0x40;
    effect->ticks_left--;
    effect->angle += 0x96;
    ticks_left = effect->ticks_left;
    if (ticks_left >= 81) {
        effect->amplitude += 4;
    } else if (ticks_left < 50) {
        effect->amplitude -= 5;
        if (effect->amplitude < 0) {
            effect->amplitude = 0;
        }
    }
    fade_ticks = effect->ticks_left;
    if (fade_ticks < 20) {
        fade_numerator = fade_ticks << 7;
        fade_level = fade_numerator / 20;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_level;
    }
    scale = sprite->scale_x;
    sprite->angle_z += 0x10;
    if (scale < 0x1000U) {
        sprite->scale_x = scale + 0x100;
        sprite->scale_y += 0x100;
    }
    angle = effect->angle;
    angle_step = effect->angle_step;
    for (step = 0; step < 0x20; step++) {
        angle += angle_step;
        if (angle > ANGLE_FULL_TURN) {
            angle -= ANGLE_FULL_TURN;
        }
    }
    transform = NODE_HEADER(effect->target)->position;
    wave_height = rsin(angle) * effect->amplitude;
    height_offset = wave_height * 2;
    transform->z.v = height_offset;
    transform->z.v = height_offset + effect->base_height;
    height_limit = sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i);
    if (height_limit < transform->z.w.i) {
        transform->z.w.i = height_limit;
    }
    if (effect->ticks_left <= 0) {
        effect->spell->burst_done = 1;
        if (effect->restore_camera == BOLT_RESTORE_REFERENCE) {
            view_state->position_source = &view_reference_entity;
        }
        NODE_MARK_REMOVE(effect);
    }
}

/* Set the target's motion hold on impact. On apply tick 100, call try_apply_sleep_effect unless reflected.
 * Clear the hold either way. */
void update_lesleep_spell(TravelingSpellBody *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster = spell->effect.caster;
    SVECTOR offset;
    GpuRectBuffer rect;
    s16 steps[DIRECTION_COUNT][2] = SPELL_HALF_TILE_STEPS;
    ObjectNodeHeader *caster_node;
    ObjectPosition *caster_position;
    ObjectNodeHeader *burst_node;
    ObjectPosition *target_position;
    ObjectPosition *burst_position;
    SpriteFrameState *burst_sprite;
    BoltBurst *burst;
    int i;

    caster_node = NODE_HEADER(caster);
    caster_position = caster_node->position;
    switch (spell->effect.phase) {
    case PULSING_SPELL_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        spell->part = pulsing_bolt_spell_part_texture;
        sprite->source = &spell->part;
        spell->direction = FACING_DIRECTION(caster->creature.facing);
        pulsing_bolt_ellipse_parameters.center_color.c.r = 0xE0;
        pulsing_bolt_ellipse_parameters.center_color.c.g = 0xE0;
        pulsing_bolt_ellipse_parameters.center_color.c.b = 0xE0;
        pulsing_bolt_ellipse_parameters.outer_color.c.r = 0;
        pulsing_bolt_ellipse_parameters.outer_color.c.g = 0;
        pulsing_bolt_ellipse_parameters.outer_color.c.b = 0;
        rect.words[0] = RECT_WORD(832, 320);
        rect.words[1] = RECT_WORD(64, 64);
        draw_textured_ellipse(&pulsing_bolt_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        pulsing_bolt_effect_updated = 1;
        spell->effect.phase++;
    /* fallthrough */
    case PULSING_SPELL_AIM:
        if (!get_sprite_attachment_vector(caster_node->sprite->source, caster_node->sprite, &offset, 0) &&
            !(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }
        position->x.w.i = caster_position->x.w.i;
        position->y.w.i = caster_position->y.w.i;
        position->z.w.i = caster_position->z.w.i;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += offset.vx;
            position->y.w.i += offset.vy;
            position->z.w.i += offset.vz;
        } else {
            position->z.w.i -= 64;
        }
        if (!(*spell->effect.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (!(spell->flags & PULSING_SPRITE_REGISTERED)) {
            register_node(NODE_HEADER(spell), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = 2000;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spell->flags |= PULSING_SPRITE_REGISTERED;
        }
        if (caster->creature.target) {
            ActorRecord *target = caster->creature.target;
            SpriteFrameState *caster_sprite;

            target_position = NODE_HEADER(target)->position;
            spell->target_height = target_position->z.w.i - (entity_height_offsets[target->creature.species] >> 1);
            caster_sprite = NODE_HEADER(caster)->sprite;
            spell->next_tile_x = caster_sprite->tile_x + dir_step_x[spell->direction];
            spell->next_tile_y = caster_sprite->tile_y + dir_step_y[spell->direction];
            spell->flight_ticks = abs(caster->creature.target_tile_x != caster_sprite->tile_x
                                          ? caster->creature.target_tile_x - caster_sprite->tile_x
                                          : caster->creature.target_tile_y - caster_sprite->tile_y) *
                                      2 -
                                  1;
        } else {
            spell->target_height = caster->creature.ground_height - 80;
            spell->flight_ticks = 32;
        }
        position->velocity_x.v = WORLD_UNITS(steps[spell->direction][0]);
        position->velocity_y.v = WORLD_UNITS(steps[spell->direction][1]);
        position->velocity_z.v = (WORLD_UNITS(spell->target_height) - position->z.v) / spell->flight_ticks;
        spell->timer = 0;
        spell->shrinking = PULSE_EXPAND;
        spell->pulse_ticks = 0;
        spell->pulse_half_period = 5;
        spell->pulse_step = 200;
        spell->effect.phase++;
        spell->initial_ticks = spell->flight_ticks;
        spell->ticks_squared = spell->flight_ticks * spell->flight_ticks;
        break;
    case PULSING_SPELL_TRAVEL:
        for (i = 0; i < 16; i++) {
            /* Sixteen particles jittered around the spell, each with its direction, one colour and a random
             * brightness. */
            create_jittered_countdown_effect(NODE_HEADER(spell), spell->direction, 0xFF4040, (rand() & 63) | 64, 0, 0,
                                             0);
        }
        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i, position->z.w.i,
                                             caster->creature.target)) {
            spell->effect.phase = PULSING_SPELL_END;
            spell->timer = 0;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            break;
        }
        sprite->angle_z += 400;
        if (sprite->angle_z > ANGLE_FULL_TURN) {
            sprite->angle_z -= ANGLE_FULL_TURN;
        }
        if (!spell->shrinking) {
            sprite->scale_x += spell->pulse_step;
            sprite->scale_y += spell->pulse_step;
        } else {
            sprite->scale_x -= spell->pulse_step;
            sprite->scale_y -= spell->pulse_step;
        }
        if (++spell->pulse_ticks >= spell->pulse_half_period) {
            spell->pulse_ticks = 0;
            spell->shrinking ^= PULSE_SHRINK;
        }
        if (--spell->flight_ticks <= 0) {
            if (caster->creature.target) {
                spell->effect.phase = PULSING_SPELL_IMPACT_DELAY;
                spell->timer = 0;
                caster->creature.target->creature.property_flags |= ACTOR_MOTION_HELD;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                target_position = NODE_HEADER(caster->creature.target)->position;
                position->x.w.i = target_position->x.w.i;
                position->y.w.i = target_position->y.w.i;
                position->z.w.i =
                    target_position->z.w.i - entity_height_offsets[caster->creature.target->creature.species];
                burst_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (burst_node) {
                    burst = NODE_BODY(burst_node);
                    burst->ticks_left = 120;
                    burst->caster = caster;
                    burst->target = caster->creature.target;
                    burst->spell = spell;
                    burst_node->update_callback = update_bobbing_target_bolt_burst;
                    register_node(burst_node, draw_linked_bolt_bursts);
                    burst_sprite = burst_node->sprite;
                    burst_sprite->tpage_abr = BLEND_ADD;
                    burst_sprite->depth_bias = 0;
                    burst_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    target_position = NODE_HEADER(caster->creature.target)->position;
                    burst_position = burst_node->position;
                    burst_position->x.v = target_position->x.v;
                    burst_position->y.v = target_position->y.v;
                    burst_position->z.v = target_position->z.v - WORLD_UNITS(20);
                    burst_position->z.v =
                        -WORLD_UNITS(entity_height_offsets[caster->creature.target->creature.species] >> 1);
                    if (burst_position->z.v > -WORLD_UNITS(20)) {
                        burst_position->z.v = -WORLD_UNITS(20);
                    }
                    burst_position->z.v += target_position->z.v;
                    burst->base_height = target_position->z.v;
                    burst_sprite = burst_node->sprite;
                    burst_sprite->color.c.r = burst_sprite->color.c.g = burst_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                    burst_sprite->scale_x = burst_sprite->scale_y = 0;
                    burst->part = pulsing_bolt_burst_part_texture;
                    burst_sprite->source = &burst->part;
                }
            } else {
                spell->effect.phase = PULSING_SPELL_END;
                spell->timer = 0;
            }
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            sprite->scale_x = sprite->scale_y = 0;
            break;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        break;
    case PULSING_SPELL_IMPACT_DELAY:
        if ((s16)++spell->timer == 4) {
            spell->effect.phase = PULSING_SPELL_APPLY;
            spell->timer = 0;
            spell->burst_done = 0;
        }
        break;
    case PULSING_SPELL_APPLY:
        if ((s16)++spell->timer == 100) {
            if (!try_reflect_spell_with_mirror(caster->creature.target, ACTOR_ELEMENT_WATER, caster)) {
                int sleep_duration = (spell->effect.variant >> 2) + 2 + (generate_random_value() & 3);
                int chance = SLEEP_CHANCE_SPELL;

                if (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) {
                    chance = SLEEP_CHANCE_MAGIC_BALL;
                }
                try_apply_sleep_effect(caster->creature.target, chance, sleep_duration);
            }
            caster->creature.target->creature.property_flags &= ~ACTOR_MOTION_HELD;
        }
        if ((s16)spell->timer >= 120) {
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case PULSING_SPELL_WAIT_BURST:
        if (spell->burst_done) {
            ActorRecord *target = caster->creature.target;

            target->creature.property_flags &= ~ACTOR_MOTION_HELD;
            spell->timer = 0;
            spell->effect.phase++;
        }
        break;
    case PULSING_SPELL_DELAY:
        if ((s16)++spell->timer > 10) {
            spell->effect.phase = PULSING_SPELL_END;
            spell->timer = 30;
        }
        break;
    case PULSING_SPELL_END:
        if ((s16)++spell->timer > 30) {
            spell->timer--;
            if (!pulsing_bolt_effect_updated) {
                g_dungeon_status.active_actor = NULL;
                NODE_MARK_REMOVE(spell);
            } else {
                pulsing_bolt_effect_updated = 0;
            }
        }
        break;
    }
}
