#include "dungeon/effect/mesh/wave_sprite_sources.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/sprite.h"
#include "shared/object_node_flags.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/audio_commands.h"
#include "sdk/libgpu.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus/data.h"
#include "dungeon/system/random.h"
#include "dungeon/actor.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/mesh/timed_wave_particle.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "shared/dungeon_effect_views.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/object_flags.h"
#include "shared/entity_height_offsets.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/effect.h"
#include "shared/actor_property_flags.h"
#include "dungeon/effect/mesh_callbacks_api.h"
#include "town/player/overlay_height_data.h"
/* Wave-displaced sprite strips, shaded particles, timed fades, and projectile impact effects. */

void (*const losleep_entry)(struct ProjectileSelf *self, struct ObjectPosition *position,
                            struct SpriteFrameState *render_data) = update_losleep_spell;
const PackedGpuRect wave_texture_rect = { .rect = { 832, 340, 96, 84 } };
const PackedGpuRect wave_source_rect = { .rect = { 832, 256, 96, 84 } };
const UnalignedDirectionSteps wave_direction_steps = { { { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, 65504 }, { 0, 65504 }, { 32, 65504 } } };

/* SPRITE_PART_LAST is the high bit of the part's flags byte. */
static __inline__ s32 is_last_wave_part(s8 flags) {
    return flags < 0;
}

/* ParticleState.wave_axis selects which coordinate receives the sine displacement. */
enum WaveDisplacementAxis {
    WAVE_DISPLACE_X = 0, /* Move horizontal rows along X */
    WAVE_DISPLACE_Y = 1, /* Move columns along Y. Any nonzero selector takes this branch */
};

/* Draw sprite parts as textured strips displaced by a wave along either axis. */
void draw_wave_distorted_sprite(WaveScreenOrigin *screen_pos, ParticleState *wave, void *source_body,
                                u32 *ordering_table, s32 set_priority_pair) {
    SpriteQuadPacket base_quad;
    SpriteQuadPacket strip_quad;
    s16 use_priority_pair;
    ObjectPosition *position;
    SpritePartCommand *part;
    s32 phase;
    PriorityAndQuad *priority_packet;
    SpriteQuadPacket *packet;
    SpriteFrameState *sprite;
    GameWork *globals;
    s32 wave_index;
    SpriteQuadScratch *scratch;
    globals = &g_game_work;
    sprite = NODE_HEADER(source_body)->sprite;
    part = sprite->source;
    position = NODE_HEADER(source_body)->position;
    scratch = SPRITE_SCRATCH;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz = scratch->vertices[3].vz = 0;
    packet = globals->draw_buffer->packetCursor;
    priority_packet = globals->draw_buffer->packetCursor;
    scratch->ordering_table = ordering_table;
    scratch->sort_depth = 0;
    scratch->screen_origin.point.x = screen_pos->x - SPRITE_GEOM_OFFSET_X;
    scratch->screen_origin.point.y = screen_pos->y - SPRITE_GEOM_OFFSET_Y;
    use_priority_pair = set_priority_pair;
    if (use_priority_pair != 0) {
        SetPriority(&priority_packet->priority, 0, 0);
        addPrim(scratch->ordering_table, &priority_packet->priority);
        packet = &priority_packet->quad;
    }
    effect_view_matrix.t[2] = globals->view.projection_distance;
    PushMatrix();
    scratch->input.vx = globals->view.camera_rotation.parts.camera_rotation_x;
    scratch->input.vy = globals->view.camera_rotation.parts.camera_rotation_y;
    scratch->input.vz = globals->view.camera_rotation.parts.viewAngle;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z - scratch->input.vy;
    scratch->angles.vy = (((scratch->input.vz + ANGLE_STEP / 2) & (ANGLE_STEP - 1)) - ANGLE_STEP / 2) + sprite->angle_y;
    scratch->extent_x = scratch->matrix_D0.t[0] = sprite->offset_x;
    scratch->extent_y = scratch->matrix_D0.t[1] = sprite->offset_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = ONE;
    ScaleMatrix(&scratch->matrix_D0, &scratch->input);
    CompMatrix(&effect_view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    scratch->sprite_flags = sprite->flags;
    for (;;) {
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                scratch->vertices[0].vx = scratch->vertices[2].vx = -part->offset_x - scratch->extent_x;
                scratch->vertices[1].vx = scratch->vertices[3].vx = scratch->vertices[0].vx - scratch->uv_u_extent;
            } else {
                scratch->vertices[0].vx = scratch->vertices[2].vx = part->offset_x - scratch->extent_x;
                scratch->vertices[1].vx = scratch->vertices[3].vx = scratch->vertices[0].vx + scratch->uv_u_extent;
            }
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                scratch->vertices[0].vy = scratch->vertices[1].vy = -part->offset_y - scratch->extent_y;
                scratch->vertices[2].vy = scratch->vertices[3].vy = scratch->vertices[0].vy - scratch->uv_v_extent;
            } else {
                scratch->vertices[0].vy = scratch->vertices[1].vy = part->offset_y - scratch->extent_y;
                scratch->vertices[2].vy = scratch->vertices[3].vy = scratch->vertices[0].vy + scratch->uv_v_extent;
            }
            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                          &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                          &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                          &scratch->depth_cue, &scratch->gte_flag);
            packet->xy0.parts.x = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
            packet->xy0.parts.y = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
            packet->xy1.parts.x = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
            packet->xy1.parts.y = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
            packet->xy2.parts.x = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
            packet->xy2.parts.y = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
            packet->xy3.parts.x = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
            packet->xy3.parts.y = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
            setlen(packet, GPU_POLY_FT4_LENGTH);
            scratch->uv_u_extent += scratch->uv_u_start - 1;
            if (scratch->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_u_extent--;
            }
            scratch->uv_v_extent += scratch->uv_v_start - 1;
            if (scratch->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_v_extent--;
            }
            scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
            scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
            if (sprite->clut != 0) {
                if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                    packet->tex0.halves.attr = sprite->clut;
                } else {
                    packet->tex0.halves.attr = sprite->clut + part->clut;
                }
            } else {
                packet->tex0.halves.attr = part->clut;
            }
            packet->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
            packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
            packet->tex1.halves.attr = sprite->tpage_abr != 0
                                           ? sprite->tpage_abr + (part->tpage & ~BLEND_MASK)
                                           : part->tpage;
            packet->tex2.halves.uv = scratch->uv_v_extent | scratch->uv_u_start;
            packet->tex3.halves.uv = scratch->uv_v_extent | scratch->uv_u_extent;
            if (packet->xy0.parts.x > packet->xy3.parts.x) {
                packet->tex1.bytes.u = packet->tex3.bytes.u--;
            }
            if (packet->xy0.parts.y > packet->xy3.parts.y) {
                packet->tex2.bytes.v = packet->tex3.bytes.v--;
            }
            sprite->color.c.cd = part->code;
            if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                sprite->color.c.cd = (scratch->sprite_flags & SPRITE_SEMI_TRANS)
                                         ? sprite->color.c.cd | GPU_CODE_SEMI_TRANS
                                         : sprite->color.c.cd & ~GPU_CODE_SEMI_TRANS;
            }
            packet->color = sprite->color;
            base_quad = *packet;
            strip_quad = base_quad;
            phase = wave->rotation_angle;
            wave_index = 0;
            if (wave->wave_axis == WAVE_DISPLACE_X) {
                do {
                    setlen(packet, GPU_POLY_FT4_LENGTH);
                    *packet = base_quad;
                    packet->xy0.parts.x += (rsin(phase) * wave->levels[wave_index]) >> 16;
                    packet->xy1.parts.x += (rsin(phase) * wave->levels[wave_index]) >> 16;
                    phase += wave->phase_step;
                    if (phase > ANGLE_FULL_TURN) {
                        phase -= ANGLE_FULL_TURN;
                    }
                    packet->xy2.parts.x += (rsin(phase) * wave->levels[wave_index]) >> 16;
                    packet->xy3.parts.x += (rsin(phase) * wave->levels[wave_index]) >> 16;
                    if (++wave_index >= WAVE_LEVEL_COUNT) {
                        wave_index = 0;
                    }
                    packet->xy0.parts.y = strip_quad.xy0.parts.y;
                    packet->xy1.parts.y = strip_quad.xy0.parts.y;
                    packet->xy2.parts.y = strip_quad.xy0.parts.y + 1;
                    packet->xy3.parts.y = strip_quad.xy0.parts.y + 1;
                    packet->tex0.bytes.v = strip_quad.tex0.bytes.v;
                    packet->tex1.bytes.v = strip_quad.tex0.bytes.v;
                    packet->tex2.bytes.v = strip_quad.tex0.bytes.v + 1;
                    packet->tex3.bytes.v = strip_quad.tex0.bytes.v + 1;
                    addPrim(scratch->ordering_table, packet);
                    strip_quad = *packet;
                    strip_quad.xy0.parts.y++;
                    strip_quad.tex0.bytes.v++;
                    phase += wave->phase_step;
                    packet++;
                    if (phase > ANGLE_FULL_TURN) {
                        phase -= ANGLE_FULL_TURN;
                    }
                } while (strip_quad.xy0.parts.y < base_quad.xy2.parts.y);
            } else {
                do {
                    setlen(packet, GPU_POLY_FT4_LENGTH);
                    *packet = base_quad;
                    packet->xy0.parts.y += (rsin(phase) * wave->levels[wave_index]) >> 16;
                    packet->xy2.parts.y += (rsin(phase) * wave->levels[wave_index]) >> 16;
                    phase += wave->phase_step;
                    if (phase > ANGLE_FULL_TURN) {
                        phase -= ANGLE_FULL_TURN;
                    }
                    packet->xy1.parts.y += (rsin(phase) * wave->levels[wave_index]) >> 16;
                    packet->xy3.parts.y += (rsin(phase) * wave->levels[wave_index]) >> 16;
                    if (++wave_index >= WAVE_LEVEL_COUNT) {
                        wave_index = 0;
                    }
                    packet->xy0.parts.x = strip_quad.xy0.parts.x;
                    packet->xy2.parts.x = strip_quad.xy0.parts.x;
                    packet->xy1.parts.x = strip_quad.xy0.parts.x + 1;
                    packet->xy3.parts.x = strip_quad.xy0.parts.x + 1;
                    packet->tex0.bytes.u = strip_quad.tex0.bytes.u;
                    packet->tex2.bytes.u = strip_quad.tex0.bytes.u;
                    packet->tex1.bytes.u = strip_quad.tex0.bytes.u + 1;
                    packet->tex3.bytes.u = strip_quad.tex0.bytes.u + 1;
                    addPrim(scratch->ordering_table, packet);
                    strip_quad = *packet;
                    strip_quad.xy0.parts.x++;
                    strip_quad.tex0.bytes.u++;
                    phase += wave->phase_step;
                    packet++;
                    if (phase > ANGLE_FULL_TURN) {
                        phase -= ANGLE_FULL_TURN;
                    }
                } while (strip_quad.xy0.parts.x < base_quad.xy1.parts.x);
            }
        } else {
            SpritePartCallback draw_part = part->data.callback;

            if (draw_part != NULL) {
                packet = draw_part(source_body, position, sprite, part, packet);
            }
        }
        if (is_last_wave_part(part->flags)) {
            break;
        }
        part++;
    }
    if (use_priority_pair != 0) {
        priority_packet = (PriorityAndQuad *)packet;
        SetPriority(&priority_packet->priority, 0, 1);
        addPrim(scratch->ordering_table, &priority_packet->priority);
        packet = &priority_packet->quad;
    }
    PopMatrix();
    globals->draw_buffer->packetCursor = packet;
}

/* Queue drawing with an optional cleared rectangle, then restore the drawing area. */
void draw_wave_sprite_in_draw_area(ParticleState *wave, void *source_body, GpuRectBuffer *draw_area,
                                   SignedPair16 *draw_pos, u32 clear_area, s32 set_priority_pair) {
    s32 signed_option;
    GpuContext *tail_state;
    WaveScreenOrigin pos;
    u16 clear_enabled;
    GpuContext *draw_buffer;
    GpuContext **draw_buffer_slot;
    DR_AREA *packet;
    u32 *ordering_table;
    s16 is_lower_buffer;
    s32 y;
    s32 saved_priority_pair = set_priority_pair;

    draw_buffer = g_game_work.draw_buffer;
    draw_buffer_slot = &g_game_work.draw_buffer;
    packet = draw_buffer->packetCursor;
    is_lower_buffer = draw_buffer != upper_draw_context;
    draw_buffer->packetCursor = packet + 1;
    clear_enabled = clear_area;

    SetDrawArea(packet, &g_game_work.draw_buffer->draw.clip);
    addPrim(&draw_buffer->orderTag[GPU_ORDER_BEFORE_SCENE], packet);

    pos.x = draw_pos->x;
    y = draw_pos->y;
    ordering_table = &draw_buffer->orderTag[GPU_ORDER_BEFORE_SCENE];
    if (is_lower_buffer) {
        y -= OVERLAY_BUFFER_HEIGHT;
    }
    pos.y = y;

    signed_option = (s16)saved_priority_pair;
    draw_wave_distorted_sprite(&pos, wave, source_body, ordering_table, signed_option);

    if (clear_enabled != 0) {
        SpriteClipFillPacket *clear_packet;
        GpuContext *alloc_state;

        alloc_state = g_game_work.draw_buffer;
        clear_packet = alloc_state->packetCursor;
        alloc_state->packetCursor = clear_packet + 1;
        clear_packet->command = GPU_COLOR_WORD(GPU_TILE, GPU_RGB_BLACK);
        clear_packet->tag.len = GPU_TILE_LENGTH;
        clear_packet->xy.parts.x = draw_area->rect.x;
        y = draw_area->rect.y;
        if (is_lower_buffer) {
            y -= OVERLAY_BUFFER_HEIGHT;
        }
        clear_packet->xy.parts.y = y;
        clear_packet->size = draw_area->words[1];
        addPrim(&draw_buffer->orderTag[GPU_ORDER_BEFORE_SCENE], clear_packet);
    }

    tail_state = draw_buffer_slot[0];
    packet = tail_state->packetCursor;
    tail_state->packetCursor = packet + 1;
    SetDrawArea(packet, &draw_area->rect);
    addPrim(ordering_table, packet);
}

/* Projects each linked point and queues a brightness-scaled shaded point
 * followed by a draw-mode packet for it. */
s32 draw_linked_brightness_points(PointRecord *first_point, ObjectPosition *first_position,
                                  SpriteFrameState *unused_sprite) {
    PointRecord *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    void *packet_start;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *tile;
    DR_MODE *draw_mode;
    GpuContext *final_render_ctx;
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

            tile->color.c.r = tile->color.c.r * point->brightness / 256;

            tile->color.c.g = tile->color.c.g * point->brightness / 256;

            tile->color.c.b = tile->color.c.b * point->brightness / 256;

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

/* Return a random sign of either -1 or 1. */
s32 choose_random_sign(void) {
    s32 sign;

    sign = rand() & 1;
    if (sign == 0) {
        sign = -1;
    }
    return sign;
}

/* Values of wave_effect_update_flag. */
enum WavePartActivity {
    WAVE_PARTS_IDLE = 0, /* If no part reports another update, the projectile releases the actor and removes itself */
    WAVE_PARTS_ACTIVE = 1, /* A part of the wave was updated since the last look, or the wave has just begun */
};

/* Let the point sink while it is above the ground, dim it and remove it when its brightness runs out. */
void lower_and_fade_effect_point(PointRecord *point, ObjectPosition *position) {
    wave_effect_update_flag = WAVE_PARTS_ACTIVE;
    if (position->z.w.i <
        sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                      position->z.w.i + 2)) {
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }

    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Creates a fading point near the parent, at the given offset plus -16 to 15 on each axis; it moves toward the
 * ground. */
void create_random_jitter_child(ObjectNodeHeader *parent, s16 direction, s32 point_color, s16 brightness, s16 offset_x,
                                s16 offset_y, s16 offset_z) {
    u32 color = point_color;
    ObjectNodeHeader *spawned;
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
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    /* the parent's next slot is the list head the new node links behind */
    spawned = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (spawned != NULL) {
        spawned->update_callback = lower_and_fade_effect_point;
        jitter_x = rand() & 0x1F;
        position_x = parent->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 16;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = parent->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 16;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = parent->position->z.w.i;
        point = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 16;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        point->direction = direction;
        point->brightness = brightness;
        register_node(spawned, draw_linked_brightness_points);
        point->color = color;
    }
}

/* Decrement the record counter and set completion flags when it reaches zero. */
void tick_wave_effect_countdown(CountdownRecord *countdown) {
    wave_effect_update_flag = WAVE_PARTS_ACTIVE;
    countdown->ticks_left--;
    if (countdown->ticks_left <= 0) {
        NODE_MARK_REMOVE(countdown);
    }
}

/* Values of ParticleState.phase. */
enum WavePartPhase {
    /* Reveal the wave sprite and, for the target distortion, copy the target's appearance and hide it */
    WAVE_PART_REVEAL = 0,
    WAVE_PART_DRAW = 1, /* Draw the expanding impact or the wavering target copy each tick until its lifetime ends */
    WAVE_PART_DONE = 2, /* The wave ends, reveals the target again and signals completion to the spell */
};

/* Grows and fades the impact, advances its wave, draws it and removes it at its last frame. */
void update_expanding_wave_impact_effect(ParticleState *effect, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite) {
    GpuRectBuffer draw_area;
    SignedPair16 draw_pos;
    s32 frame;
    s32 peak_frame;
    s32 end_frame;
    s32 state;
    s32 next_state;
    s32 fade_in;
    s32 fade_out;
    s32 level_index;
    u16 angle;
    s16 next_angle;
    s32 scale_x;
    s32 scale_y;

    draw_area = wave_texture_rect;
    frame = effect->frame;
    peak_frame = effect->peak_frame;
    wave_effect_update_flag = WAVE_PARTS_ACTIVE;

    if (frame < peak_frame) {
        fade_in = (frame << 7) / peak_frame;
        sprite->scale_x += 0x50;
        sprite->scale_y += 0x50;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_in;
    } else {
        end_frame = effect->unk_02;
        fade_out = ((end_frame - frame) << 7) / (end_frame - peak_frame);
        scale_x = sprite->scale_x;
        scale_y = sprite->scale_y;
        scale_x += 0x50;
        scale_y += 0x50;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_out;
    }

    angle = effect->rotation_angle;
    next_angle = angle - 0x28;
    effect->rotation_angle = next_angle;
    if (next_angle < 0) {
        effect->rotation_angle = angle + 0xFD8;
    }

    if (effect->frame < 0x32) {
        for (level_index = 0; level_index < WAVE_LEVEL_COUNT; level_index++) {
            effect->levels[level_index] = 0x46;
        }
        state = effect->phase;
        effect->phase_step = 0x64;
    } else {
        state = effect->phase;
        effect->phase_step = 0x64;
    }
    next_state = (u16)effect->phase + 1;
    switch (state) {
    case WAVE_PART_REVEAL:
        effect->phase = next_state;
        sprite->flags &= ~SPRITE_HIDDEN;
        break;
    case WAVE_PART_DRAW:
        break;
    default:
        return;
    }

    draw_pos.x = draw_area.rect.x + (draw_area.rect.w >> 1);
    draw_pos.y = draw_area.rect.y + 60;
    draw_wave_sprite_in_draw_area(effect, effect->flash_state, &draw_area, &draw_pos, 1, 1);

    effect->frame++;
    if (effect->frame == effect->unk_02) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Updates a grayscale fade, advances its progress, and flags completion. */
void update_grayscale_fade(ParticleState *particle, s32 unused, SpriteFrameState *sprite) {
    s32 current;
    s32 target;
    s32 limit;
    s16 intensity;

    current = particle->frame;
    target = particle->peak_frame;
    wave_effect_update_flag = WAVE_PARTS_ACTIVE;

    if (current < target) {
        intensity = (current * 0x60) / target;
        sprite->color.c.b = intensity;
    } else {
        limit = particle->unk_02;
        intensity = ((limit - current) * 0x60) / (limit - target);
        sprite->color.c.b = intensity;
    }
    sprite->color.c.r = sprite->color.c.g = intensity;

    particle->frame++;
    if (particle->frame >= particle->unk_02) {
        NODE_MARK_REMOVE(particle);
    }
}

/* Draws a wavering copy of the target in its place, hiding the target's sprite until the wave ends. */
void animate_target_wave_distortion(ParticleState *wave, ObjectPosition *position, SpriteFrameState *sprite) {
    GpuRectBuffer origin;
    SignedPair16 anchor;
    s32 level_index;
    u8 level;
    u8 intensity;
    s16 frame;
    u16 effect_flags;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    ObjectPosition *target_position;
    u16 saved_scale_x;
    u16 saved_scale_y;
    s32 one;

    origin = wave_source_rect;
    wave_effect_update_flag = WAVE_PARTS_ACTIVE;
    wave->rotation_angle += 0xC8;

    if (wave->unk_02 < 0x32) {
        for (level_index = 0; level_index < WAVE_LEVEL_COUNT; level_index++) {
            wave->levels[level_index]++;
        }
    } else {
        for (level_index = 0; level_index < WAVE_LEVEL_COUNT; level_index++) {
            level = wave->levels[level_index];
            if (level != 0) {
                wave->levels[level_index] = level - 1;
            }
        }
    }

    frame = wave->unk_02;
    if (frame < 0x15) {
        intensity = (frame * 6) - 0x79;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    } else if (frame >= 0x50) {
        intensity = ((0x64 - frame) * 6) - 0x80;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    }

    wave->phase_step += 4;
    target = wave->target;
    target_position = NODE_HEADER(target)->position;
    target_sprite = NODE_HEADER(target)->sprite;
    position->x.v = target_position->x.v;
    position->y.v = target_position->y.v;
    position->z.v = target_position->z.v;

    switch (wave->phase) {
    case WAVE_PART_REVEAL:
        wave->phase++;
        effect_flags = sprite->flags & ~SPRITE_HIDDEN;
        sprite->flags = effect_flags;
        sprite->flags = effect_flags | (target_sprite->flags & (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        sprite->tpage_abr = target_sprite->tpage_abr;
        sprite->color.c.r = target_sprite->color.c.r;
        sprite->color.c.g = target_sprite->color.c.g;
        sprite->color.c.b = target_sprite->color.c.b;
        target_sprite->flags |= SPRITE_HIDDEN;
        break;
    case WAVE_PART_DRAW:
        break;
    default:
        return;
    }
    one = 1;
    anchor.x = origin.rect.x + (origin.rect.w >> 1);
    anchor.y = origin.rect.y + 72;
    saved_scale_x = target_sprite->scale_x;
    saved_scale_y = target_sprite->scale_y;
    sprite->scale_x = saved_scale_x;
    sprite->scale_y = target_sprite->scale_y;
    target_sprite->scale_x = target_sprite->scale_y = ONE;
    draw_wave_sprite_in_draw_area(wave, wave->target, &origin, &anchor, one, one);
    target_sprite->scale_x = saved_scale_x;
    target_sprite->scale_y = saved_scale_y;

    wave->unk_02++;
    if (wave->unk_02 >= 0x65) {
        wave->unk_02 = 0;
        wave->phase++;
        target_sprite->flags &= ~SPRITE_HIDDEN;
        wave->source->timed_wave_done = one;
        NODE_MARK_REMOVE(wave);
    }
}

typedef struct OutPair {
    SVECTOR attachment;
    GpuRectBuffer pair;
} OutPair;

/* SpellEffectHeader.phase of update_losleep_spell. */
enum WaveProjectilePhase {
    WAVE_PROJECTILE_BEGIN = 0,
    WAVE_PROJECTILE_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    WAVE_PROJECTILE_FLY = 2, /* to the target; without one, go to WAIT_PARTS over missing floor or when time runs out */
    WAVE_PROJECTILE_ARRIVE = 3, /* four ticks */
    WAVE_PROJECTILE_SPARKS = 4, /* sparks around the target for 80 ticks, then try to put it to sleep; ends 40 ticks later */
    WAVE_PROJECTILE_WAIT_WAVE = 5, /* wait until the target's wave distortion ends */
    WAVE_PROJECTILE_DELAY = 6, /* eleven ticks */
    WAVE_PROJECTILE_UNUSED = 7, /* nothing sets it */
    WAVE_PROJECTILE_WAIT_PARTS = 8, /* wait until no part is left, then remove */
};

/* Run a spell that flies to the target, covers it in waves and sparks, tries to put it to sleep and then removes
 * itself. */
void update_losleep_spell(ProjectileSelf *self, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *parent;
    ObjectNodeHeader *parent_base;
    ObjectPosition *target_pos;
    ObjectPosition *origin;
    OutPair launch_geometry;
    UnalignedDirectionSteps velocities;
    s32 state;

    ObjectNodeHeader *spawned_node;
    parent = self->effect.caster;
    velocities = wave_direction_steps;
    parent_base = NODE_HEADER(parent);
    state = self->effect.phase;
    origin = parent_base->position;
    switch (state) {
        s32 index;
        u32 spark_offset;
        ObjectPosition *spawned_position;
        s32 tile_delta;
        ParticleState *particle_state;
        s32 angle;
        s32 fixed_offset;

    case WAVE_PROJECTILE_BEGIN: {
        s32 packed_pos;
        s32 packed_size;
        DungeonParameters *ellipse_params;
        sprite->color.word = COLOR_NEUTRAL;
        packed_pos = 0x1400340;
        self->sprite_part = wave_projectile_sprite_source;
        packed_size = 0x400040;
        ellipse_params = &wave_projectile_ellipse_parameters;
        sprite->source = &self->sprite_part;
        self->direction = FACING_DIRECTION(parent->creature.facing);
        ellipse_params->center_color.c.r = COLOR_NEUTRAL_LEVEL;
        ellipse_params->center_color.c.g = COLOR_NEUTRAL_LEVEL;
        ellipse_params->center_color.c.b = COLOR_NEUTRAL_LEVEL;
        ellipse_params->outer_color.c.r = 4;
        ellipse_params->outer_color.c.g = 4;
        ellipse_params->outer_color.c.b = 4;
        launch_geometry.pair.words[0] = packed_pos;
        launch_geometry.pair.words[1] = packed_size;
        draw_textured_ellipse(ellipse_params, &launch_geometry.pair, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        wave_effect_update_flag = WAVE_PARTS_ACTIVE;
        self->effect.phase++;
    }

    /* fallthrough */
    case WAVE_PROJECTILE_AT_CASTER: {
        ActorRecord *target;
        SpriteFrameState *caster_sprite;
        s32 origin_z;
        s32 tile_distance;
        s32 caster_tile;

        if (get_sprite_attachment_vector(parent_base->sprite->source, parent_base->sprite, &launch_geometry.attachment,
                                         0) == NULL &&
            !(parent_base->sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        origin_z = (u16)origin->z.w.i;
        position->z.w.i = origin_z;
        if (!(parent_base->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += launch_geometry.attachment.vx;
            position->y.w.i += launch_geometry.attachment.vy;
            position->z.w.i += launch_geometry.attachment.vz;
        } else {
            position->z.w.i = origin_z - 64;
        }
        if (!(*self->effect.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        if (!(self->flags & PULSING_SPRITE_REGISTERED)) {
            register_node(NODE_HEADER(self), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.b = 0x20;
            sprite->color.c.r = 0x20;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->color.c.g = 0xE0;
            sprite->scale_x = sprite->scale_y = 2000;
            sprite->flags &= (~(SPRITE_FLIP_X | SPRITE_FLIP_Y));
            self->flags |= PULSING_SPRITE_REGISTERED;
            target = parent->creature.target;
        } else {
            target = parent->creature.target;
        }
        if (target != NULL) {
            target_pos = NODE_HEADER(target)->position;
            self->target_z = target_pos->z.w.i - (entity_height_offsets[target->creature.species] >> 1);
            caster_sprite = NODE_HEADER(parent)->sprite;
            self->tile_x = caster_sprite->tile_x +
                           dir_step_x[self->direction];
            self->tile_y = caster_sprite->tile_y +
                           dir_step_y[self->direction];
            tile_delta = parent->creature.target_tile_x;
            caster_tile = caster_sprite->tile_x;
            if (tile_delta != caster_tile) {
                tile_delta -= caster_tile;
            } else {
                tile_delta = parent->creature.target_tile_y;
                caster_tile = caster_sprite->tile_y;
                tile_delta -= caster_tile;
            }
            tile_distance = abs(tile_delta);
            self->frames_left = tile_distance * 2 - 1;
        } else {
            self->target_z = parent->creature.ground_height - 80;
            self->frames_left = 32;
        }
        position->velocity_x.v = velocities.entries[self->direction].x << 16;
        position->velocity_y.v = velocities.entries[self->direction].y << 16;
        position->velocity_z.v = ((self->target_z << 16) -
                                  position->z.v) /
                                 self->frames_left;
        self->timer = 0;
        self->shrinking = PULSE_EXPAND;
        self->pulse_ticks = 0;
        self->pulse_half_period = 5;
        self->pulse_step = 200;
        self->effect.phase++;
        self->frames_copy = self->frames_left;
        self->frames_squared = self->frames_left * self->frames_left;
        return;
    }

    case WAVE_PROJECTILE_FLY: {
        s32 random_bits;
        s32 over_gap;
        ObjectNodeHeader *flash;
        SpriteFrameState *spawned_sprite;
        ParticleState *flash_state;
        SpritePartTexture *animation;
        SpriteFrameState *impact_sprite;

        for (index = 0; index < 8; index++) {
            ObjectNodeHeader *emitter;
            s32 color;
            s32 intensity;
            random_bits = rand();
            emitter = NODE_HEADER(self);
            color = 0x40E020;
            intensity = (random_bits & 0xFF) | 0x80;
            create_random_jitter_child(emitter, self->direction, color, intensity, 0, 0, 0);
        }
        over_gap = is_over_floor_gap_without_target(position->x.w.i, position->y.w.i,
                                                    position->z.w.i, parent->creature.target);
        if (over_gap != 0) {
            self->effect.phase = WAVE_PROJECTILE_WAIT_PARTS;
            self->timer = 0;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            return;
        }
        angle = sprite->angle_z;
        angle += ANGLE_QUARTER_TURN;
        if (angle > ANGLE_FULL_TURN) {
            angle -= ANGLE_FULL_TURN;
        }
        sprite->angle_z = angle;
        if (self->shrinking == PULSE_EXPAND) {
            sprite->scale_x += self->pulse_step;
            sprite->scale_y += self->pulse_step;
        } else {
            sprite->scale_x -= self->pulse_step;
            sprite->scale_y -= self->pulse_step;
        }
        self->pulse_ticks++;
        if (self->pulse_ticks >= self->pulse_half_period) {
            self->pulse_ticks = 0;
            self->shrinking ^= PULSE_SHRINK;
        }
        self->frames_left--;
        if (self->frames_left <= 0) {
            if (parent->creature.target != NULL) {
                self->effect.phase = WAVE_PROJECTILE_ARRIVE;
                self->timer = 0;
                target_pos = NODE_HEADER(parent->creature.target)->position;
                position->x.w.i = target_pos->x.w.i;
                position->y.w.i = target_pos->y.w.i;
                position->z.w.i = target_pos->z.w.i -
                                  entity_height_offsets[parent->creature.target->creature.species];
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                flash = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (flash != NULL) {
                    CountdownRecord *countdown = NODE_BODY(flash);
                    countdown->ticks_left = 120;
                    flash->update_callback = tick_wave_effect_countdown;
                    register_node(flash, project_sprite_chain);
                    spawned_sprite = flash->sprite;
                    spawned_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    spawned_sprite->tpage_abr = 0;
                    spawned_sprite->depth_bias = 0;
                    spawned_sprite->flags |= SPRITE_HIDDEN;
                    target_pos = NODE_HEADER(parent->creature.target)->position;
                    spawned_position = flash->position;
                    spawned_position->x.v = target_pos->x.v;
                    spawned_position->y.v = target_pos->y.v;
                    spawned_position->z.v = target_pos->z.v;
                    spawned_sprite = flash->sprite;
                    spawned_sprite->scale_x = spawned_sprite->scale_y = ONE;
                    spawned_sprite->color.c.r = spawned_sprite->color.c.g = spawned_sprite->color.c.b =
                        COLOR_NEUTRAL_LEVEL;
                    flash_state = NODE_BODY(flash);
                    flash_state->anim = wave_target_flash_sprite_source;
                    spawned_sprite->source = &flash_state->anim;
                }
                spawned_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (spawned_node != NULL) {
                    particle_state = NODE_BODY(spawned_node);
                    particle_state->unk_02 = 80;
                    particle_state->peak_frame = 20;
                    particle_state->frame = 0;
                    particle_state->parent = parent;
                    particle_state->target = parent->creature.target;
                    particle_state->source = self;
                    flash_state = NODE_BODY(flash);
                    particle_state->flash_state = flash_state;
                    for (index = 0; index < WAVE_LEVEL_COUNT; index++) {
                        particle_state->levels[index] = 0;
                    }
                    particle_state->phase_step = 0;
                    spawned_node->update_callback = update_expanding_wave_impact_effect;
                    register_node(spawned_node, project_sprite_chain);
                    impact_sprite = spawned_node->sprite;
                    impact_sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    impact_sprite->tpage_abr = BLEND_ADD_QUARTER;
                    impact_sprite->depth_bias = 6;
                    impact_sprite->flags |= SPRITE_HIDDEN;
                    spawned_position = spawned_node->position;
                    spawned_position->x.v = position->x.v;
                    spawned_position->y.v = position->y.v;
                    spawned_position->z.v = position->z.v + 0x400000;
                    impact_sprite = spawned_node->sprite;
                    impact_sprite->scale_x = ONE * 2;
                    impact_sprite->scale_y = ONE * 3 / 2;
                    impact_sprite->color.c.r = impact_sprite->color.c.g = impact_sprite->color.c.b = 0;
                    particle_state->anim = wave_projectile_impact_sprite_source;
                    animation = &particle_state->anim;
                    impact_sprite->source = animation;
                }
            } else {
                self->effect.phase = WAVE_PROJECTILE_WAIT_PARTS;
                self->timer = 0;
            }
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            sprite->scale_y = 0;
            sprite->scale_x = 0;
            return;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        return;
    }

    case WAVE_PROJECTILE_ARRIVE: {
        s16 ticks;
        SpriteFrameState *wave_sprite;
        s32 render_flags;

        ticks = ++self->timer;
        if (ticks != 4) {
            return;
        }
        spawned_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (spawned_node != NULL) {
            particle_state = NODE_BODY(spawned_node);
            particle_state->parent = parent;
            particle_state->target = parent->creature.target;
            particle_state->source = self;
            for (index = 0; index < WAVE_LEVEL_COUNT; index++) {
                particle_state->levels[index] = 0;
            }
            particle_state->phase_step = 0;
            spawned_node->update_callback = animate_target_wave_distortion;
            register_node(spawned_node, project_sprite_chain);
            wave_sprite = spawned_node->sprite;
            render_flags = wave_sprite->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            wave_sprite->flags = render_flags;
            wave_sprite->tpage_abr = BLEND_ADD;
            wave_sprite->flags = render_flags | SPRITE_HIDDEN;
            target_pos = NODE_HEADER(parent->creature.target)->position;
            spawned_position = spawned_node->position;
            spawned_position->x.v = target_pos->x.v;
            spawned_position->y.v = target_pos->y.v;
            spawned_position->z.v = target_pos->z.v;
            wave_sprite = spawned_node->sprite;
            wave_sprite->scale_x = wave_sprite->scale_y = ONE;
            wave_sprite->color.c.r = wave_sprite->color.c.g = wave_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            particle_state->anim = wave_target_hit_sprite_source;
            wave_sprite->source = &particle_state->anim;
        }
        if (self->timer != 4) {
            return;
        }
        self->effect.phase = WAVE_PROJECTILE_SPARKS;
        self->timer = 0;
        self->timed_wave_done = 0;
        return;
    }

    case WAVE_PROJECTILE_SPARKS: {
        s16 ticks;
        SpriteFrameState *spark_sprite;
        SpriteFrameState *target_sprite;
        s32 random_bonus;
        s32 amount;
        s32 offset_size;
        s32 height_random;
        s32 offset_sign;
        s16 chance;
        s32 power_bonus;

        ticks = ++self->timer;
        if ((ticks & 3) == 0 && ticks < 80) {
            spawned_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (spawned_node != NULL) {
                particle_state = NODE_BODY(spawned_node);
                particle_state->unk_02 = 20;
                particle_state->peak_frame = 10;
                particle_state->frame = 0;
                spawned_node->update_callback = update_grayscale_fade;
                register_node(spawned_node, project_sprite_chain);
                spark_sprite = spawned_node->sprite;
                spark_sprite->tpage_abr = BLEND_ADD;
                spark_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                target_pos = NODE_HEADER(parent->creature.target)->position;
                spawned_position = spawned_node->position;
                offset_size = rand();
                offset_sign = choose_random_sign();
                offset_size &= 0x1F;
                offset_size += 16;
                spark_offset = offset_size * offset_sign;
                fixed_offset = spark_offset << 16;
                spawned_position->x.v = target_pos->x.v + fixed_offset;
                offset_size = rand();
                offset_sign = choose_random_sign();
                offset_size &= 0x1F;
                offset_size += 16;
                spark_offset = offset_size * offset_sign;
                fixed_offset = spark_offset << 16;
                spawned_position->y.v = target_pos->y.v + fixed_offset;
                height_random = rand();
                spawned_position->z.v = target_pos->z.v -
                                        (entity_height_offsets[parent->creature.target->creature.species] << 15) -
                                        ((height_random & 0x1F) << 16);
                spark_sprite = spawned_node->sprite;
                target_sprite = NODE_HEADER(parent->creature.target)->sprite;
                spark_sprite->scale_x = target_sprite->scale_x >> 1;
                spark_sprite->scale_y = target_sprite->scale_y >> 1;
                spark_sprite->color.c.r = spark_sprite->color.c.g = spark_sprite->color.c.b = 0;
                particle_state->anim = wave_target_hit_sprite_source;
                spark_sprite->source = &particle_state->anim;
            }
        }
        if (self->timer == 80) {
            if (try_reflect_spell_with_mirror(parent->creature.target, ACTOR_ELEMENT_WIND, parent) == 0) {
                random_bonus = generate_random_value();
                power_bonus = self->effect.variant >> 2;
                random_bonus = (random_bonus & 3) + 4;
                amount = power_bonus + random_bonus;
                if (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) {
                    chance = SLEEP_CHANCE_MAGIC_BALL;
                } else {
                    chance = SLEEP_CHANCE_SPELL;
                }
                try_apply_sleep_effect(parent->creature.target, chance, amount);
            }
        }
        if (self->timer < 120) {
            return;
        }
        self->effect.phase++;
        self->timer = 0;
        return;
    }

    case WAVE_PROJECTILE_WAIT_WAVE:
        if (self->timed_wave_done == 0) {
            return;
        }

        self->effect.phase++;
        self->timer = 0;
        return;

    case WAVE_PROJECTILE_DELAY: {
        s16 ticks;
        ticks = ++self->timer;
        if (ticks < 11) {
            return;
        }
        self->effect.phase = WAVE_PROJECTILE_WAIT_PARTS;
        self->timer = 30;
        return;
    }

    case WAVE_PROJECTILE_WAIT_PARTS: {
        s16 ticks;
        s32 effect_active;
        ticks = self->timer++;
        if ((s16)(ticks + 1) < 31) {
            return;
        }
        effect_active = wave_effect_update_flag;
        self->timer = ticks;
        if (effect_active == WAVE_PARTS_IDLE) {
            g_dungeon_status.active_actor = NULL;
            (NODE_HEADER(self)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        wave_effect_update_flag = WAVE_PARTS_IDLE;
        return;
    }

    case WAVE_PROJECTILE_UNUSED:
    default:
        return;
    }
}
