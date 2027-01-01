/* Draw targeting markers, tile highlights and particle effects for the dungeon. */
#include "shared/item_ids.h"
#include "engine/scene.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/mesh.h"
#include "shared/vec3s.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/actor_linked_particle.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "shared/object_node.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/node/allocation.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/system.h"
#include "slus.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "engine/menu.h"

#include "sdk/rand.h"
#include "sdk/libgpu_packets.h"
struct ObjectPosition;
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "shared/monster_ids.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/screen/timed_tile_effect.h"
#include "dungeon/effect/dispatch.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "dungeon/item/familiar_restore_sprite_data.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "dungeon/monster/troll/troll_moves_and_attack.h"
#include "slus/menu_effect_sprite_entries.h"
#include "dungeon/player.h"
#include "dungeon/effect.h"
#include "dungeon/item.h"
#include "dungeon/item/position.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "shared/dungeon_status.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity_objects.h"
#include "shared/entity_height_offsets.h"
#include "shared/def_table.h"
#include "shared/dir_step.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_action_flags.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"
#include "engine/node.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "town/player/overlay_height_data.h"

#define SCROLL_STRIP_ROW_MASK 0x1F

enum ItemTargetPart {
    ITEM_PART_ICON = 0,
    ITEM_PART_OVERLAY = 1,
    ITEM_PART_GROUND = 2,
};

#define ITEM_TARGET_SPIN_MASK 0x1F
#define ITEM_TARGET_PART_COUNT 3
#define ACTOR_POINTS_DRAW_COUNT 32
#define ACTOR_POINTS_STORAGE_COUNT 0x40
#define TARGET_SELECTOR_LABEL_STYLE 0x209

typedef StripScreenPoint Position;

/* Draw at the rectangle center and optionally emit a filled rectangle. */
void draw_textured_ellipse(struct DungeonParameters *parameters, GpuRectBuffer *rect, u16 fill_rect,
                           u16 draw_mode) {
    GpuContext *initial_state;
    GpuContext *active_state;
    GpuContext **state_slot = &g_game_work.draw_buffer;
    u32 *draw_list;
    DR_AREA *command_cursor;
    EllipseFillPacket *fill_packet;
    Position center;
    s32 center_y;
    s32 packet_y;
    s16 lower_buffer;

    initial_state = g_game_work.draw_buffer;
    lower_buffer = initial_state != upper_draw_context ? 1 : 0;
    draw_list = &initial_state->orderTag[GPU_ORDER_BEFORE_SCENE];
    command_cursor = initial_state->packetCursor;
    initial_state->packetCursor += DR_AREA_BYTES;
    SetDrawArea(command_cursor, &g_game_work.draw_buffer->draw.clip);
    AddPrim(draw_list, command_cursor);

    center.x = rect->rect.x + (rect->rect.w >> 1);
    center_y = rect->rect.y + (rect->rect.h >> 1);
    if (lower_buffer) {
        center_y -= OVERLAY_BUFFER_HEIGHT;
    }
    center.y = center_y;
    draw_textured_ellipse_segments(&center, parameters, draw_list, draw_mode);

    if (fill_rect != ELLIPSE_KEEP_RECT) {
        active_state = g_game_work.draw_buffer;
        fill_packet = active_state->packetCursor;
        active_state->packetCursor = fill_packet + 1;
        fill_packet->command = 0x60000000;
        fill_packet->length = GPU_TILE_LENGTH;
        fill_packet->x = rect->rect.x;
        packet_y = rect->rect.y;
        if (lower_buffer) {
            packet_y -= OVERLAY_BUFFER_HEIGHT;
        }
        fill_packet->y = packet_y;
        fill_packet->size = rect->words[1];
        AddPrim(draw_list, fill_packet);
    }

    active_state = *state_slot;
    command_cursor = active_state->packetCursor;
    active_state->packetCursor += DR_AREA_BYTES;
    SetDrawArea(command_cursor, &rect->rect);
    AddPrim(draw_list, command_cursor);
}

/* Emit textured ellipse segments around the given position. */
void draw_textured_ellipse_segments(struct StripScreenPoint *position, DungeonParameters *parameters,
                                    u32 *ordering_entry, s32 blend_mode) {
    SpriteQuadScratch *scratch;
    POLY_GT4 *quad;
    s32 segment;
    s32 blend;
    GameWork *game_work = &g_game_work;
    s32 texture_page;

    quad = game_work->draw_buffer->packetCursor;
    scratch = SPRITE_SCRATCH;
    scratch->vertices[0].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[1].vx = position->x + parameters->radius_x;
    scratch->vertices[1].vy = position->y;
    scratch->uv_u_start = parameters->tex_u;
    scratch->uv_v_start = parameters->tex_v;
    scratch->uv_u_extent = parameters->tex_width;
    scratch->uv_v_extent = parameters->tex_height;
    for (segment = 0; segment < parameters->segment_count;) {
        /* BYTES: Copying the point by member changes the compiled unit. */
        *(s32 *)&scratch->vertices[0].vx = *(s32 *)&scratch->vertices[1].vx;
        quad->u0 = quad->u1 = scratch->uv_u_start + (scratch->uv_u_extent >> 1);
        quad->v0 = quad->v1 = scratch->uv_v_start + (scratch->uv_v_extent >> 1);
        quad->u3 =
            quad->u0 + ((scratch->uv_u_extent * rcos(segment * ANGLE_FULL_TURN / parameters->segment_count)) >> 13);
        quad->v3 =
            quad->v0 + ((scratch->uv_v_extent * rsin(segment * ANGLE_FULL_TURN / parameters->segment_count)) >> 13);
        segment++;
        scratch->vertices[1].vx =
            position->x + ((parameters->radius_x * rcos(segment * ANGLE_FULL_TURN / parameters->segment_count)) >> 12);
        scratch->vertices[1].vy =
            position->y + ((parameters->radius_y * rsin(segment * ANGLE_FULL_TURN / parameters->segment_count)) >> 12);
        /* BYTES: Storing the point by member changes the compiled unit. */
        *(s32 *)&quad->x0 = *(s32 *)&quad->x1 = *(s32 *)position;
        /* BYTES: Storing the point by member changes the compiled unit. */
        *(s32 *)&quad->x2 = *(s32 *)&scratch->vertices[1].vx;
        /* BYTES: Storing the point by member changes the compiled unit. */
        *(s32 *)&quad->x3 = *(s32 *)&scratch->vertices[0].vx;
        quad->u2 =
            quad->u0 + ((scratch->uv_u_extent * rcos(segment * ANGLE_FULL_TURN / parameters->segment_count)) >> 13);
        quad->v2 =
            quad->v0 + ((scratch->uv_v_extent * rsin(segment * ANGLE_FULL_TURN / parameters->segment_count)) >> 13);
        quad->clut = parameters->clut;
        blend = blend_mode & 0xFFFF;
        texture_page = parameters->tpage;
        quad->tpage = texture_page;
        if (blend != ELLIPSE_OPAQUE) {
            quad->tpage = (texture_page & ~BLEND_MASK) | ((blend - 1) << TPAGE_BLEND_SHIFT);
        }
        /* BYTES: Storing the color by member changes the compiled unit. */
        *(s32 *)&quad->r0 = parameters->center_color.word;
        /* BYTES: Storing the color by member changes the compiled unit. */
        *(s32 *)&quad->r1 = parameters->center_color.word;
        /* BYTES: Storing the color by member changes the compiled unit. */
        *(s32 *)&quad->r2 = parameters->outer_color.word;
        /* BYTES: Storing the color by member changes the compiled unit. */
        *(s32 *)&quad->r3 = parameters->outer_color.word;
        SetPolyGT4(quad);
        if (blend != ELLIPSE_OPAQUE) {
            quad->code |= GPU_CODE_SEMI_TRANS;
        }
        AddPrim(ordering_entry, quad);
        quad++;
    }
    game_work->draw_buffer->packetCursor = quad;
}

/* ArcingEffectBody.phase controls the flight of the sprite that leaves a shrinking trail. */
enum ArcTrailPhase {
    ARC_TRAIL_SETUP = 0, /* Set the sprite color, scale and blending and register it for drawing */
    ARC_TRAIL_WAIT_RELEASE = 1, /* Stay at the source until the launch flag is set */
    ARC_TRAIL_FLY = 2, /* Travel to the target in nine steps and leave shrinking trail segments */
    ARC_TRAIL_FINISHED = 3, /* The sprite awaits removal whether or not the arrival flash could be allocated */
};

/* Follows the source position, then moves along an arc to the target and marks completion. */
void update_arcing_effect(ArcingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR delta;
    s32 target_pos[3];
    TrailPoint current_pos;
    SpriteFrameState *source;
    ObjectPosition *anchor;
    s32 object_flags;
    s32 start_x;
    s32 start_y;
    s32 start_z;

    switch (effect->phase) {
    case ARC_TRAIL_SETUP:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(NODE_HEADER(effect), project_sprite_chain);
        effect->phase++;
        /* fallthrough */
    case ARC_TRAIL_WAIT_RELEASE:
        source = effect->source_node->sprite;
        if ((source->flags & SPRITE_OFFSCREEN) ||
            get_sprite_attachment_offset(source->source, source, &delta, 0) != NULL) {
            anchor = effect->source_node->position;
            position->x.w.i = anchor->x.w.i;
            position->y.w.i = anchor->y.w.i;
            position->z.w.i = anchor->z.w.i;
            if (!(source->flags & SPRITE_OFFSCREEN)) {
                position->x.w.i += delta.vx;
                position->y.w.i += delta.vy;
                position->z.w.i += delta.vz;
            } else {
                position->z.w.i -= 32;
            }
        }
        if (*effect->launch_flags & ACTION_SPELL_RELEASED) {
            effect->arc_steps = 9;
            effect->phase++;
        }
        break;
    case ARC_TRAIL_FLY:
        anchor = effect->target_node->position;
        start_x = position->x.w.i;
        start_y = position->y.w.i;
        start_z = position->z.w.i;
        target_pos[0] = anchor->x.v;
        target_pos[1] = anchor->y.v;
        target_pos[2] = (effect->target_height - 0x50) << 16;
        if (get_sprite_attachment_offset(actor_direction_sprites[VIEW_DIRECTION(primary_actor_record->creature.facing)],
                                         effect->target_node->sprite, &delta, 0) != NULL) {
            target_pos[0] += delta.vx << 16;
            target_pos[1] += delta.vy << 16;
            target_pos[2] += delta.vz << 16;
        }
        position->x.v += (target_pos[0] - position->x.v) / effect->arc_steps;
        position->y.v += (target_pos[1] - position->y.v) / effect->arc_steps;
        position->z.v += (target_pos[2] - position->z.v) / effect->arc_steps - (rsin(effect->arc_steps * 170) << 7);
        current_pos.x = position->x.w.i;
        current_pos.y = position->y.w.i;
        current_pos.z = position->z.w.i;
        create_shrinking_trail_segment(&NODE_HEADER(effect)->next, start_x, start_y, start_z, &current_pos,
                                       effect->trail_source, TRAIL_BLEND_ADD_QUARTER, ONE, 1);
        if (--effect->arc_steps > 0) {
            break;
        }
        position->x.v = target_pos[0];
        position->y.v = target_pos[1];
        position->z.v = target_pos[2];
        spawn_blinking_sprite_flash(position->x.w.i, position->y.w.i, position->z.w.i);
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flags = object_flag_block.flags;
        effect->phase++;
        object_flag_block.flags = object_flags | OBJECT_REMOVE_PENDING;
        return;
    }
    effect->elapsed_ticks++;
}

/* Create an object with default child and tail data when none are supplied. */
void create_arcing_sprite_with_trail(ObjectNodeHeader *owner, u16 *launch_flags, SpritePartCommand *sprite_source,
                                     SpritePartCommand *tail) {
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    ObjectNodeHeader *target_node;
    ArcingEffectBody *effect;
    ActorRecord *primary_actor;

    object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        sprite = object->sprite;
        object->update_callback = update_arcing_effect;

        if (sprite_source != NULL) {
            sprite->source = sprite_source;
        } else {
            sprite->source = arcing_effect_default_commands;
        }

        sprite->tpage_abr = BLEND_ADD_QUARTER;
        effect = NODE_BODY(object);

        if (tail != NULL) {
            effect->trail_source = tail;
        } else {
            effect->trail_source = arcing_effect_default_commands;
        }
        target_node = &scene_object_list_anchor;
        primary_actor = primary_actor_record;
        effect->source_node = owner;
        effect->target_node = target_node;
        effect->target_height = primary_actor->creature.ground_height;
        effect->launch_flags = launch_flags;
    }
}

/* Count down the effect, alternating its shade until marking it finished. */
void update_blinking_sprite_flash(BlinkingFlashBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 ticks_left;

    ticks_left = body->ticks_left - 1;
    body->ticks_left = ticks_left;
    if (ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
        return;
    }
    if (ticks_left & 1) {
        s8 shade = (((ticks_left << 16) >> 16) << 3) | 0x20;
        sprite->color.c.r = shade;
        sprite->color.c.b = shade;
        sprite->color.c.g = shade;
        return;
    }
    sprite->color.word = 0x00101010;
}

/* Create and initialize an effect at the given position. */
void spawn_blinking_sprite_flash(s32 x, s32 y, s32 z) {
    ObjectNodeHeader *effect;
    BlinkingFlashBody *flash;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = update_blinking_sprite_flash;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        sprite = effect->sprite;
        sprite->source = &visual_object_sprite_data;
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        flash = NODE_BODY(effect);
        flash->ticks_left = 6;
    }
}

/* Attenuates an effect and sets object and global flags when its byte level reaches zero. */
void attenuate_effect_scale_and_brightness(AttenuatingTrailBody *body, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite) {
    u16 magnitude;
    u8 level;
    ObjectFlagBlock *state_flags = &object_flag_block;

    magnitude = sprite->scale_y;
    magnitude -= (magnitude * body->decay_rate) / 24;
    sprite->scale_x = sprite->scale_y = magnitude;
    level = sprite->color.c.b - (body->decay_rate * 8);
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = level;
    if (!level) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        state_flags->flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Create a trail segment between the two given points, under the given list node, that
 * attenuate_effect_scale_and_brightness shrinks and dims at the given rate. */
void create_shrinking_trail_segment(ObjectNodeHeader **list_head, s32 start_x, s32 start_y, s32 start_z,
                                    TrailPoint *end_point, SpritePartCommand *trail_source, s16 blend_mode, s32 scale,
                                    s16 decay_rate) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    AttenuatingTrailBody *trail;
    ObjectPosition *position;
    u16 input_z;
    s32 mode;

    object = alloc_list_node(NODE_WITH_SPRITE, list_head);
    if (object != NULL) {
        object->update_callback = attenuate_effect_scale_and_brightness;
        register_node(object, draw_linked_segment_aligned_quads);
        position = object->position;
        position->x.w.i = end_point->x;
        position->y.w.i = end_point->y;
        input_z = end_point->z;
        position->velocity_x.w.i = start_x;
        position->velocity_y.w.i = start_y;
        position->velocity_z.w.i = start_z;
        position->z.w.i = input_z;
        sprite = object->sprite;
        sprite->source = trail_source;
        sprite->scale_x = sprite->scale_y = scale;
        sprite->color.word = COLOR_NEUTRAL;
        mode = blend_mode;
        if (mode != TRAIL_BLEND_OPAQUE) {
            sprite->tpage_abr = (mode - 1) << TPAGE_BLEND_SHIFT;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        }
        trail = NODE_BODY(object);
        trail->decay_rate = decay_rate;
    }
}

/* Queue a clipped sprite with an optional black background, adjusting Y for the active buffer. */
void draw_transformed_sprite_with_clip_rect(void *body, void *clip_rect, void *screen_pos, s32 clear_bg,
                                            s16 priority_mode) {
    GpuContext **context_slot;
    Position draw_pos;
    Position *origin = screen_pos;
    GpuRectBuffer *bounds = clip_rect;
    GpuContext *context;
    RECT *clip;
    u32 *ordering_table;
    DR_AREA *area_packet;
    u16 saved_clear_bg;
    s16 shift_y;
    s32 y;

    context = g_game_work.draw_buffer;
    saved_clear_bg = clear_bg;
    shift_y = context != upper_draw_context;
    area_packet = context->packetCursor;
    ordering_table = &context->orderTag[GPU_ORDER_BEFORE_SCENE];
    context->packetCursor = area_packet + 1;
    clip = &g_game_work.draw_buffer->draw.clip;
    SetDrawArea(area_packet, clip);
    AddPrim(ordering_table, area_packet);

    draw_pos.x = origin->x;
    y = origin->y;

    if (shift_y) {
        y -= OVERLAY_BUFFER_HEIGHT;
    }
    context_slot = &g_game_work.draw_buffer;
    draw_pos.y = y;
    draw_transformed_sprite_parts(&draw_pos, body, ordering_table, priority_mode);

    if (saved_clear_bg != CLIP_KEEP_BACKGROUND) {
        EllipseFillPacket *clear_packet;

        context = *context_slot;
        clear_packet = context->packetCursor;
        context->packetCursor = clear_packet + 1;
        clear_packet->command = 0x60000000;
        clear_packet->length = GPU_TILE_LENGTH;
        clear_packet->x = bounds->rect.x;
        y = bounds->rect.y;
        if (shift_y) {
            y -= OVERLAY_BUFFER_HEIGHT;
        }
        clear_packet->y = y;
        clear_packet->size = bounds->words[1];
        AddPrim(ordering_table, clear_packet);
    }

    context = *context_slot;
    area_packet = context->packetCursor;
    context->packetCursor = area_packet + 1;
    SetDrawArea(area_packet, clip_rect);
    AddPrim(ordering_table, area_packet);
}

/* Build transformed textured quads from sprite parts and append them to the draw list. */
void draw_transformed_sprite_parts(struct StripScreenPoint *position, void *body, u32 *ordering_table,
                                   s16 set_priority_pair) {
    s16 pivot_x;
    s16 pivot_y;
    SpritePartCallback callback;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    SpriteFrameState *sprite = NODE_HEADER(body)->sprite;
    ObjectPosition *object_position = NODE_HEADER(body)->position;
    GpuContext *draw_ctx = g_game_work.draw_buffer;
    SpritePartCommand *part = sprite->source;
    GpuContext **draw_buffer_slot = &g_game_work.draw_buffer;
    SpriteQuadPacket *packet;
    PriorityAndQuad *priority_block;

    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz =
        scratch->vertices[3].vz = 0;
    packet = draw_ctx->packetCursor;
    priority_block = draw_ctx->packetCursor;
    scratch->ordering_table = ordering_table;
    scratch->sort_depth = 0;
    if (set_priority_pair != CLIP_KEEP_PRIORITY) {
        SetPriority(&priority_block->priority, 0, 0);
        AddPrim(scratch->ordering_table, &priority_block->priority);
        packet = &priority_block->quad;
    }
    PushMatrix();

    scratch->position.vx = position->x;
    scratch->position.vy = position->y;
    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = ONE;

    /* Keep the signed pivot for translation when saving the unsigned extents. */
    pivot_x = sprite->offset_x;
    scratch->extent_x = pivot_x;
    pivot_y = sprite->offset_y;
    scratch->extent_y = pivot_y;
    scratch->translation.vx = scratch->position.vx + pivot_x;
    scratch->translation.vy = scratch->position.vy + pivot_y;
    scratch->translation.vz = 0;

    TransMatrix(&scratch->matrix_50, &scratch->translation);
    RotMatrix((SVECTOR *)&sprite->angle_x, &scratch->matrix_50);
    ScaleMatrix(&scratch->matrix_50, &scratch->input);
    SetRotMatrix(&scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    scratch->sprite_flags = sprite->flags;

    do {
        scratch = SPRITE_SCRATCH;
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            s32 clut;
            s32 sprite_clut;
            s32 blend_override;
            s32 part_code;
            s32 draw_flags;
            s16 x_edge;
            s16 y_edge;
            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;

            if (((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) != 0) {
                x_edge = -part->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = x_edge;
                x_edge -= scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = x_edge;
            } else {
                x_edge = part->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = x_edge;
                x_edge += scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = x_edge;
            }

            if (((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) != 0) {
                y_edge = -part->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = y_edge;
                y_edge -= scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = y_edge;
            } else {
                y_edge = part->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = y_edge;
                y_edge += scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = y_edge;
            }

            RotTransSV(&scratch->vertices[0], &scratch->rotated[0].vector, &scratch->gte_flag);
            RotTransSV(&scratch->vertices[1], &scratch->rotated[1].vector, &scratch->gte_flag);
            RotTransSV(&scratch->vertices[2], &scratch->rotated[2].vector, &scratch->gte_flag);
            RotTransSV(&scratch->vertices[3], &scratch->rotated[3].vector, &scratch->gte_flag);

            packet->xy0.word = scratch->rotated[0].packed.xy;
            packet->xy1.word = scratch->rotated[1].packed.xy;
            packet->xy2.word = scratch->rotated[2].packed.xy;
            packet->xy3.word = scratch->rotated[3].packed.xy;
            packet->tag.len = GPU_POLY_FT4_LENGTH;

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

            sprite_clut = sprite->clut;
            if (sprite_clut != 0) {
                if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                    packet->tex0.halves.attr = sprite_clut;
                } else {
                    clut = part->clut;
                    packet->tex0.halves.attr = sprite_clut + clut;
                }
            } else {
                clut = part->clut;
                packet->tex0.halves.attr = clut;
            }

            packet->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
            packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;

            blend_override = sprite->tpage_abr;
            if (blend_override != 0) {
                packet->tex1.halves.attr = blend_override + (part->tpage & ~BLEND_MASK);
            } else {
                packet->tex1.halves.attr = part->tpage;
            }

            packet->tex2.halves.uv = scratch->uv_v_extent | scratch->uv_u_start;
            packet->tex3.halves.uv = scratch->uv_v_extent | scratch->uv_u_extent;
            if (packet->xy0.parts.x > packet->xy3.parts.x) {
                u8 edge_u = packet->tex3.bytes.u;
                packet->tex3.bytes.u = edge_u + 0xFF;
                packet->tex1.bytes.u = edge_u;
            }
            if (packet->xy0.parts.y > packet->xy3.parts.y) {
                u8 edge_v = packet->tex3.bytes.v;
                packet->tex3.bytes.v = edge_v + 0xFF;
                packet->tex2.bytes.v = edge_v;
            }

            part_code = part->code;
            sprite->color.c.cd = part_code;
            draw_flags = scratch->sprite_flags;
            if (draw_flags & SPRITE_SET_SEMI_TRANS) {
                if (draw_flags & SPRITE_SEMI_TRANS) {
                    sprite->color.c.cd = part_code | GPU_CODE_SEMI_TRANS;
                } else {
                    sprite->color.c.cd = part_code & ~GPU_CODE_SEMI_TRANS;
                }
            }

            packet->color.word = sprite->color.word;
            AddPrim(scratch->ordering_table, packet);
            packet++;

        } else {
            callback = part->data.callback;
            if (callback != NULL) {
                SpriteQuadPacket *part_or_packet;
                part_or_packet = callback(body, object_position, sprite, part, packet);
                if (SPRITE_PART_IS_JUMP(part_or_packet)) {
                    part = SPRITE_PART_JUMP_TARGET(part_or_packet);
                } else {
                    packet = part_or_packet;
                }
            }
        }

        if ((s8)part++->flags < 0) {
            break;
        }
    } while (1);
    if (set_priority_pair != CLIP_KEEP_PRIORITY) {
        /* Each callback can return a new cursor. Only the priority packet
         * is written here. The quad member marks the next free address. */
        priority_block = (PriorityAndQuad *)packet;
        SetPriority(&priority_block->priority, 0, 1);
        AddPrim(scratch->ordering_table, &priority_block->priority);
        packet = &priority_block->quad;
    }
    PopMatrix();
    (*draw_buffer_slot)->packetCursor = packet;
}

/* FamiliarMarkerWork.phase controls how the selection marker follows its target. */
enum FamiliarMarkerPhase {
    FAMILIAR_MARKER_TRACK = 0, /* Grow the marker and follow the selected familiar */
    FAMILIAR_MARKER_RETURN = 1, /* Shrink as the marker moves back to the player, then remove it */
};

/* Updates a target marker's position, scale, color, and rotation. */
void update_familiar_selection_marker(FamiliarMarkerWork *marker, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *tracked_target_2;
    ActorRecord *target;
    ObjectPosition *target_pos;

    if (marker->phase == FAMILIAR_MARKER_TRACK) {
        ActorRecord *tracked_target = *marker->target;
        if (tracked_target != NULL) {
            if (screen_effect_target[0] != tracked_target) {
                play_sound_if_enabled(AUDIO_CURSOR_SLIDE);
                marker->frames_left = 4;
                screen_effect_target[0] = *marker->target;
            }
        } else {
            ActorRecord *fallback_target;
            u16 phase;
            marker->frames_left = 4;
            fallback_target = &dungeon_player_actor->actor;
            phase = marker->phase;
            screen_effect_target[0] = fallback_target;
            marker->phase = phase + 1;
        }
        if (sprite->scale_x < ONE) {
            u16 next_scale = sprite->scale_y + 0x200;
            sprite->scale_x = sprite->scale_y = next_scale;
            if (next_scale >= 0x1001) {
                sprite->scale_x = sprite->scale_y = ONE;
            }
        }
    } else {
        s16 frames_left = marker->frames_left;
        if (frames_left != 0) {
            u16 scale = sprite->scale_y;
            u16 next_scale = scale - scale / frames_left;
            sprite->scale_x = sprite->scale_y = next_scale;
        } else {
            sprite->scale_x = sprite->scale_y = 0;
        }
    }

    tracked_target_2 = *marker->target;
    if (tracked_target_2 == NULL) {
        sprite->color.word = COLOR_NEUTRAL;
    } else if (tracked_target_2 == dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_RED]) {
        sprite->color.word = 0x101080;
    } else {
        sprite->color.word = 0x801010;
    }
    target = screen_effect_target[0];
    target_pos = NODE_HEADER(target)->position;
    if (marker->frames_left != 0) {
        position->x.v += (target_pos->x.v - position->x.v) / marker->frames_left;
        position->y.v += (target_pos->y.v - position->y.v) / marker->frames_left;
        position->z.v += ((target->creature.ground_height - position->z.w.i) << 16) / marker->frames_left;
        marker->frames_left--;
        if (marker->frames_left == 0) {
            if (marker->phase == FAMILIAR_MARKER_TRACK) {
                position->x.w.i = target_pos->x.w.i;
                position->y.w.i = target_pos->y.w.i;
                position->z.w.i = target->creature.ground_height;
            } else {
                NODE_HEADER(marker)->flags |= NODE_REMOVE;
                g_dungeon_status.active_actor = NULL;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
    }
    sprite->angle_z += 0x40;
    advance_sprite_animation_and_textures(sprite);
}

/* Creates and initializes a display object attached to the entity. */
ObjectNodeHeader *create_familiar_selection_marker(ActorRecord **entity_ref) {
    ObjectNodeHeader *object;
    ObjectPosition *transform;
    SpriteFrameState *sprite;
    FamiliarMarkerWork *marker;

    object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        u32 color;
        u16 flags;

        marker = NODE_BODY(object);
        register_node(object, draw_linked_sprites_clipped);
        object->update_callback = update_familiar_selection_marker;

        transform = object->position;
        sprite = object->sprite;
        transform->x.w.i = view_reference_entity.x.w.i;
        transform->y.w.i = view_reference_entity.y.w.i;
        transform->z.w.i = (*entity_ref)->creature.ground_height;
        select_record_entry_and_value(sprite, menu_effect_sprite_entries, 0);

        color = COLOR_NEUTRAL_FT4;
        sprite->scale_x = sprite->scale_y = 256;
        sprite->tpage_abr = BLEND_ADD;
        flags = sprite->flags;
        sprite->color.word = color;
        sprite->depth_bias = 4;
        sprite->flags = flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        marker->frames_left = 4;
        marker->target = entity_ref;

        g_dungeon_status.active_actor = object;
        start_camera_tracking_if_near(object, transform, CAMERA_FOLLOW_FRAMES, camera_depth_target[0]);
    }

    return object;
}

/* Keeps the item target marker on the chosen actor and animates it. R2 and L2 move it to a familiar, Circle cancels
 * and Cross uses the item on the actor. */
void update_item_target_marker(ItemTargetMarkerBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord **target_slot;
    ObjectPosition *target_pos_2;
    SpriteFrameState *render;
    GameWork *game_work;
    s32 slot_number;
    s32 result;
    s32 height_step;
    s32 arc_sine;
    s32 bob_sine;
    s32 view_component;
    u32 input;
    ActorRecord *entity;

    render = sprite;
    game_work = &g_game_work;

    target_slot = body->target;
    target_pos_2 = NODE_HEADER(*target_slot)->position;
    if (body->timer != 0) {
        body->target_x.v += (target_pos_2->x.v - body->target_x.v) / body->timer;
        body->target_y.v += (target_pos_2->y.v - body->target_y.v) / body->timer;
        if (body->part_index != ITEM_PART_GROUND) {
            ActorRecord **actor_slot;
            s32 current_height;
            arc_sine = rsin(body->timer << 8);
            actor_slot = body->target;
            current_height = body->height.v;
            entity = (*actor_slot);
            height_step =
                (target_pos_2->z.v - (entity_height_offsets[entity->creature.species] << 16) - current_height) /
                body->timer;
            height_step -= (arc_sine * body->timer) << 6;
            body->height.v += height_step;
            if ((*body->target)->creature.state_flags & ACTOR_LIFTED) {
                body->height.w.i -= 128;
            }
        } else {
            body->height.v += (((*body->target)->creature.ground_height << 16) - body->height.v) / body->timer;
        }
    }

    if (--body->timer <= 0) {
        body->target_x.v = target_pos_2->x.v;
        body->target_y.v = target_pos_2->y.v;
        if (body->part_index != ITEM_PART_GROUND) {
            ActorRecord **actor_slot;
            s32 target_height;
            u8 species;
            actor_slot = body->target;
            entity = (*actor_slot);
            species = entity->creature.species;
            target_height = entity->creature.ground_height;
            target_height -= entity_height_offsets[species];
            if (entity->creature.state_flags & ACTOR_HOVERING) {
                target_height -= 64;
            }
            body->height.w.i = target_height;
            if ((*body->target)->creature.state_flags & ACTOR_LIFTED) {
                body->height.w.i = target_height - 128;
            }
        } else {
            body->height.w.i = (*body->target)->creature.ground_height;
        }
        body->timer = 0;
    }

    if (body->state == ITEM_MARKER_SELECT) {
        if (body->timer == 0) {
            if ((game_work->controller.pressed & PAD_R2) != 0) {
                ActorRecord *anchor_actor;
                ActorRecord *first_familiar;
                first_familiar = dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_RED];
                if (is_selectable_menu_target(first_familiar)) {
                    if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED] != (*body->target)) {
                        anchor_actor = &dungeon_player_actor->actor;
                        body->timer = 8;
                        body->target = &anchor_actor->tail.player.familiars[COLLAR_SLOT_RED];
                        if (body->part_index == ITEM_PART_GROUND) {
                            render->color.word = 0x00101080;
                        }
                    }
                }
            }
            if ((game_work->controller.pressed & PAD_L2) != 0) {
                ActorRecord *anchor_actor;
                ActorRecord *second_familiar;
                second_familiar = dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_BLUE];
                if (is_selectable_menu_target(second_familiar)) {
                    if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE] != (*body->target)) {
                        anchor_actor = &dungeon_player_actor->actor;
                        body->timer = 8;
                        body->target = &anchor_actor->tail.player.familiars[COLLAR_SLOT_BLUE];
                        if (body->part_index == ITEM_PART_GROUND) {
                            render->color.word = 0x00801010;
                        }
                    }
                }
            }
        }

        input = game_work->controller.pressed;
        if (input & PAD_CIRCLE) {
            if (body->part_index == ITEM_PART_ICON) {
                g_dungeon_status.activity_counts.parts.pending_action_count--;
            }
            NODE_MARK_REMOVE(body);
            return;
        }
        if (input & PAD_CROSS) {
            body->state = ITEM_MARKER_DISPATCH;
            if (body->part_index == ITEM_PART_ICON) {
                if ((*body->target)->creature.species == MONSTER_PLAYER) {
                    s32 action;
                    s32 item_slot;
                    ActorRecord *anchor_actor;
                    slot_number = get_item_slot_number(body->selection_data);
                    action = LOG_ACTION_USE_ITEM;
                    slot_number <<= 16;
                    item_slot = slot_number >> 16;
                    anchor_actor = &dungeon_player_actor->actor;
                    append_packed_action_record(anchor_actor, action, item_slot, 0);
                } else {
                    s32 item_slot;
                    ActorRecord *anchor_actor;
                    slot_number = get_item_slot_number(body->selection_data);
                    item_slot = slot_number;
                    anchor_actor = &dungeon_player_actor->actor;
                    append_packed_action_record(
                        anchor_actor, LOG_ACTION_USE_ON_FAMILIAR,
                        (*body->target) == anchor_actor->tail.player.familiars[COLLAR_SLOT_BLUE], item_slot);
                }
            }
        }
    } else {
        if (body->part_index == ITEM_PART_ICON) {
            ActorRecord **selected_slot;
            ActorRecord *target_entity;
            ObjectPosition *target_pos;
            selected_slot = body->target;
            target_entity = (*selected_slot);
            target_pos = NODE_HEADER(target_entity)->position;
            start_camera_tracking_if_near(NODE_HEADER(target_entity), target_pos, CAMERA_FOLLOW_FRAMES,
                                          camera_depth_target[0]);
            result =
                dispatch_dungeon_category_action((*body->target), body->selection_data, ITEM_ACTION_ON_FAMILIAR, NULL);
            if ((s16)result < 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        NODE_MARK_REMOVE(body);
        return;
    }

    body->ticks++;
    if (body->part_index == ITEM_PART_GROUND) {
        render->angle_z += 0x40;
    } else {
        bob_sine = rsin(body->ticks << 7);
        body->vertical_offset += bob_sine << 5;
    }
    if (body->part_index == ITEM_PART_ICON) {
        body->spin_phase &= ITEM_TARGET_SPIN_MASK;
        if (body->spin_phase < 0x10) {
            render->angle_y += 0x80;
        }
        render->angle_y = ((render->angle_y + ANGLE_QUARTER_TURN) & ANGLE_HALF_TURN_MASK) - ANGLE_QUARTER_TURN;
        body->spin_phase++;
    }
    if (render->frame_entry != NULL) {
        advance_sprite_animation_and_textures(render);
    }
    view_component = rcos(game_work->view.camera_rotation.parts.viewAngle);
    position->x.w.i = (view_component * body->radius >> 11) + body->target_x.w.i;
    view_component = rsin(game_work->view.camera_rotation.parts.viewAngle);
    position->y.w.i = (view_component * body->radius >> 11) + body->target_y.w.i;
    position->z.v = body->vertical_offset + body->height.v + (body->height_bias << 15);
}

/* The style argument of build_item_icon_and_name_widget selects a dismissal predicate in its high byte. */
#define WIDGET_ITEM_TARGET_STYLE 0x200 /* Fade the item icon and name when the player leaves item targeting */

/* Creates three linked display objects for the selection and initializes their appearance. */
struct ObjectNodeHeader *create_item_target_selector(DungeonItemEntry *selection_data) {
    ObjectNodeHeader *objects[ITEM_TARGET_PART_COUNT];
    s32 part_index;

    if (has_enough_available_nodes(ITEM_TARGET_PART_COUNT) == 0) {
        return NULL;
    }

    for (part_index = 0; part_index < ITEM_TARGET_PART_COUNT; part_index++) {
        objects[part_index] = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (objects[part_index] != NULL) {
            ItemTargetMarkerBody *part_state;
            ObjectPosition *transform;
            SpriteFrameState *sprite;

            objects[part_index]->update_callback = update_item_target_marker;
            if (part_index == ITEM_PART_GROUND) {
                register_node(objects[ITEM_PART_GROUND], draw_linked_sprites_clipped);
            } else {
                register_node(objects[part_index], project_sprite_chain);
            }
            transform = objects[part_index]->position;
            transform->x.w.i = view_reference_entity.x.w.i;
            transform->y.w.i = view_reference_entity.y.w.i;
            sprite = objects[part_index]->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL_FT4;
            sprite->depth_bias = 4;

            if (part_index == ITEM_PART_ICON) {
                start_camera_tracking_if_near(objects[ITEM_PART_ICON], transform, CAMERA_FOLLOW_FRAMES,
                                              camera_depth_target[0]);
                sprite->source = get_item_icon(selection_data->kind, selection_data->subtype);
            } else if (part_index == ITEM_PART_OVERLAY) {
                sprite->source = item_target_selector_sprite_commands;
            } else {
                select_record_entry_and_value(sprite, menu_effect_sprite_entries, 0);
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            }

            part_state = NODE_BODY(objects[part_index]);
            part_state->height.w.i = view_reference_entity.z.w.i - entity_height_offsets[MONSTER_PLAYER];
            part_state->target = &primary_actor_record;
            part_state->part_index = part_index;
            part_state->target_x.w.i = transform->x.w.i;
            part_state->target_y.w.i = transform->y.w.i;
            if (part_index != ITEM_PART_ICON) {
                part_state->leader = objects[ITEM_PART_ICON];
            } else {
                part_state->selection_data = selection_data;
            }
            if (is_selectable_menu_target(dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_RED]) != 0) {
                part_state->timer = 8;
                part_state->target = &dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_RED];
                if (part_state->part_index == ITEM_PART_GROUND) {
                    sprite->color.word = 0x101080;
                }
            } else if (is_selectable_menu_target(dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_BLUE]) !=
                       0) {
                part_state->timer = 8;
                part_state->target = &dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_BLUE];
                if (part_state->part_index == ITEM_PART_GROUND) {
                    sprite->color.word = 0x801010;
                }
            }
        }
    }

    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
    build_hud_button_label_widget(HUD_BUTTON_NONE, 39, 64, TARGET_SELECTOR_LABEL_STYLE, HUD_LAYOUT_NORMAL, 0);
    build_item_icon_and_name_widget(selection_data, 76, 80, WIDGET_ITEM_TARGET_STYLE, 0, 2);
    return objects[ITEM_PART_ICON];
}

/* Test flag 0x20000 for a valid object outside the excluded state. */
s32 is_selectable_menu_target(ActorRecord *actor) {
    if ((actor == NULL) ||
        ((actor->creature.species == MONSTER_U_BOAT) && (actor->tail.scratch.u_boat.submerged == U_BOAT_SUBMERGED))) {
        return 0;
    }
    if ((actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
        return 1;
    }
    return 0;
}

/* Initialize scratchpad quad coordinates and process each linked node. */
s32 draw_linked_quad_chain(PulsingTileSpriteBody *node_payload, ObjectPosition *position, SpriteFrameState *sprite) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next;

    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz =
        scratch->vertices[3].vz = 0;
    scratch->vertices[0].vx = scratch->vertices[2].vx = -31;
    scratch->vertices[1].vx = scratch->vertices[3].vx = 31;
    scratch->vertices[0].vy = scratch->vertices[1].vy = -31;
    scratch->vertices[2].vy = scratch->vertices[3].vy = 31;

    for (;;) {
        draw_projected_quad_with_depth_bias(node_payload, position, sprite, sprite->depth_bias);
        next = NODE_HEADER(node_payload)->chain_next;
        if (next == NULL) {
            break;
        }
        node_payload = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
    return 0;
}

/* Project a quad and enqueue it with its draw mode when depth and screen bounds allow. */
void draw_projected_quad_with_depth_bias(PulsingTileSpriteBody *unused, ObjectPosition *position,
                                         SpriteFrameState *sprite, s16 depth_bias) {
    SpriteQuadScratch *scratch;
    QuadWithDrawMode *packets;
    GpuContext **state_slot;
    SVECTOR *rotation;
    MATRIX *local_matrix;
    MATRIX *view_matrix;
    MATRIX *combined_matrix;
    SVECTOR *vertex_0;
    SVECTOR *vertex_1;
    SVECTOR *vertex_2;
    SVECTOR *vertex_3;
    s32 *transform_flags;
    s32 *depth_cue;
    GpuContext *draw_buffer;
    DisplayFlatPacket *quad;
    DR_MODE *draw_mode;
    u32 ot_index;

    (void)unused;
    draw_buffer = g_game_work.draw_buffer;
    scratch = SPRITE_SCRATCH;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->matrix_D0.t[0] = position->x.w.i;
    scratch->matrix_D0.t[1] = position->y.w.i;
    scratch->matrix_D0.t[2] = position->z.w.i;
    packets = draw_buffer->packetCursor;
    state_slot = &g_game_work.draw_buffer;

    PushMatrix();
    rotation = &scratch->angles;
    local_matrix = &scratch->matrix_D0;
    /* BYTES: Clear the first two angle halves with one word store. */
    *(u32 *)&scratch->angles.vx = 0;
    scratch->angles.vz = 0;
    RotMatrix(rotation, local_matrix);
    view_matrix = &scratch->view_matrix;
    ReadRotMatrix(view_matrix);
    view_matrix = &scratch->view_matrix;
    local_matrix = &scratch->matrix_D0;
    combined_matrix = &scratch->matrix_50;
    CompMatrix(view_matrix, local_matrix, combined_matrix);
    combined_matrix = &scratch->matrix_50;
    SetTransMatrix(combined_matrix);
    combined_matrix = &scratch->matrix_50;
    SetRotMatrix(combined_matrix);

    depth_cue = &scratch->depth_cue;
    transform_flags = &scratch->gte_flag;
    vertex_0 = &scratch->vertices[0];
    vertex_1 = &scratch->vertices[1];
    vertex_2 = &scratch->vertices[2];
    vertex_3 = &scratch->vertices[3];
    ot_index = (RotAverage4(vertex_0, vertex_1, vertex_2, vertex_3, &packets->quad.xy0.word, &packets->quad.xy1.word,
                            &packets->quad.xy2.word, &packets->quad.xy3.word, depth_cue, transform_flags) -
                depth_bias) -
               8;
    scratch->sort_depth = ot_index;

    if (ot_index < GPU_ORDER_DEPTH_LIMIT) {
        if (SPRITE_ON_SCREEN(packets->quad.xy0.parts.x, packets->quad.xy0.parts.y) |
            SPRITE_ON_SCREEN(packets->quad.xy1.parts.x, packets->quad.xy1.parts.y) |
            SPRITE_ON_SCREEN(packets->quad.xy2.parts.x, packets->quad.xy2.parts.y) |
            SPRITE_ON_SCREEN(packets->quad.xy3.parts.x, packets->quad.xy3.parts.y)) {
            /* The command and colors share one GPU word. */
            packets->quad.color.word = sprite->color.word;
            SetPolyF4((POLY_F4 *)&packets->quad);
            quad = &packets->quad;
            draw_mode = &packets->mode;
            packets->quad.color.c.cd |= GPU_CODE_SEMI_TRANS;
            packets++;
            AddPrim(scratch->ordering_table + scratch->sort_depth, quad);
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, BLEND_ADD, NULL);
            AddPrim(scratch->ordering_table + scratch->sort_depth, draw_mode);
        }
    }

    (*state_slot)->packetCursor = packets;
    PopMatrix();
}

/* Pulses the enabled colour channels of a tile sprite, and marks it for removal when pulsing_tile_sprite_remove_flag
 * is set. */
void update_pulsing_sprite_color(PulsingTileSpriteBody *effect, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    s8 channel_value;

    if (pulsing_tile_sprite_remove_flag != 0) {
        NODE_MARK_REMOVE(effect);
    }
    channel_value = (rsin(g_game_work.frame_counter << 8) >> 7) - 0x80;
    if (effect->channels.c.r != 0) {
        sprite->color.c.r = channel_value;
    }
    if (effect->channels.c.g != 0) {
        sprite->color.c.g = channel_value;
    }
    if (effect->channels.c.b != 0) {
        sprite->color.c.b = channel_value;
    }
}

/* Place a sprite at the tile center at coord_z. Each nonzero RGB byte in channel_mask enables that pulse. */
ObjectNodeHeader *create_pulsing_tile_sprite(u16 tile_x, u16 tile_y, s16 coord_z, s32 channel_mask) {
    ObjectNodeHeader *object;
    ObjectPosition *position;

    object = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        PulsingTileSpriteBody *body;

        object->update_callback = update_pulsing_sprite_color;
        register_node(object, draw_linked_quad_chain);
        position = object->position;
        position->x.w.i = tile_center(tile_x);
        position->y.w.i = tile_center(tile_y);
        position->z.w.i = coord_z;
        body = NODE_BODY(object);
        body->channels.word = channel_mask;
    }
    return object;
}

/* The preview takes its step count from action_forward_tile_ranges. */
/* Extract the forward reach used to highlight tiles along the caster’s heading */
#define ACTION_FORWARD_RANGE_MASK 0x1F

/* create_pulsing_tile_sprite stores channel_mask in PulsingTileSpriteBody.channels to select pulsing colors. */
enum TilePulseChannels {
    TILE_PULSE_RED = 0xFF, /* Pulse red on attack tiles and spell targets */
    TILE_PULSE_GREEN = 0xFF00, /* Pulse green on the movement destination */
    TILE_PULSE_YELLOW = 0xFFFF, /* Pulse red and green together on the waiting actor's tile */
};

/* Updates marked dungeon tiles for the selected entity, mode, and facing. */
void update_selection_tile_markers(ActorRecord *entity, s32 selection) {
    s16 surface_height;
    s32 height;
    s16 forward_height;
    s16 adjacent_height;
    s16 range_height;
    void (*marker_callback)(PulsingTileSpriteBody *, ObjectPosition *, SpriteFrameState *);
    s32 direction;
    s32 mode;
    s16 action_code;
    s32 forward_steps;
    s32 adjacent_steps;
    u32 tile_y;
    u32 tile_x;
    u8 entry_id;
    u8 spell_aim;
    u16 angle;
    ActorRecord *target;
    ObjectPosition *target_position;
    ObjectPosition *position;

    if (entity == NULL) {
        menu_effect_cached_actor = NULL;
        flag_nodes_with_callback_for_removal(update_pulsing_sprite_color);
        return;
    }
    marker_callback = update_pulsing_sprite_color;
    if (menu_effect_cached_actor != entity || menu_effect_cached_facing != entity->creature.facing ||
        menu_effect_cached_selection != (selection & 0xFFFF)) {
        angle = entity->creature.facing;
        menu_effect_cached_actor = entity;
        menu_effect_cached_selection = selection;
        menu_effect_cached_facing = angle;
        flag_nodes_with_callback_for_removal(update_pulsing_sprite_color);
        direction = FACING_DIRECTION(entity->creature.facing);
        mode = selection & ACTOR_ACTION_CODE_MASK;
        position = NODE_HEADER(entity)->position;
        height = entity->creature.ground_height;
        tile_x = (u16)position->x.w.i >> TILE_SHIFT;
        tile_y = (u16)position->y.w.i >> TILE_SHIFT;
        action_code = mode;
        if (action_code == TURN_ACTION_ATTACK) {
            forward_steps = 1;
            if ((entity->creature.species == MONSTER_TROLL) &&
                (entity->creature.carried_item.subtype == ITEM_BOW_GUN)) {
                forward_steps = TROLL_BOW_GUN_RANGE;
            }
            while (forward_steps > 0) {
                forward_height = height - HEIGHT_STEP;
                tile_x += dir_step_x[direction];
                tile_y += dir_step_y[direction];
                surface_height =
                    sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y), forward_height);
                height = surface_height;
                if (height > TERRAIN_NO_FLOOR) {
                    break;
                }
                create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_y & 0xFFFF, height, TILE_PULSE_RED);
                forward_steps -= 1;
            }
            return;
        }
        if (action_code == TURN_ACTION_MOVE) {
            for (adjacent_steps = 1; adjacent_steps > 0; adjacent_steps--) {
                adjacent_height = height - HEIGHT_STEP;
                tile_x += dir_step_x[direction];
                tile_y += dir_step_y[direction];
                surface_height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y),
                                                               adjacent_height);
                height = surface_height;
                if (height > TERRAIN_NO_FLOOR) {
                    break;
                }
                create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_y & 0xFFFF, height, TILE_PULSE_GREEN);
            }
            return;
        }
        if (action_code == TURN_ACTION_WAIT) {
            create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_y & 0xFFFF, height, TILE_PULSE_YELLOW);
            return;
        }
        if (mode < TURN_ACTION_ABILITY_1 || mode > TURN_ACTION_ABILITY_3) {
            return;
        }
        entry_id = entity->creature.abilities[action_code - TURN_ACTION_ABILITY_1].id;
        spell_aim = spell_definitions[entry_id].aim;
        if (spell_aim == SPELL_AIM_LINE) {
            forward_steps = action_forward_tile_ranges[entry_id] & ACTION_FORWARD_RANGE_MASK;
            while (forward_steps > 0) {
                range_height = height - HEIGHT_STEP;
                tile_x += dir_step_x[direction];
                tile_y += dir_step_y[direction];
                surface_height =
                    sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y), range_height);
                height = surface_height;
                if (height > TERRAIN_NO_FLOOR) {
                    break;
                }
                create_pulsing_tile_sprite(tile_x & 0xFFFF, tile_y & 0xFFFF, height, TILE_PULSE_RED);
                forward_steps -= 1;
            }
        } else if (spell_aim == SPELL_AIM_TARGET) {
            target = entity->creature.target;
            if (target != NULL) {
                target_position = NODE_HEADER(target)->position;
                create_pulsing_tile_sprite((u16)target_position->x.w.i >> TILE_SHIFT,
                                           (u16)target_position->y.w.i >> TILE_SHIFT, target->creature.ground_height,
                                           TILE_PULSE_RED);
            }
        }
    }
}

/* Advances particle levels and emits colored effect primitives into the dungeon display list. */
s32 draw_particle_effect_primitives(ActorLinkedParticleEffectBody *body, ObjectPosition *position,
                                    SpriteFrameState *unused_sprite) {
    GpuContext *root = g_game_work.draw_buffer;
    GameWork *game_work = &g_game_work;
    void *packet_cursor = root->packetCursor;
    SpriteQuadScratch *scratch;
    s16 particle = 0;
    s32 *depth_cue = &PACKED_SHADED_QUAD_SCRATCH->depth_cue;
    s32 *gte_flag;

    body->drawn_count = 0;
    scratch = SPRITE_SCRATCH;
    scratch->ordering_table = &game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    gte_flag = &PACKED_SHADED_QUAD_SCRATCH->gte_flag;
    scratch->position.vz = position->z.w.i;
    do {
        POLY_G4 *quad;
        POLY_G4 *quad_3;
        s16 random;
        s16 intensity;
        s8 particle_level;
        POLY_G4 *quad_2;
        DR_MODE *mode;
        s32 particle_index;

        body->particle_values[particle] += 4;
        if ((s8)body->particle_values[particle] >= 48) {
            if (body->stop_recycling != 0) {
                body->particle_values[particle] = 48;
                continue;
            }
            body->particle_values[particle] = 0;
        }
        particle_index = particle;
        quad = packet_cursor;
        *(s32 *)&quad->red0 = 0;
        *(s32 *)&quad->red1 = 0;
        scratch->vertices[0].vx = scratch->position.vx +
                                  ((rcos((particle_index + (body->rotation_tick << 6)) << 7) << 4) >> 11);
        scratch->vertices[1].vx = scratch->vertices[0].vx;
        scratch->vertices[0].vy = scratch->position.vy +
                                  ((rsin((particle_index + (body->rotation_tick << 6)) << 7) << 4) >> 11);
        scratch->vertices[1].vy = scratch->vertices[0].vy;
        scratch->vertices[0].vz = scratch->position.vz -
                                  (s8)body->particle_values[particle_index] * 2;
        scratch->vertices[1].vz = scratch->vertices[0].vz + 64;

        random = rand();
        particle_level = body->particle_values[particle_index];
        if (particle_level >= 33) {
            intensity = random / (particle_level - 32);
        } else if (particle_level < 16) {
            intensity = random / (16 - particle_level);
        } else {
            intensity = random;
        }
        quad_3 = packet_cursor;
        quad_3->red2 = (body->owner->creature.property_flags & ACTOR_ELEMENT_FIRE) ? intensity : 0;
        quad_3->red3 =
            quad_3->red2;
        quad_3->green2 = (body->owner->creature.property_flags & ACTOR_ELEMENT_WIND) ? intensity : 0;
        quad_3->green3 =
            quad_3->green2;
        quad_3->blue2 = (body->owner->creature.property_flags & ACTOR_ELEMENT_WATER) ? intensity : 0;
        quad_3->blue3 =
            quad_3->blue2;

        quad_2 = packet_cursor;
        scratch->sort_depth = RotTransPers(&scratch->vertices[0], (s32 *)&quad_2->x0, depth_cue, gte_flag);
        *(s32 *)&quad_2->x1 = *(s32 *)&quad_2->x0;
        quad_2->x1 += 4;
        scratch->sort_depth += RotTransPers(&scratch->vertices[1], (s32 *)&quad_2->x2, depth_cue, gte_flag);
        *(s32 *)&quad_2->x3 = *(s32 *)&quad_2->x2;
        quad_2->x3 += 2;
        scratch->sort_depth >>= 1;
        setlen(quad_2, GPU_POLY_G4_LENGTH);
        quad_2->code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;
        AddPrim(&scratch->ordering_table[scratch->sort_depth], quad_2);
        packet_cursor = quad_2 + 1;
        mode = packet_cursor;

        SetDrawMode(mode, 0, GPU_DITHER_OFF, BLEND_ADD_QUARTER, NULL);
        AddPrim(&scratch->ordering_table[scratch->sort_depth], mode);
        packet_cursor = mode + 1;
        body->drawn_count++;
    } while ((particle = particle + 1) < ACTOR_POINTS_DRAW_COUNT);
    game_work->draw_buffer->packetCursor = packet_cursor;
    return 0;
}

/* Values of ActorLinkedParticleEffectBody.phase. */
enum ActorParticlesPhase {
    ACTOR_PARTICLES_SEED = 0, /* Seed random particle levels, reset the counters and register the drawing routine */
    ACTOR_PARTICLES_RUN = 1, /* Particles recycle for 32 ticks, then the effect ends when the renderer draws none */
};

/* Initializes random values, advances counters, and flags the object when inactive. */
void update_actor_linked_particle_effect(ActorLinkedParticleEffectBody *body) {
    s16 next_index;
    s16 state;
    s16 sample_index;

    state = body->phase;
    if (state != ACTOR_PARTICLES_SEED) {
        if (state != ACTOR_PARTICLES_RUN) {
            return;
        }
    } else {
        sample_index = 0;
        do {
            body->particle_values[sample_index] = rand() & 0x1F;
            next_index = sample_index + 1;
            sample_index = next_index;
        } while (next_index < ACTOR_POINTS_STORAGE_COUNT);
        body->rotation_tick = 0;
        body->stop_recycling = 0;
        body->particle_values[0x20] = 0;
        body->drawn_count = 1;
        register_node(NODE_HEADER(body), draw_particle_effect_primitives);
        body->phase++;
    }
    body->rotation_tick++;
    if (body->rotation_tick >= 17) {
        body->rotation_tick = 0;
    }
    body->particle_values[0x20]++;
    if ((s8)body->particle_values[0x20] >= 0x21) {
        body->particle_values[0x20] = 0x20;
        body->stop_recycling = 1;
    }
    if (body->drawn_count == 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a particle effect listed after the actor, at the actor's position and with its facing, and plays a sound. */
void create_actor_linked_effect(ActorRecord *actor) {
    ObjectNodeHeader *created_object;
    ActorLinkedParticleEffectBody *body;

    created_object = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, &NODE_HEADER(actor)->next);
    if (created_object != NULL) {
        body = NODE_BODY(created_object);
        created_object->update_callback = update_actor_linked_particle_effect;
        body->owner = actor;
        created_object->position = NODE_HEADER(actor)->position;
        body->facing = actor->creature.facing;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
    }
}

/* Spin on every update until expiry. Count down only when TURN_PLAYER_ACTED is set.
 * At zero, clear the tile flag and remove the floor object without spinning. */
void update_timed_tile_effect(CentralChildEffectState *body, ObjectPosition *unused_position,
                              SpriteFrameState *sprite) {
    if (g_dungeon_status.flags & TURN_PLAYER_ACTED) {
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            if (body->tile_flag_mode == 1) {
                update_map_cell_flags_with_item_limit(body->tile_x, body->tile_y, TILE_HOLY_BEAM);
            } else {
                update_map_cell_flags_with_item_limit(body->tile_x, body->tile_y, TILE_MALICIOUS_LIGHT);
            }
            clear_slot_and_detach_entity(body->slot_index);
            return;
        }
    }
    sprite->angle_z += 0x40;
}
/* Values of CentralChildEffectState.state. */
enum TileChildState {
    TILE_CHILD_GROW = 0, /* Grow vertically and snap to fourfold scale if the new height is at or below that size */
    TILE_CHILD_WAIT = 1, /* The child keeps pulsing until the parent is marked for removal */
    TILE_CHILD_SHRINK = 2, /* Shrink vertically to zero over four updates, then flag the child for removal */
};

/* Animates the target amount and selected channels, then marks the effect finished after fading. */
void update_pulsing_color_fade(CentralChildEffectState *effect, ObjectPosition *unused_position,
                               SpriteFrameState *sprite) {
    s8 pulse_value;
    u8 pulse_step;
    s16 fade_ticks;
    s16 next_fade_ticks;
    switch (effect->state) {
    case TILE_CHILD_GROW: {
        s16 phase = effect->phase;
        u16 scale_y = sprite->scale_y + (phase * 0x10);
        sprite->scale_y = scale_y;
        if (scale_y < 0x4001U) {
            sprite->scale_y = ONE * 4;
            effect->state++;
        }
    }
    /* fallthrough */
    case TILE_CHILD_WAIT:
        if ((effect->parent->flags & NODE_REMOVE) != 0) {
            effect->fade_ticks = 4;
            effect->state = TILE_CHILD_SHRINK;
        }
        break;
    case TILE_CHILD_SHRINK:
        fade_ticks = effect->fade_ticks;
        if (fade_ticks != 0) {
            u16 scale_y = sprite->scale_y;
            sprite->scale_y = scale_y - (scale_y / fade_ticks);
        }
        next_fade_ticks = effect->fade_ticks - 1;
        effect->fade_ticks = next_fade_ticks;
        if (next_fade_ticks < 0) {
            NODE_MARK_REMOVE(effect);
            return;
        }
        break;
    }
    effect->phase++;
    effect->part.rect.v0 = (effect->part.rect.v0 - 4) & TILE_CHILD_V_MASK;
    pulse_step = effect->phase & 0x1F;
    if (effect->phase & 0x20) {
        pulse_value = 0x30 - pulse_step;
    } else {
        pulse_value = pulse_step + 0x10;
    }
    if (effect->channels & TILE_PULSE_CHANNEL_RED) {
        sprite->color.c.r = pulse_value;
    }
    if (effect->channels & TILE_PULSE_CHANNEL_GREEN) {
        sprite->color.c.g = pulse_value;
    }
    if (effect->channels & TILE_PULSE_CHANNEL_BLUE) {
        sprite->color.c.b = pulse_value;
    }
}

/* Queues the effect's sprite clipped to the rectangle, or with no effect and no fill a line; a nonzero fill also
 * queues a filled rectangle and drawing area. */
void draw_sprite_or_fill_rect(s32 *line_start, s32 *line_end, GpuRectBuffer *rect, s16 fill,
                              FivePointEffectBody *effect) {
    Position bottom_center;
    GpuContext **state_addr;
    GpuContext *draw_buffer;
    GpuContext *buf;
    u32 *ordering_table;
    ScreenLinePacket *packet;
    TILE *tile;
    DR_PRIO *priority;
    DR_AREA *area;
    s32 y;
    s16 lower_buffer;

    state_addr = &g_game_work.draw_buffer;
    draw_buffer = g_game_work.draw_buffer;
    ordering_table = &draw_buffer->orderTag[GPU_ORDER_BEFORE_SCENE];
    lower_buffer = draw_buffer != upper_draw_context;

    if (effect != NULL) {
        priority = draw_buffer->packetCursor;
        draw_buffer->packetCursor = priority + 1;
        SetPriority(priority, 0, 0);
        AddPrim(ordering_table, priority);

        bottom_center.x = rect->rect.x + rect->rect.w / 2;
        bottom_center.y = rect->rect.y + rect->rect.h;
        draw_transformed_sprite_with_clip_rect(effect, rect, &bottom_center, CLIP_KEEP_BACKGROUND, CLIP_KEEP_PRIORITY);
        buf = g_game_work.draw_buffer;
        priority = buf->packetCursor;
        buf->packetCursor = priority + 1;
        SetPriority(priority, 1, 0);
        AddPrim(ordering_table, priority);
    } else if (fill == 0) {
        packet = draw_buffer->packetCursor;
        draw_buffer->packetCursor = packet + 1;
        packet->endpoints[0].word = *line_start;
        packet->endpoints[1].word = *line_end;
        if (lower_buffer) {
            /* In line mode the high half of each word holds an endpoint Y. */
            packet->endpoints[0].parts.y -= OVERLAY_BUFFER_HEIGHT;
            packet->endpoints[1].parts.y -= OVERLAY_BUFFER_HEIGHT;
        }
        packet->tag.len = GPU_LINE_F2_LENGTH;
        packet->color.word = 0;
        packet->color.c.cd = GPU_LINE_F2;
        AddPrim(ordering_table, packet);

        buf = g_game_work.draw_buffer;
        priority = buf->packetCursor;
        buf->packetCursor = priority + 1;
        SetPriority(priority, 0, 0);
        AddPrim(ordering_table, priority);
    }

    if (fill != 0) {
        buf = *state_addr;
        tile = buf->packetCursor;
        buf->packetCursor = tile + 1;
        *(u32 *)&tile->r0 = 0x60000000;
        setlen(tile, GPU_TILE_LENGTH);
        tile->x0 = rect->rect.x;
        y = rect->rect.y;
        if (lower_buffer) {
            y -= OVERLAY_BUFFER_HEIGHT;
        }
        tile->y0 = y;
        tile->w = rect->rect.w;
        tile->h = rect->rect.h;
        AddPrim(ordering_table, tile);

        buf = *state_addr;
        priority = buf->packetCursor;
        buf->packetCursor = priority + 1;
        SetPriority(priority, 0, 1);
        AddPrim(ordering_table, priority);

        buf = *state_addr;
        area = buf->packetCursor;
        buf->packetCursor = area + 1;
        SetDrawArea(area, &rect->rect);
        AddPrim(ordering_table, area);
    }
}

/* Draws a growing five-point pattern and updates its rotating fade-out effect. */
void update_five_point_effect(FivePointEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    GpuRectBuffer draw_params;
    s16 start_xy[2];
    s16 end_xy[2];
    s16 end_y;
    s16 line_angle;
    s16 point_progress;
    s32 arc_angle;
    s32 base_angle;
    s32 start_angle = -ANGLE_QUARTER_TURN;
    s32 height_decay;
    s32 angle;
    SpriteFrameState *animated_sprite;
    SpriteFrameState *saved_sprite;
    s32 segment_index;
    s32 point_index;
    u16 rotation;
    u8 red;
    u8 green;
    u8 blue;
    SpriteColor *color;

    draw_params.words[0] = RECT_WORD(832, 256);
    draw_params.words[1] = RECT_WORD(68, 70);
    animated_sprite = (SpriteFrameState *)effect->animation_header;
    advance_sprite_animation_and_textures(animated_sprite);
    saved_sprite = sprite;
    NODE_HEADER(effect)->sprite = animated_sprite;
    draw_sprite_or_fill_rect(NULL, NULL, &draw_params, 0, effect);
    base_angle = start_angle;
    for (point_index = 0; point_index < 5; point_index++) {
        angle = base_angle << 16;
        angle >>= 16;
        start_xy[0] = (rcos(angle) >> 7) + 866;
        start_xy[1] = (rsin(angle) >> 7) + 290;
        angle += 0x999;
        end_xy[0] = (rcos(angle) >> 7) + 866;
        end_y = (rsin(angle) >> 7) + 290;
        end_xy[1] = end_y;
        arc_angle = compute_planar_heading(start_xy[0], start_xy[1], end_xy[0], end_y);
        line_angle = arc_angle;
        end_xy[0] = start_xy[0] + ((rcos(line_angle) * effect->point_progress[point_index]) >>
                                   11);
        end_xy[1] = start_xy[1] + ((rsin(line_angle) * effect->point_progress[point_index]) >>
                                   11);
        effect->point_angles[point_index] = base_angle;
        base_angle += 0x999;
        draw_sprite_or_fill_rect(start_xy, end_xy, &draw_params, 0, NULL);
    }
    base_angle = start_angle;
    for (point_index = 0; point_index < 5; point_index++) {
        angle = base_angle << 16;
        angle >>= 16;
        start_xy[0] = (rcos(angle) >> 7) + 866;
        start_xy[1] = (rsin(angle) >> 7) + 290;
        arc_angle = base_angle;
        for (segment_index = 0; segment_index < effect->point_progress[point_index]; segment_index++) {
            angle = arc_angle + 0x19;
            arc_angle = angle;
            angle <<= 16;
            angle >>= 16;
            end_xy[0] = (rcos(angle) >> 7) + 866;
            end_xy[1] = (rsin(angle) >> 7) + 290;
            draw_sprite_or_fill_rect(start_xy, end_xy, &draw_params, 0, NULL);
            start_xy[0] = end_xy[0];
            start_xy[1] = end_xy[1];
        }
        point_progress = ++effect->point_progress[point_index];
        base_angle += 0x333;
        if (point_progress >= 0x1F) {
            effect->point_progress[point_index] = 0x1F;
            if (effect->phase == FIVE_POINT_TRACE) {
                if (effect->completion_routine() != 0) {
                    effect->particle_height = 288;
                    effect->phase++;
                    play_sound_if_enabled(AUDIO_LIFT_OR_STAR);
                }
            }
            effect->unk_4C = 0x20;
        }
    }
    draw_sprite_or_fill_rect(NULL, NULL, &draw_params, 1, NULL);
    NODE_HEADER(effect)->sprite = saved_sprite;
    if (effect->phase != FIVE_POINT_TRACE) {
        effect->orbit_angle += 0x100;
        for (point_index = 0; point_index < 4; point_index++) {
            rotation = effect->orbit_angle + ANGLE_QUARTER_TURN;
            effect->orbit_angle = rotation;
            create_orbiting_color_particle(position->x.w.i, position->y.w.i, position->z.w.i, rotation,
                                           effect->particle_height, effect->orbit_speed,
                                           effect->particle_color.word, 6);
        }
        if (effect->orbit_speed < 0x20) {
            effect->orbit_speed++;
        }
        if (effect->phase == FIVE_POINT_EMIT) {
            effect->phase_timer++;
            if (effect->phase_timer >= 33) {
                effect->phase_timer = 16;
                effect->phase++;
                return;
            }
        } else {
            red = effect->particle_color.c.r;
            color = &effect->particle_color;
            color->c.r = red - (red / effect->phase_timer);
            green = color->c.g;
            color->c.g = green - (green / effect->phase_timer);
            blue = color->c.b;
            color->c.b = blue - (blue / effect->phase_timer);
            height_decay = effect->particle_height / effect->phase_timer;
            effect->particle_height -= height_decay;
            effect->phase_timer--;
            if (effect->phase_timer <= 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                NODE_MARK_REMOVE(effect);
            }
        }
    }
}

/* Draw the linked sprites of the five-point effect with clipping, starting at the supplied body, position and
 * sprite. Always return zero. */
s32 draw_linked_five_point_sprites(FivePointEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    draw_linked_sprites_clipped(effect, position, sprite);
    return 0;
}

/* Creates an effect at the tile center and initializes its rendering and five angles. */
struct ObjectNodeHeader *create_five_point_effect(s16 tile_x, s16 tile_y, s16 pos_z,
                                                  SpriteSourceEntry *sprite_sources, s16 scale,
                                                  s32 particle_color, s32 (*completion_routine)(void)) {
    GpuRectBuffer clear_rect;
    s16 angle;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteFrameState *render_data;
    FivePointEffectBody *body;

    clear_rect.words[0] = RECT_WORD(832, 256);
    clear_rect.words[1] = RECT_WORD(128, 256);
    draw_sprite_or_fill_rect(NULL, NULL, &clear_rect, 1, NULL);
    effect = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (effect != NULL) {
        s32 angle_index;

        play_sound_if_enabled(AUDIO_FAMILIAR_MAGIC);
        effect->update_callback = update_five_point_effect;
        register_node(effect, draw_linked_five_point_sprites);
        position = effect->position;
        position->x.w.i = tile_center(tile_x);
        position->y.w.i = tile_center(tile_y);
        position->z.w.i = pos_z;
        render_data = effect->sprite;
        render_data->source = &familiar_restore_sprite_data;
        render_data->scale_x = render_data->scale_y = ONE;
        render_data->color.word = COLOR_NEUTRAL;
        render_data->depth_bias = 8;
        body = NODE_BODY(effect);
        select_record_entry_and_value(body->animation_header, sprite_sources, 0);
        body->scale_x = body->scale_y = scale;
        body->initial_color.word = COLOR_NEUTRAL;
        angle = -ANGLE_QUARTER_TURN;
        body->particle_color.word = particle_color;
        angle_index = 0;
        body->completion_routine = completion_routine;
        do {
            body->point_angles[angle_index] = angle;
            angle += 0x999;
            angle_index += 1;
        } while (angle_index < 5);
        start_camera_tracking_if_near(&scene_object_list_anchor, &view_reference_entity, CAMERA_FOLLOW_FRAMES,
                                      CAMERA_FOLLOW_DEPTH);
    }
    return effect;
}

/* OrbitingColorParticleBody.phase controls the orbiting quad color. */
enum OrbitPartPhase {
    ORBIT_PART_FADE_IN = 0, /* Interpolate each channel toward the target color */
    ORBIT_PART_HOLD = 1, /* Keep the target color for eight ticks */
    ORBIT_PART_FADE_OUT = 2, /* Fade each channel to black over four ticks and remove the quad */
};

/* Updates angular motion and fades three channels in, holds them, then fades them out. */
void update_orbiting_color_particle(OrbitingColorParticleBody *body, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    position->x.w.i = body->center_x + (rcos(body->angle) >> body->orbit_radius_shift);
    position->y.w.i = body->center_y + (rsin(body->angle) >> body->orbit_radius_shift);
    body->angle += body->angle_step;
    sprite->angle_z = body->angle + ANGLE_QUARTER_TURN;

    if (body->phase == ORBIT_PART_FADE_IN) {
        sprite->color.c.r += (body->target_color.c.r - sprite->color.c.r) / body->ticks_left;
        sprite->color.c.g += (body->target_color.c.g - sprite->color.c.g) / body->ticks_left;
        sprite->color.c.b += (body->target_color.c.b - sprite->color.c.b) / body->ticks_left;
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            body->ticks_left = 8;
            body->phase++;
        }
    } else if (body->phase == ORBIT_PART_HOLD) {
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            body->ticks_left = 4;
            body->phase++;
        }
    } else {
        sprite->color.c.r -= sprite->color.c.r / body->ticks_left;
        sprite->color.c.g -= sprite->color.c.g / body->ticks_left;
        sprite->color.c.b -= sprite->color.c.b / body->ticks_left;
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            NODE_MARK_REMOVE(body);
        }
    }
}

/* Projects and queues a shaded quad with optional semitransparency. */
void draw_shaded_vertical_quad(OrbitingColorParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite,
                               s32 unused_draw_value) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GpuContext **render_ctx = &g_game_work.draw_buffer;
    void *cursor;
    POLY_G4 *prim;
    DR_MODE *mode;
    u32 depth_index;
    s32 color_word;
    s16 end_z;

    scratch->ordering_table = &(*render_ctx)->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->matrix_D0.t[0] = position->x.w.i;
    scratch->matrix_D0.t[1] = position->y.w.i;
    scratch->matrix_D0.t[2] = position->z.w.i;
    cursor = (*render_ctx)->packetCursor;
    prim = cursor;

    PushMatrix();

    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    ReadRotMatrix(&scratch->view_matrix);
    CompMatrix(&scratch->view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);

    scratch->vertices[0].vz = scratch->vertices[1].vz = 0;
    end_z = -body->vertical_extent;
    scratch->vertices[1].vx = scratch->vertices[3].vx = 16;
    scratch->vertices[2].vx = 0;
    scratch->vertices[0].vx = 0;
    scratch->vertices[1].vy = 0;
    scratch->vertices[0].vy = 0;
    scratch->vertices[3].vy = 0;
    scratch->vertices[2].vy = 0;
    scratch->vertices[2].vz = scratch->vertices[3].vz = end_z;

    /* The GTE writes each adjacent coordinate pair as a word. */
    depth_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                              &scratch->vertices[2], &scratch->vertices[3],
                              (s32 *)&prim->x0, (s32 *)&prim->x1,
                              (s32 *)&prim->x2, (s32 *)&prim->x3,
                              &scratch->depth_cue, &scratch->gte_flag);
    scratch->sort_depth = depth_index;

    if (depth_index < GPU_ORDER_DEPTH_LIMIT) {
        color_word = sprite->color.word;
        /* BYTES: Separate channel stores change the packed color write. */
        *(s32 *)&prim->red2 = 0;
        /* BYTES: Separate channel stores change the packed color write. */
        *(s32 *)&prim->red3 = 0;
        /* BYTES: Separate channel stores change the packed color write. */
        *(s32 *)&prim->red0 = color_word;
        prim->red1 = prim->red0 >> 2;
        prim->green1 = prim->green0 >> 2;
        prim->blue1 = prim->blue0 >> 2;
        SetPolyG4(prim);

        if (sprite->flags & SPRITE_SEMI_TRANS) {
            prim->code |= GPU_CODE_SEMI_TRANS;
        }

        AddPrim(scratch->ordering_table + scratch->sort_depth, prim);
        cursor = prim + 1;

        if (sprite->flags & SPRITE_SEMI_TRANS) {
            mode = cursor;
            SetDrawMode(mode, 0, GPU_DITHER_OFF, BLEND_ADD, NULL);
            AddPrim(scratch->ordering_table + scratch->sort_depth, mode);
            cursor = mode + 1;
        }
    }

    PopMatrix();
    (*render_ctx)->packetCursor = cursor;
}

/* Draws a shaded vertical quad for each particle in the linked chain, and returns 0. */
s32 draw_shaded_quad_chain(OrbitingColorParticleBody *first_particle, ObjectPosition *position,
                           SpriteFrameState *sprite) {
    OrbitingColorParticleBody *particle = first_particle;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_shaded_vertical_quad(particle, position, sprite, sprite->depth_bias);
        next_node = NODE_HEADER(particle)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        particle = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/* Creates an object and initializes its position, angle, and state. */
ObjectNodeHeader *create_orbiting_color_particle(s16 x, s16 y, s16 z, s16 angle, s16 vertical_extent, s16 angle_step,
                                                 s32 target_color, s16 shift) {
    SpriteFrameState *transform;
    OrbitingColorParticleBody *particle;
    ObjectNodeHeader *object;
    ObjectPosition *position;

    object = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = update_orbiting_color_particle;
        register_node(object, draw_shaded_quad_chain);
        position = object->position;
        particle = NODE_BODY(object);
        position->x.w.i = x;
        particle->center_x = x;
        position->y.w.i = y;
        particle->center_y = y;
        position->z.w.i = z;
        particle->origin_z = z;
        transform = object->sprite;
        transform->angle_z = angle + ANGLE_QUARTER_TURN;
        transform->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        particle->angle = angle;
        particle->ticks_left = 4;
        particle->vertical_extent = vertical_extent;
        particle->target_color.word = target_color;
        particle->angle_step = angle_step;
        particle->orbit_radius_shift = shift;
    }
    return object;
}

// Updates the wrapped scroll offset and copies its source rectangle to two destinations.
void update_wrapped_texture_scroll(WrappedTextureScrollBody *scroll_state) {
    RECT strip;

    scroll_state->scroll_offset = (scroll_state->scroll_offset - scroll_state->scroll_step) & SCROLL_STRIP_ROW_MASK;
    strip.x = 624;
    strip.y = scroll_state->scroll_offset + 320;
    strip.w = 16;
    strip.h = 32;
    MoveImage(&strip, 624, 256);
    MoveImage(&strip, 624, 288);
}

/* Create an object with update_wrapped_texture_scroll as its update callback and store the supplied scroll step. */
void create_wrapped_texture_scroll(s16 scroll_step) {
    ObjectNodeHeader *object;
    WrappedTextureScrollBody *scroll;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = update_wrapped_texture_scroll;
        scroll = NODE_BODY(object);
        scroll->scroll_step = scroll_step;
    }
}

/* Creates a sprite effect listed after the owner, which lasts until the owner is removed or the watched frame table
 * is cleared. Returns it, or null. */
ObjectNodeHeader *create_tracked_effect(ObjectNodeHeader *owner, s16 mode, void *const *frame_table_slot,
                                        u16 *unused_facing) {
    ObjectNodeHeader *object;
    TrackedSpriteEffect *body;

    object = alloc_list_node(NODE_ANIMATION | NODE_POSITION, &owner->next);
    if (object != NULL) {
        object->update_callback = retire_effect_when_owner_or_value_ends;
        register_node(object, draw_sprite_shadows);
        body = NODE_BODY(object);
        body->owner = owner;
        body->frame_table_slot = frame_table_slot;
        if (mode != TRACKED_SHADOW_STANDARD) {
            body->mode_value = 0x7F80;
        } else {
            body->mode_value = 0x7FC0;
        }
        body->mode = mode;
    }
    return object;
}

/* Remove the first active tracked effect attached to this owner. */
void retire_first_tracked_effect_by_owner(ObjectNodeHeader *owner) {
    ObjectNodeHeader *node;

    node = active_node_list_head;
    if (node != NULL) {
        do {
            TrackedSpriteEffect *effect = NODE_BODY(node);
            if ((node->update_callback == retire_effect_when_owner_or_value_ends) && (effect->owner == owner)) {
                u16 nodeFlags = node->flags;
                s32 sharedFlags = object_flag_block.flags;

                node->flags = nodeFlags | NODE_REMOVE;
                object_flag_block.flags = sharedFlags | OBJECT_REMOVE_PENDING;
                return;
            }
            node = node->next;
        } while (node != NULL);
    }
}

/* Mark completion when the referenced object is flagged or the tracked value is zero. */
void retire_effect_when_owner_or_value_ends(TrackedSpriteEffect *effect) {
    if ((effect->owner->flags & NODE_REMOVE) || *effect->frame_table_slot == NULL) {
        NODE_MARK_REMOVE(effect);
    }
}
