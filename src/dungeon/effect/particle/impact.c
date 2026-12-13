#include "dungeon/effect/shaded_quad_scratch.h"
#include "shared/vector.h"
#include "shared/audio_commands.h"
#include "sdk/libc.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/level/terrain_surface_height_g00351.h"
#include "slus.h"
/* Map surface queries, particle bursts, owner-following effects, and linked mesh rendering. */

struct ObjectPosition;
#include "dungeon/effect/particle/impact.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/particle.h"
#include "engine/audio.h"
#include "engine/resource.h"
#include "sdk/libgpu.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

void (*const dungeon_19de800_entry)(ImpactFadeSpell *effect) = advance_particle_fade_and_cleanup;
const ImpactGrid impact_grid_offsets = {{
    {-1,-1}, {0,-1}, {1,-1}, {-1,0}, {0,0}, {1,0}, {-1,1}, {0,1}, {1,1}
}};
const OffsetTable impact_direction_steps = {{{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}}};
#include "common.h"
#include "shared/game_work.h"

/* Finds a map polygon at the query position using containment and plane height. */
Primitive *find_impact_surface_polygon(s32 world_x, s32 world_y, s16 min_height) {
    Work *scratch;
    Primitive *polygon;
    Vertex *vertices;
    Vertex *planes;
    Primitive *best_polygon;
    TerrainMapCell *map_entry;
    WorkPair *vertex_xy;
    Vertex *plane_vertex;
    MapGrid *map_data;
    Vertex *plane;
    s16 cell_index;
    s32 height;
    u16 cell_x;
    u16 cell_y;

    scratch = (Work *)0x1F800000;
    scratch->query.best_height = 0x400;
    scratch->query.query_x = world_x & 0x3F;
    scratch->query.query_y = world_y & 0x3F;
    scratch->query.limit = min_height;

    cell_index = (u16)world_x >> 6;
    scratch->query.cell_index = cell_index;
    map_data = &g_game_work.map;
    cell_index += ((u16)world_y >> 6) << map_data->shiftX;
    scratch->query.cell_index = cell_index;
    map_entry = (TerrainMapCell *)((long)cell_index * sizeof(TerrainMapCell) +
                                   (unsigned long)map_data->cells);
    vertices = map_data->vertices;
    planes = map_data->surface_planes;
    best_polygon = 0;
    if (map_entry->face_index != 0) {
        scratch->query.face_offset = -map_entry->height_offset;
        best_polygon = map_data->cell_faces[map_entry->face_index];
        polygon = best_polygon;
        if (planes[best_polygon->next].z < -0x7FF) {
            do {
                if ((polygon->flags & 1) == 0) {
                    cell_x = scratch->query.query_x;
                    cell_y = scratch->query.query_y;

                    /* Copy the packed X/Y pair before subtracting the query point. */
                    vertex_xy = (WorkPair *)((unsigned long)polygon->v0 * sizeof(Vertex) +
                                             (unsigned long)vertices);
                    scratch->p0.word = vertex_xy->word;
                    scratch->p0.half.x -= cell_x;
                    scratch->p0.half.y -= cell_y;

                    vertex_xy = (WorkPair *)((unsigned long)polygon->v1 * sizeof(Vertex) +
                                             (unsigned long)vertices);
                    scratch->p1.word = vertex_xy->word;
                    scratch->p1.half.x -= cell_x;
                    scratch->p1.half.y -= cell_y;

                    vertex_xy = (WorkPair *)((unsigned long)polygon->v3 * sizeof(Vertex) +
                                             (unsigned long)vertices);
                    scratch->p2.word = vertex_xy->word;
                    scratch->p2.half.x -= cell_x;
                    scratch->p2.half.y -= cell_y;

                    vertex_xy = (WorkPair *)((unsigned long)polygon->v2 * sizeof(Vertex) +
                                             (unsigned long)vertices);
                    scratch->p3.word = vertex_xy->word;
                    scratch->p3.half.x -= cell_x;
                    scratch->p3.half.y -= cell_y;

                    if (is_point_in_quad(scratch) != 0) {
                        plane = (Vertex *)((unsigned long)polygon->next * sizeof(Vertex) +
                                          (unsigned long)planes);
                        plane_vertex = (Vertex *)((unsigned long)polygon->v0 * sizeof(Vertex) +
                                                 (unsigned long)vertices);
                        height =
                            (plane->x *
                             (plane_vertex->x -
                              (s16)scratch->query.query_x) +
                             plane->y *
                             (plane_vertex->y -
                              (s16)scratch->query.query_y) +
                             plane->z *
                             plane_vertex->z) /
                            plane->z;
                        scratch->query.candidate_height = height;
                        height += scratch->query.face_offset;
                        scratch->query.candidate_height = height;
                        if (height >= scratch->query.limit &&
                            height < scratch->query.best_height) {
                            best_polygon = polygon;
                            scratch->query.best_height = height;
                        }
                    }
                }

                if ((polygon->kind & 0xF) == 1) {
                    if (polygon->flags < 0) {
                        break;
                    }
                    if ((polygon->kind & 0xF0) != 0) {
                        polygon += (polygon->kind >> 4) + 1;
                        continue;
                    }
                }
                polygon++;
            } while (planes[polygon->next].z < -0x7FF);
        }
    }

    return best_polygon;
}

#include "shared/object_flags.h"

typedef struct ScalingImpactBody {
    u8 pad_00[0x20];
    ObjectNodeHeader *scale_target;
    u8 pad_24[4];
    s16 ticks_left;
    s16 unk_2A;
} ScalingImpactBody;

/* Adjusts node scale by countdown phase, restoring unity and setting completion flags at the end. */
void scale_effect_by_phase(ScalingImpactBody *effect)
{
    u32 scale_x;
    u32 scale_y;
    s32 ticks_left;
    s16 next_ticks;
    u16 old_scale;
    u16 new_scale;
    SpriteFrameState *sprite;

    ticks_left = effect->ticks_left;
    impact_effect_update_flag = 1;

    {
        ObjectNodeHeader *parent;

        parent = effect->scale_target;
        sprite = parent->sprite;
    }

    if (ticks_left >= 0x1F) {
        scale_x = sprite->scale_x;
        scale_y = sprite->scale_y;
        scale_x += 0x88;
        scale_y += 0x88;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
    } else if (ticks_left >= 0x19) {
        scale_x = sprite->scale_x - 0x88;
        scale_y = sprite->scale_y - 0x88;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
    } else if (ticks_left >= 0x10) {
        scale_x = sprite->scale_x + 0x88;
        scale_y = sprite->scale_y + 0x88;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
    } else if (ticks_left >= 0xA) {
        scale_x = sprite->scale_x - 0x88;
        scale_y = sprite->scale_y - 0x88;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
    } else {
        old_scale = sprite->scale_x;
        if (old_scale < 0x1000U) {
            new_scale = old_scale + 0x88;
            sprite->scale_x = new_scale;
            if ((u16)new_scale >= 0x1001U) {
                sprite->scale_x = 0x1000U;
            }
        }

        old_scale = sprite->scale_y;
        if (old_scale < 0x1000U) {
            new_scale = old_scale + 0x88;
            sprite->scale_y = new_scale;
            if ((u16)new_scale >= 0x1001U) {
                sprite->scale_y = 0x1000U;
            }
        }
    }

    next_ticks = effect->ticks_left - 1;
    effect->ticks_left = next_ticks;
    if ((next_ticks << 16) <= 0) {
        sprite->scale_y = 0x1000U;
        sprite->scale_x = 0x1000U;
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

typedef struct S_800244BC_3 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_800244BC_3;

/* Creates an object at the supplied position and initializes its state and appearance. */
void create_scaling_impact_sprite(ObjectNodeHeader *scale_target, S_800244BC_3 *source_pos)
{
    ObjectNodeHeader *object;
    ScalingImpactBody *state;
    ObjectPosition *position;
    SpriteFrameState *appearance;
    u16 render_flags;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        state = NODE_BODY(object);
        state->ticks_left = 0x27;
        state->unk_2A = 0x27;
        state->scale_target = scale_target;
        object->update_callback = scale_effect_by_phase;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.v = source_pos->unk_00;
        position->y.v = source_pos->unk_04;
        position->z.v = source_pos->unk_08;
        appearance = object->sprite;
        render_flags = appearance->flags;
        appearance->scale_y = 0x1000;
        appearance->scale_x = 0x1000;
        appearance->color.c.b = 0x80;
        appearance->color.c.g = 0x80;
        appearance->color.c.r = 0x80;
        appearance->flags = render_flags | 0x80;
    }
}

/* Complete callable clone in selector 72. */

/* Returns a uniform random sample in [0, limit) by rejection: the rand() bits are masked down to the
 * smallest bit range that covers limit, and the draw repeats while it is out of range.  Zero when limit is zero. */
s32 random_below_limit(s32 limit) {
    s32 sample;

    sample = 0;
    if (limit != 0) {
        if (limit < 5) {
            do {
                sample = (rand() & 0xC) >> 2;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x11) {
            do {
                sample = (rand() & 0xF0) >> 4;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x41) {
            do {
                sample = (rand() & 0xFC) >> 2;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x101) {
            do {
                sample = (rand() & 0xFF0) >> 4;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x1001) {
            do {
                sample = rand() & 0xFFF;
            } while (sample >= limit);
            return sample;
        }
        do {
            sample = rand() & 0xFFFF;
        } while (sample >= limit);
    }

    return sample;
}


/* Advance effect motion and animation, then mark it finished when its lifetime expires. */
void update_impact_particle_slow_shrink(ImpactParticleWork *effect, ObjectPosition *position, SpriteFrameState *visual) {
    s32 accel_y;
    s32 accel_z;
    u16 frame_count;
    u16 frames_left;

    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;
    accel_y = effect->accel_y;
    accel_z = effect->accel_z;
    effect->velocity_x += effect->accel_x;
    effect->velocity_y += accel_y;
    effect->velocity_z += accel_z;
    visual->scale_x -= 0xC8;
    visual->scale_y -= 0xC8;
    frame_count = effect->anim_ticks;
    impact_effect_update_flag = 1;
    frame_count += 1;
    effect->anim_ticks = frame_count;
    if (!(frame_count & 1)) {
        advance_sprite_animation_and_textures(visual);
    }
    frames_left = effect->ticks_left - 1;
    effect->ticks_left = frames_left;
    if ((frames_left << 0x10) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

#include "shared/dungeon_sprite_data.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct ShrinkingEntryEffectBody {
    u8 pad_00[0x20];
    ObjectNodeHeader *target;
    u8 pad_24[4];
    s16 ticks_left;
    s16 initial_ticks;
} ShrinkingEntryEffectBody;


/* Shrink the effect, spawn inward-moving particles, and finish when its timer expires. */
void shrink_effect_and_spawn_particles(ShrinkingEntryEffectBody *effect, ObjectPosition *origin)
{
    ActorRecord *actor;
    u16 offset_x;
    s32 velocity_x;
    s16 next_timer;
    s16 color_channel;
    s16 particle_index;
    s32 offset_y;
    s32 offset_z;
    s32 random_bits;
    u16 next_scale_x;
    u16 next_scale_y;
    u32 scale_x;
    u16 scale_y;
    s16 timer;
    ObjectPosition *position;
    ImpactParticleWork *particle_state;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;

    impact_effect_update_flag = 1;
    offset_x = (rand() & 0x3F) - 0x20;
    offset_y = (rand() & 0x3F) - 0x20;
    random_bits = rand();
    object = effect->target;
    position = object->position;
    sprite = object->sprite;
    origin->x.v = position->x.v;
    origin->y.v = position->y.v;
    offset_z = (random_bits & 0x3F) - 0x20;
    origin->z.v = position->z.v;
    scale_x = sprite->scale_x;
    actor = NODE_BODY(object);
    if (scale_x >= 0x801U) {
        next_scale_x = scale_x - 0x50;
        sprite->scale_x = next_scale_x;
        if ((u32)(next_scale_x & 0xFFFF) < 0x800U) {
            sprite->scale_x = 0x800U;
        }
    }
    scale_y = sprite->scale_y;
    if (scale_y >= 0x801U) {
        next_scale_y = scale_y - 0x50;
        sprite->scale_y = next_scale_y;
        if ((u32)(next_scale_y & 0xFFFF) < 0x800U) {
            sprite->scale_y = 0x800U;
        }
    }
    if (effect->ticks_left >= 0xB) {
        particle_index = 0;
        for (; particle_index < 4; particle_index++) {
            object = allocate_flagged_object_node(0x212);
            if (object == NULL) {
                continue;
            }
            particle_state = NODE_BODY(object);
            particle_state->ticks_left = 0x14;
            object->update_callback = update_impact_particle_slow_shrink;
            register_node(object, project_sprite_chain);
            sprite = object->sprite;
            sprite->tpage_abr = 0x20;
            sprite->flags |= 0xC;
            position = object->position;
            position->x.w.i =
                origin->x.w.i + offset_x;
            object->position->y.w.i =
                origin->y.w.i + offset_y;
            object->position->z.w.i =
                origin->z.w.i + offset_z - 0x10;
            velocity_x = 0 - ((s32)(offset_x << 0x10) >> 7);
            particle_state->accel_x = velocity_x;
            particle_state->accel_y =
                0 - ((s32)(offset_y << 0x10) >> 7);
            particle_state->accel_z =
                0 - ((s32)(offset_z << 0x10) >> 7);
            sprite = object->sprite;
            sprite->scale_y = 0x1000;
            sprite->scale_x = 0x1000;
            color_channel = random_below_limit(3);
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            if (color_channel == 0) {
                sprite->color.c.r = 0x10;
            }
            if (color_channel == 1) {
                sprite->color.c.g = 0x10;
            }
            if (color_channel == 2) {
                sprite->color.c.b = 0x10;
            }
            sprite->clut = 0x7DCF;
            sprite->flags |= 0x100;
            select_record_entry_and_value(sprite, effect_sprite_sources, 0);
        }
    }
    timer = effect->ticks_left;
    next_timer = timer - 1;
    effect->ticks_left = next_timer;
    if (next_timer <= 0) {
        effect->ticks_left = timer;
        if (g_dungeon_status.pending_display_owner == NULL) {
            g_dungeon_status.pending_display_owner = effect->target;
        }
        object = effect->target;
        set_or_clear_actor_status_slot(NODE_BODY(object), 0x18, 0x14);
        actor->hp = 0;
        actor->hp_delta = -1;
        actor->target = dungeon_actor_ring_anchor;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

#include "m2c_compat.h"

/* Create and initialize an effect at the supplied position. */
void create_shrinking_entry_particle_effect(ObjectNodeHeader *target, ObjectPosition *position) {
    ObjectNodeHeader *effect;
    ShrinkingEntryEffectBody *effect_state;
    ObjectPosition *effect_position;
    SpriteFrameState *render_state;

    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_left = 0x1E;
        effect_state->initial_ticks = 0x1E;
        effect_state->target = target;
        effect->update_callback = shrink_effect_and_spawn_particles;
        register_node(effect, project_sprite_chain);
        effect_position = effect->position;
        effect_position->x.v = position->x.v;
        effect_position->y.v = position->y.v;
        effect_position->z.v = position->z.v;
        render_state = effect->sprite;
        render_state->flags |= 0x80;
    }
}

/* Complete callable clone in selector 72. */
#include "shared/entity.h"

/* Clears flag 0x2000 on every object in the circular list. */
void clear_circular_list_flags(void)
{
    ActorRecord *link;
    ObjectNodeHeader *object;
    ActorRecord *head;
    ActorRecord *first;
    ObjectNodeHeader *next_node;
    /* The initial address and the flag mask share a register. */
    s32 next;

    link = primary_actor_record;
    /* next_actor_header links to the next object's header; its record follows the header */
    next = (s32)(unsigned long)link->next_actor_header;
    first = link;
    next += 0x20;
    link = (ActorRecord *)next;
    if (link == first) {
        return;
    }
    head = first;
    do {
        object = NODE_HEADER(link);
        next = object->flags;
        next &= 0xDFFF;
        object->flags = next;
        next_node = link->next_actor_header;
        link = NODE_BODY(next_node);
    } while (link != head);
}

#include "shared/gpu_packets.h"
#include "sdk/libgte.h"

#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"


/* Projects a textured quad and adds it to the ordering table when visible. */
void project_visible_textured_quad(ImpactParticleWork *quad, ObjectPosition *position, SpriteFrameState *render_state, s16 depth_bias)
{
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    POLY_GT4 *packet;
    s32 *packet_words;
    u8 *texture;
    s32 ot_index;
    u16 draw_flags;
    u8 texture_flags;
    MATRIX matrix;

    GpuContext *context = g_game_work.draw_buffer;

    scratch->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_state->flags |= 0x8000;

    PushMatrix();

    scratch->scale.vz = 0x2000;
    scratch->scale.vy = 0x2000;
    scratch->scale.vx = 0x2000;
    scratch->angles.vx = render_state->angle_x;
    scratch->angles.vz = render_state->angle_z;
    scratch->angles.vy = render_state->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = render_state->source;
    scratch->render_flags = render_state->flags;
    packet = g_game_work.draw_buffer->packetCursor;
    /* RotAverage4 writes packed XY pairs. Each preceding word holds the corner color. */
    packet_words = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = packet + 1;

    scratch->vertices[0].vx = quad->corners[0].x;
    scratch->vertices[1].vx = quad->corners[1].x;
    scratch->vertices[2].vx = quad->corners[2].x;
    scratch->vertices[3].vx = quad->corners[3].x;
    scratch->vertices[0].vy = quad->corners[0].y;
    scratch->vertices[1].vy = quad->corners[1].y;
    scratch->vertices[2].vy = quad->corners[2].y;
    scratch->vertices[3].vy = quad->corners[3].y;
    scratch->vertices[0].vz = quad->corners[0].z;
    scratch->vertices[1].vz = quad->corners[1].z;
    scratch->vertices[2].vz = quad->corners[2].z;
    scratch->vertices[3].vz = quad->corners[3].z;

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                             &scratch->vertices[2], &scratch->vertices[3],
                             &packet_words[2], &packet_words[5],
                             &packet_words[8], &packet_words[11],
                             &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < 0x1E0) {
        if ((((u16)(packet->x0 + 0x20) < 0x181) &&
             ((u16)(packet->y0 + 0x20) < 0x121)) |
            (((u16)(packet->x1 + 0x20) < 0x181) &&
             ((u16)(packet->y1 + 0x20) < 0x121)) |
            (((u16)(packet->x2 + 0x20) < 0x181) &&
             ((u16)(packet->y2 + 0x20) < 0x121)) |
            (((u16)(packet->x3 + 0x20) < 0x181) &&
             ((u16)(packet->y3 + 0x20) < 0x121))) {
            render_state->flags &= 0x7FFF;
            packet->clut = *(u16 *)&quad->face.pad08[2];
            packet->tpage = *(u16 *)&quad->face.pad08[6];
            packet->u0 = quad->face.pad08[0];
            packet->u1 = quad->face.pad08[4];
            packet->u2 = quad->face.pad12[0];
            packet->u3 = quad->face.pad12[2];
            packet->v0 = quad->face.pad08[1];
            packet->v1 = quad->face.pad08[5];
            packet->v2 = quad->face.pad12[1];
            packet->v3 = quad->face.pad12[3];
            packet_words[1] = quad->colors[0].word;
            packet_words[4] = quad->colors[1].word;
            packet_words[7] = quad->colors[2].word;
            packet_words[10] = quad->colors[3].word;

            SetPolyGT4(packet);

            texture_flags = texture[1];
            render_state->color.c.code = texture_flags;
            draw_flags = scratch->render_flags;
            if (draw_flags & 8) {
                render_state->color.c.code = (draw_flags & 4) ?
                    (texture_flags | 2) : (texture_flags & 0xFD);
            }

            packet->code |= render_state->color.c.code;
            packet->tag = (packet->tag & 0xFF000000) |
                (scratch->ordering_table[scratch->ot_index] & 0x00FFFFFF);

            scratch->ordering_table[scratch->ot_index] =
                (scratch->ordering_table[scratch->ot_index] & 0xFF000000) |
                ((u32)packet & 0x00FFFFFF);
        }
    }

    PopMatrix();
}

/* Complete callable clone in selector 72. */

/* Draw each linked mesh with zero depth bias; follow the node stored before its mesh. */
s32 draw_linked_meshes(ImpactParticleWork *initial_mesh, ObjectPosition *transform, SpriteFrameState *object) {
    ImpactParticleWork *mesh = initial_mesh;
    ObjectNodeHeader *node;

    for (;;) {
        project_visible_textured_quad(mesh, transform, object, 0);
        /* the preceding header's +0x18 holds the next node */
        node = NODE_HEADER(mesh)->chain_next;
        if (node == 0) {
            return 0;
        }
        mesh = NODE_BODY(node);
        transform = node->position;
        object = node->sprite;
    }
}


/* Updates motion and rotation and marks the object finished when flagged or expired. */
void advance_rotating_ballistic_particle_and_expire(ImpactParticleWork *state, ObjectPosition *position, SpriteFrameState *render_state) {
    s32 x_step;
    s32 y_step;
    s32 z_step;
    u16 end_flag;
    u16 ticks_left;
    u16 frame_count;

    frame_count = state->anim_ticks;
    impact_effect_update_flag = 1;
    frame_count = frame_count + 1;
    state->anim_ticks = frame_count;
    if (!(frame_count & 1)) {
        advance_sprite_animation_and_textures(render_state);
    }
    if (state->axis_or_base_x == 0) {
        render_state->angle_x = render_state->angle_x + 0x190;
    }
    if (state->axis_or_base_x == 1) {
        render_state->angle_z = render_state->angle_z + 0x190;
    }
    x_step = state->velocity_x;
    state->velocity_z += state->accel_z;
    if (x_step < 0) {
        x_step += 0xFFFF;
    }
    position->x.w.i = (u16)position->x.w.i + (x_step >> 16);
    y_step = state->velocity_y;
    if (y_step < 0) {
        y_step += 0xFFFF;
    }
    position->y.w.i = (u16)position->y.w.i + (y_step >> 16);
    z_step = state->velocity_z;
    if (z_step < 0) {
        z_step += 0xFFFF;
    }
    position->z.w.i = (u16)position->z.w.i + (z_step >> 16);
    end_flag = render_state->flags & 0x8000;
    render_state->flags = end_flag;
    if ((end_flag != 0) || (ticks_left = state->ticks_left - 1,
                            state->ticks_left = ticks_left,
                            ((ticks_left << 16) <= 0))) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}


/* Spawns four textured particles with randomized positions, motion, and rotation. */
void spawn_randomized_textured_particles(struct OwnerFollowingWork *unused_source, s32 center_x, s16 center_y, s16 center_z)
{
    s32 saved_x;
    s16 iteration;
    ObjectNodeHeader *particle;
    ImpactParticleWork *particle_work;
    SpriteFrameState *transform;
    Primitive *quad_template;
    s32 tile_u;
    s32 tile_v;
    s32 uv_span;
    s32 tile_size;
    s32 min_u;
    u16 end_u;
    s32 min_v;
    u16 end_v;
    s32 tile_offset;
    s32 uv_scratch;
    s32 tile_end_offset;
    s16 tile_max;
    s16 tile_min;
    s32 brightness;
    s32 position_jitter;
    s32 min_x;
    s16 quad_word_4;

    iteration = 0;
    saved_x = center_x;
    brightness = 0x80;
    do {
        particle = allocate_flagged_object_node(0x212);
        particle_work = NODE_BODY(particle);
        if (particle != 0) {
            particle_work->ticks_left = 0x78;
            particle_work->axis_or_base_x = rand() & 1;
            particle->update_callback = advance_rotating_ballistic_particle_and_expire;
            register_node(particle, draw_linked_meshes);

            transform = particle->sprite;
            transform->tpage_abr = 0x20;
            transform->flags |= 0xC;

            position_jitter = rand();
            min_x = saved_x - 0x20;
            (particle->position)->x.w.i = min_x + (position_jitter & 0x3F);
            position_jitter = rand() & 0x3F;
            quad_word_4 = center_y - 0x20;
            (particle->position)->y.w.i = quad_word_4 + position_jitter;
            (particle->position)->z.w.i = center_z;
            quad_template = find_impact_surface_polygon((u16)saved_x, (u16)center_y, center_z);
            particle_work->face = *quad_template;

            if (particle_work->face.pad08[0] > particle_work->face.pad12[0]) {
                min_u = particle_work->face.pad12[0];
                end_u = particle_work->face.pad08[0] + 1;
            } else {
                min_u = particle_work->face.pad08[0];
                end_u = particle_work->face.pad12[0] + 1;
            }

            if (particle_work->face.pad08[1] > particle_work->face.pad08[5]) {
                min_v = particle_work->face.pad08[5];
                end_v = particle_work->face.pad08[1] + 1;
            } else {
                min_v = particle_work->face.pad08[1];
                end_v = particle_work->face.pad08[5] + 1;
            }

            tile_u = rand() & 3;
            tile_v = rand() & 3;
            uv_span = end_u - min_u;
            if (uv_span < 0) {
                uv_span += 3;
            }
            tile_offset = tile_u;
            uv_scratch = tile_offset + 1;
            tile_size = uv_span >> 2;
            tile_end_offset = uv_scratch * tile_size;
            tile_offset = tile_offset * tile_size;
            uv_span = end_v - min_v;
            uv_scratch = min_u;
            tile_max = uv_scratch + tile_end_offset;
            tile_max -= 1;
            particle_work->face.pad08[4] = tile_max;
            particle_work->face.pad08[0] = tile_max;
            tile_min = uv_scratch + tile_offset;
            particle_work->face.pad12[2] = tile_min;
            particle_work->face.pad12[0] = tile_min;

            if (uv_span < 0) {
                uv_span += 3;
            }
            tile_offset = tile_v;
            uv_scratch = tile_offset + 1;
            tile_size = uv_span >> 2;
            tile_end_offset = uv_scratch * tile_size;
            tile_offset = tile_offset * tile_size;
            uv_scratch = min_v;
            tile_max = uv_scratch + tile_end_offset;
            tile_max -= 1;
            particle_work->face.pad12[3] = tile_max;
            particle_work->face.pad08[5] = tile_max;
            tile_min = uv_scratch + tile_offset;
            particle_work->face.pad12[1] = tile_min;
            particle_work->face.pad08[1] = tile_min;

            transform = particle->sprite;
            transform->scale_y = 0x1000;
            transform->scale_x = 0x1000;

            particle_work->corners[0].x = (rand() & 3) - 5;
            particle_work->corners[0].y = (rand() & 3) - 2;
            particle_work->corners[0].z = (rand() & 3) - 5;
            particle_work->corners[1].x = (rand() & 3) + 1;
            particle_work->corners[1].y = (rand() & 3) - 2;
            particle_work->corners[1].z = (rand() & 3) - 5;
            particle_work->corners[2].x = (rand() & 3) - 5;
            particle_work->corners[2].y = (rand() & 3) - 2;
            particle_work->corners[2].z = (rand() & 3) + 1;
            particle_work->corners[3].x = (rand() & 3) + 1;
            particle_work->corners[3].y = (rand() & 3) - 2;
            particle_work->corners[3].z = (rand() & 3) + 1;

            particle_work->colors[0].c.b = brightness;
            particle_work->colors[0].c.g = brightness;
            particle_work->colors[0].c.r = brightness;
            particle_work->colors[1].c.b = brightness;
            particle_work->colors[1].c.g = brightness;
            particle_work->colors[1].c.r = brightness;
            particle_work->colors[2].c.b = brightness;
            particle_work->colors[2].c.g = brightness;
            particle_work->colors[2].c.r = brightness;
            particle_work->colors[3].c.b = brightness;
            particle_work->colors[3].c.g = brightness;
            particle_work->colors[3].c.r = brightness;

            transform->angle_x = rand() & 0xFFF;
            transform->angle_y = rand() & 0xFFF;
            transform->angle_z = rand() & 0xFFF;
            particle_work->velocity_x = ((rand() & 0x7FFF) - 0x4000) << 5;
            particle_work->velocity_y = ((rand() & 0x7FFF) - 0x4000) << 5;
            particle_work->velocity_z =
                (((rand() & 0x7FFF) - 0x6000) << 6) + (s32)0xFFFE0000;
            particle_work->accel_z = 0x10000;

            transform->color.c.b = brightness;
            transform->color.c.g = brightness;
            transform->color.c.r = brightness;
            select_record_entry_and_value(transform, effect_sprite_sources, 0);
        }
        tile_max = iteration + 1;
        iteration = tile_max;
    } while (tile_max < 4);
}


/* Applies a coordinate update and triggers effects when the queried value is within bounds. */
void check_height_and_burst(ObjectNodeHeader *node, s32 raw_x, s32 raw_y, s32 raw_upper, s16 lower_bound) {
    s32 x = raw_x;
    s32 y = raw_y;
    u16 call_x = x;
    u16 call_y = y;
    struct OwnerFollowingWork *source = NODE_BODY(node);
    s32 upper = (s16)raw_upper;
    s32 shifted_lower;
    s32 lower;
    s32 query_x;
    s32 query_y;
    s16 query_value;

    if (upper < 0x200) {
        query_x = call_x & 0xFFFF;
        query_y = call_y & 0xFFFF;
        shifted_lower = lower_bound << 16;
        lower = shifted_lower >> 16;
        query_value = sample_terrain_surface_height(query_x, query_y, lower);
        if (query_value < upper && query_value >= lower) {
            raw_x = (s16)x;
            raw_y = (s16)y;
            spawn_randomized_textured_particles(source, raw_x, raw_y, upper);
            initialize_timed_motion_step(6, 12);
            play_sound_if_enabled(0x50B);
        }
    }
}


/* Mark and process entries at the given coordinates with thresholds in the specified range. */
void spawn_shrinking_particles_at_tile(void *list_head, s32 x, s32 y, s16 upper_bound, s16 lower_bound) {
    s32 match_x = x;
    s32 match_y = y;
    s32 upper_limit;
    s32 lower_limit;
    s16 threshold;
    u16 flags;
    ObjectPosition *range_data;
    SpriteFrameState *position_data;
    ObjectNodeHeader *entry;
    ActorRecord *list_link;
    ActorRecord *head;

    list_link = list_head;
    head = list_link;
    list_head = list_link->next_actor_header;
    list_link = NODE_BODY(list_head);
    list_head = list_link;
    if (list_link != head) {
        upper_limit = upper_bound;
        lower_limit = lower_bound;
        entry = NODE_HEADER(list_head);
        do {
            position_data = NODE_HEADER(list_link)->sprite;
            range_data = entry->position;
            if ((position_data->tile_x == (match_x & 0xFFFF)) &&
                (position_data->tile_y == (match_y & 0xFFFF))) {
                threshold = range_data->z.w.i;
                if ((upper_limit >= threshold) && (lower_limit < threshold)) {
                    flags = entry->flags;
                    if (!(flags & 0x2000)) {
                        entry->flags = flags | 0x2000;
                        create_shrinking_entry_particle_effect(entry, range_data);
                    }
                }
                list_link = NODE_BODY(list_link->next_actor_header);
            } else {
                list_link = NODE_BODY(list_link->next_actor_header);
            }
            entry = NODE_HEADER(list_link);
        } while (list_link != head);
    }
}


typedef struct {
    s32 words[4];
} __attribute__((packed)) Copy16;

typedef struct S_80025FB0_0 {
    Copy16 words;
    s16 unk_10;
    s8 unk_12;
    s8 unk_13;
    s8 unk_14;
    s8 unk_15;
} S_80025FB0_0;   /* arg1 in copy_effect_transform */

typedef struct S_80025FB0_1 {
    Copy16 words;
    s16 unk_10;
    u8 pad_12[0x2];
    s32 unk_14;
    s32 unk_18;
    s32 unk_1C;
} S_80025FB0_1;   /* arg0 in copy_effect_transform */

/* The leading 0x20 bytes receive the expanded sprite-entry transform. */
typedef struct OwnerFollowingWork {
    S_80025FB0_1 transform;
    ObjectNodeHeader *owner;
    u8 pad_24[8];
    u16 state;
    u8 pad_2E[2];
    u16 move_ticks;
    u16 anim_ticks;
    s16 entry_step;
    u16 spawn_angle; /* the angle its creator spawned it at */
    s16 max_index;
    s16 min_index;
    u8 pad_3C[0x14];
    s32 rise_speed;
    u8 pad_54[8];
    s32 rise_accel;
} OwnerFollowingWork;

/* Updates an owner-following effect or its fade, wait, and rising phases. */
void update_owner_following_effect(OwnerFollowingWork *effect_in, ObjectPosition *position_in, SpriteFrameState *visual_in)
{
    ImpactGrid offsets;
    ObjectNodeHeader *owner;
    ObjectPosition *owner_pos;
    SpriteFrameState *owner_visual;
    ActorRecord *world;
    s32 fade;
    s32 half_tile;
    u16 flags;
    s32 state;
    s32 rise_speed;
    s16 column;
    s16 row;
    s16 next_tick;
    s32 move_ticks;
    s32 anim_ticks;
    SignedPair16 *point;

    offsets = impact_grid_offsets;

    impact_effect_update_flag = 1;
    half_tile = 0x20;
    visual_in->tpage_abr = half_tile;
    visual_in->flags |= 0xC;
    owner = effect_in->owner;
    world = primary_actor_record;

    if (owner == 0) {
        state = (s16)effect_in->state;
        switch (state) {
        case 0:
            move_ticks = effect_in->move_ticks;
            anim_ticks = effect_in->anim_ticks;
            move_ticks--;
            anim_ticks++;
            effect_in->anim_ticks = anim_ticks;
            anim_ticks = (anim_ticks << 16) >> 16;
            effect_in->move_ticks = move_ticks;
            if (anim_ticks < 0x19) {
                fade = anim_ticks << 8;
                visual_in->offset_x = fade;
                visual_in->scale_y = fade;
                visual_in->scale_x = fade;
                effect_in->min_index = 0;
                effect_in->max_index = 1;
                effect_in->entry_step = 1;
                step_entry_index_clamped(visual_in, &effect_in->entry_step,
                              effect_in->min_index, effect_in->max_index);
                copy_effect_transform(&effect_in->transform, visual_in->frame_entry);
                break;
            }
            effect_in->move_ticks = 0;
            effect_in->anim_ticks = 0;
            effect_in->state = effect_in->state + 1;
            break;
        case 1:
            next_tick = effect_in->anim_ticks + 1;
            effect_in->anim_ticks = next_tick;
            if (next_tick & 1) {
                effect_in->min_index = state;
                effect_in->max_index = 0xF;
                effect_in->entry_step = state;
                step_entry_index_clamped(visual_in, &effect_in->entry_step,
                              effect_in->min_index, effect_in->max_index);
                copy_effect_transform(&effect_in->transform, visual_in->frame_entry);
            }
            if (primary_actor_record->action_timer == 0) {
                effect_in->move_ticks = 0;
                effect_in->rise_speed = 0x200000;
                effect_in->rise_accel = 0;
                effect_in->state = effect_in->state + 1;
            }
            break;
        case 2:
        {
            s16 base_x;
            s16 base_y;
            s32 pos_x;
            s32 pos_y;
            s32 biased_x;
            s32 biased_y;

            position_in->velocity_z.v = position_in->z.v;
            rise_speed = effect_in->rise_speed + effect_in->rise_accel;
            effect_in->rise_speed = rise_speed;
            position_in->z.v += rise_speed;
            pos_x = position_in->x.w.i;
            biased_x = pos_x - 0x20;
            if (biased_x < 0) {
                biased_x = pos_x + 0x1F;
            }
            pos_y = position_in->y.w.i;
            biased_y = pos_y - 0x20;
            if (biased_y < 0) {
                biased_y = pos_y + 0x1F;
            }
            base_x = (u32)biased_x >> 6;
            base_y = (u32)biased_y >> 6;

            column = 0;
            do {
                row = 0;
                do {
                    s32 point_offset;
                    s32 offset_x;
                    u16 tile_x;
                    u16 tile_y;
                    point_offset = column * sizeof(SignedPair16) +
                                   row * 3 * sizeof(SignedPair16);
                    point = &offsets.points[point_offset / sizeof(SignedPair16)];
                    spawn_shrinking_particles_at_tile(world,
                                  (tile_x = point->x, tile_x = (base_x + tile_x) & 0xFFFF),
                                  (tile_y = base_y + point->y),
                                  position_in->z.w.i,
                                  (s16)((u16)position_in->z.w.i - 0x40));
                    offset_x = (s16)point->x;
                    check_height_and_burst(NODE_HEADER(effect_in),
                                  (s16)((u16)position_in->x.w.i + (offset_x << 6)),
                                  (s16)((u16)position_in->y.w.i + ((s32)((u32)(u16)point->y << 16) >> 10)),
                                  position_in->z.w.i, (s16)(position_in->velocity_z.v >> 16));
                    row++;
                } while (row < 3);
            } while (++column < 3);

            next_tick = effect_in->move_ticks + 1;
            effect_in->move_ticks = next_tick;
            if (next_tick >= 0x28) {
                D_8002992C = 0;
                D_80028630 = 0;
                /* BYTES: NODE_HEADER(effect_in)->flags changes address calculation vs -2 offset. */
                *(u16 *)((u8 *)effect_in - 2) |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
            break;
        }
    } else {
        if (owner->flags & 0x8000) {
            NODE_HEADER(effect_in)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        owner_pos = owner->position;
        position_in->x.w.i = (u16)owner_pos->x.w.i;
        position_in->y.w.i = (u16)owner_pos->y.w.i;
        position_in->z.w.i = (u16)owner_pos->z.w.i;
        owner = effect_in->owner;
        flags = visual_in->flags;
        owner_visual = owner->sprite;
        flags |= 0xC;
        visual_in->flags = flags;
        visual_in->tpage_abr = half_tile;
        select_mesh_entry(visual_in, owner_visual->frame_index);
        copy_effect_transform(&effect_in->transform, visual_in->frame_entry);
        visual_in->scale_x = owner_visual->scale_x;
        visual_in->scale_y = owner_visual->scale_y;
        visual_in->offset_x = owner_visual->offset_x;
        visual_in->color.word = owner_visual->color.word;
        visual_in->angle_x = owner_visual->angle_x;
        visual_in->angle_y = owner_visual->angle_y;
        visual_in->angle_z = owner_visual->angle_z;
    }
}


typedef unsigned long uptr;

extern ObjectNodeHeader *allocate_list_node(s32, void *);

s32 draw_linked_model_chain(void *, s32, void *);

/* Creates 21 linked objects at an angle-dependent offset, marking them for cleanup if allocation fails. */
s32 func_80025CE8(x, y, z, angle)
u16 x;
u16 y;
u16 z;
u16 angle;
{
    ObjectNodeHeader *objects[21];
    OffsetTable direction_offsets;
    u8 *table_page;
    u32 object_index;
    ObjectNodeHeader **slot;
    ObjectNodeHeader *new_object;
    ObjectNodeHeader *cleanup_object;
    ObjectNodeHeader *current_object;
    ObjectPosition *position;
    SpriteFrameState *render;
    s32 x_offset;
    u16 y_offset;
    OwnerFollowingWork *data_entry;
    OffsetPair *data_entry_2;

    s32 slot_offset;

    s32 failure_index;
    s32 failure_test;
    s32 flag_work;
    s32 index_offset;
    s32 asset_offset;
    u16 render_flags;
    u16 cleanup_flags;
    s32 color;
    uptr alloc_parent;
    s32 predecessor_test;
    u8 *alloc_page;

    direction_offsets = impact_direction_steps;
    object_index = 0;
    do {
        if (((u32)(u16)object_index << 16) != 0) {
            alloc_parent = (uptr)objects[0];
        } else {
            alloc_parent = (uptr)&scene_object_list_anchor;
        }
        new_object = allocate_list_node(0x12, (ObjectNodeHeader *)alloc_parent);
        index_offset = ((s32)(s16)object_index) << 2;
        slot = (ObjectNodeHeader **)((uptr)index_offset + (uptr)objects);
        *slot = new_object;
        if (new_object != 0) {
            color = 0x800000;
            new_object->update_callback = update_owner_following_effect;
            color |= 0x8080;
            data_entry_2 = &direction_offsets.entries[(angle >> 9) & 7];
            x_offset = data_entry_2->x;
            position = (*slot)->position;
            position->x.w.i = x + (x_offset << 7);
            y_offset = data_entry_2->y;
            position->z.w.i = z - 0x90;
            position->y.w.i = y + (((s32)y_offset << 16) >> 9);

            render = (*slot)->sprite;
            asset_offset = (s32)(s16)object_index * 0x10;
            render->angle_z = angle - 0x400;
            render->angle_x = 0x400;
            render->offset_x = 0x1000;
            render->scale_y = 0x1000;
            render->scale_x = 0x1000;
            render->source = owner_following_chain_sources + asset_offset;
            render_flags = render->flags;
            render->tpage_abr = 0x20;
            render->color.word = color;
            render_flags |= 0xC;
            render->flags = render_flags;
            register_node(*slot, draw_linked_model_chain);

            current_object = *slot;
            data_entry = NODE_BODY(current_object);
            if ((s16)object_index != 0) {
                data_entry->owner = objects[0];
            } else {
                /* Keep the page bias on the address load and its inverse on the store. */
                alloc_page = (u8 *)&D_80028630 + 0x79D0;
                *(ObjectPosition **)(alloc_page - 0x79D0) = position;
            }
            render->scale_y = 0;
            render->scale_x = 0;
            render->offset_x = 0;
            data_entry->move_ticks = 0x3C;
            data_entry->spawn_angle = angle;
            data_entry->min_index = 0;
            data_entry->max_index = 0xF;
        } else {
            failure_index = object_index - 1;
            failure_test = failure_index << 16;
            object_index = failure_index;
            failure_index = failure_test;
            if (failure_index >= 0) {
                do {
                    slot_offset = (s32)((u32)object_index << 16);
                    alloc_parent = object_index - 1;
                    predecessor_test = (s32)(alloc_parent << 16);
                    object_index = alloc_parent;
                    slot_offset >>= 14;
                    alloc_page = (u8 *)((uptr)slot_offset + (uptr)objects);
                    alloc_parent = predecessor_test;
                    cleanup_object = *(ObjectNodeHeader **)alloc_page;
                    cleanup_flags = cleanup_object->flags;
                    flag_work = object_flag_block.flags;
                    flag_work |= 0x8000;
                    object_flag_block.flags = flag_work;
                    cleanup_flags |= 0x8000;
                    cleanup_object->flags = cleanup_flags;
                } while ((s32)alloc_parent >= 0);
            }
            return 0;
        }
        failure_index = object_index + 1;
        object_index = failure_index;
        failure_index <<= 16;
    } while ((failure_index >> 16) < 21);
    return (s32)objects[0];
}


/* Copy a compact record, widen its signed fields, and apply zero values when its flag is clear. */
void copy_effect_transform(S_80025FB0_1 *dst, S_80025FB0_0 *src) {
    s32 zero_args[4];
    s32 signed_field;

    dst->words = src->words;
    signed_field = src->unk_10;

    dst->unk_10 = signed_field;
    dst->unk_14 = (s32) src->unk_12;
    dst->unk_18 = (s32) src->unk_13;
    dst->unk_1C = (s32) src->unk_14;
    if (src->unk_15 == 0) {
        zero_args[2] = 0;
        zero_args[1] = 0;
        zero_args[0] = 0;
        ScaleMatrix(dst, zero_args);
    }
}

/* Complete callable clone in selector 72. */

/* update_owner_following_effect selects a transform entry from this sprite source. */
typedef struct ImpactMeshSource {
    u8 pad_00[0xC];
    S_80025FB0_0 *entries;
} ImpactMeshSource;

/* Resolve the current entry, apply an index step, and enforce the index bounds. */
void step_entry_index_clamped(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index) {
    s16 step;
    u32 clamp_flags;
    s8 index;
    s32 initial_index = sprite->frame_index;
    ImpactMeshSource *source = sprite->source;

    sprite->frame_entry = &source->entries[initial_index];
    step = *index_step;
    if (step > 0) {
        sprite->frame_index = sprite->frame_index + 1;
    } else if (step < 0) {
        sprite->frame_index = sprite->frame_index - 1;
    }
    index = sprite->frame_index;
    if (index < (s16)min_index) {
        clamp_flags = sprite->flags | 0x4000;
        sprite->frame_index = min_index;
        sprite->flags = clamp_flags;
        return;
    }
    if (index > (s16)max_index) {
        clamp_flags = sprite->flags | 0x4000;
        sprite->frame_index = max_index;
        sprite->flags = clamp_flags;
        return;
    }
    sprite->flags &= 0xBFFF;
}

/* Complete callable clone in selector 72. */

/* Select the transform entry used by the owner's mesh. */
void select_mesh_entry(SpriteFrameState *sprite, s16 entry_index) {
    ImpactMeshSource *source = sprite->source;

    sprite->frame_entry = &source->entries[entry_index];
}


/* Updates effect motion and visual state, marking the effect inactive when its lifetime expires. */
void update_impact_particle_fast_shrink(ImpactParticleWork *effect, ObjectPosition *position, SpriteFrameState *visual) {
    s32 accel_y;
    s32 accel_z;
    u16 frame;
    u16 ticks_left;

    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;
    accel_y = effect->accel_y;
    accel_z = effect->accel_z;
    effect->velocity_x += effect->accel_x;
    effect->velocity_y += accel_y;
    effect->velocity_z += accel_z;
    visual->scale_x -= 500;
    visual->scale_y -= 500;
    frame = effect->anim_ticks;
    impact_effect_update_flag = 1;
    frame += 1;
    effect->anim_ticks = frame;
    if (!(frame & 1)) {
        advance_sprite_animation_and_textures(visual);
    }
    ticks_left = effect->ticks_left - 1;
    effect->ticks_left = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}


/* Creates a colored effect at an offset position with velocity toward its base. */
void create_impact_particle_at_offset(
    ObjectNodeHeader *unused_owner, s32 unused_1, s32 unused_2, s32 unused_3,
    s32 offset_x, s32 offset_y, s32 offset_z, s32 base_x, s32 base_y, s32 base_z) {
    s16 color_channel;
    ImpactParticleWork *effect_state;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;

    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_left = 0x14;
        effect->update_callback = update_impact_particle_fast_shrink;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->tpage_abr = 0x40;
        sprite->flags = (u16) (sprite->flags | 0xC);
        (effect->position)->x.w.i =
            (s16) (base_x + offset_x);
        (effect->position)->y.w.i =
            (s16) (base_y + offset_y);
        (effect->position)->z.w.i = (s16) (base_z + offset_z);
        effect_state->axis_or_base_x = (s16) base_x;
        effect_state->base_y = (s16) base_y;
        effect_state->base_z = (s16) base_z;
        effect_state->accel_x = (s32) (0 - ((s32) (offset_x << 0x10) >> 7));
        effect_state->accel_y = (s32) (0 - ((s32) (offset_y << 0x10) >> 7));
        effect_state->accel_z = (s32) (0 - ((s32) (offset_z << 0x10) >> 7));
        sprite = effect->sprite;
        sprite->scale_y = 0x3000;
        sprite->scale_x = 0x3000;
        color_channel = random_below_limit(3);
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        if (color_channel == 0) {
            sprite->color.c.r = 0x10;
        }
        if (color_channel == 1) {
            sprite->color.c.g = 0x10;
        }
        if (color_channel == 2) {
            sprite->color.c.b = 0x10;
        }
        sprite->clut = 0x7DCF;
        sprite->flags = (u16) (sprite->flags | 0x100);
        select_record_entry_and_value(sprite, effect_sprite_sources, 0);
    }
}
#include "shared/tile_object.h"
#include "shared/entity_objects.h"

extern void upload_vram_row_and_cache(void *, s32, s32, s32); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */

/* Advances a particle effect through its timed color fade and cleanup states. */
void advance_particle_fade_and_cleanup(ImpactFadeSpell *effect)
{
    s32 rect[2];
    OffsetTable offsets = impact_direction_steps;
    GameWork *colors = &g_game_work;
    s32 state;
    s32 rect_xy;
    s32 rect_size;
    PlayerRecord *owner;
    u16 *context;
    u16 next_state;
    s32 reset_timer;

    state = effect->spell.phase;
    switch (state) {
    case 0:
        select_nearby_target_and_initialize_slot(NODE_HEADER(primary_actor_record), (&view_reference_entity), 8, 0x400);
        rect_xy = 0x010003A0;
        rect_size = 0x00400020;
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        rect[0] = rect_xy;
        rect[1] = rect_size;
        decode_and_upload_image(particle_fade_image, rect);
        upload_vram_row_and_cache(particle_fade_pixels, 0x7AC0, 1, 2);
        clear_circular_list_flags();

        owner = (PlayerRecord *)primary_actor_record;
        owner->trail_sprite_source = 0;
        owner->actor.action_timer = 30;
        next_state = effect->spell.phase;
        impact_effect_update_flag = 1;
        effect->unk_2A = 0;
        effect->spell.phase = next_state + 1;
    case 1:
        context = effect->spell.context;
        if ((*context & 0x80) == 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        drain_audio_commands_and_service_channels();
        effect->elapsed_ticks = 0;
        effect->spell.phase = effect->spell.phase + 1;
        return;

    case 2:
    {
        u16 timer = effect->elapsed_ticks;
        ActorRecord *effect_owner;
        ObjectPosition *position;
        OffsetPair *offset_base;
        u16 fade_state;
        u16 direction;
        s16 particle_index;

        effect->elapsed_ticks = timer + 1;
        if ((s16)timer >= 0x52) {
            u16 *pending_effect_count;

            effect_owner = primary_actor_record;
            effect->ticks_left = 0x21;
            /* The counter occupies the unsigned high half of the action scratch word. */
            pending_effect_count = (u16 *)&effect_owner->unk_A4 + 1;
            (*pending_effect_count)--;
            *(u8 *)&effect_owner->unk_A8 = effect->spell.spell_id;
            fade_state = effect->spell.phase;
            direction = primary_actor_record->facing;
            effect->spell.phase = fade_state + 1;
            effect->elapsed_ticks = 0;
            effect->direction = (direction >> 9) & 7;
        }

        particle_index = 0;
        if ((s16)effect->elapsed_ticks == 0x4A) {
            ObjectPosition *effect_position = &view_reference_entity;

            func_80025CE8((s16)((u16)effect_position->x.w.i),
                          (s16)((u16)effect_position->y.w.i),
                          (s16)((u16)effect_position->z.w.i),
                          primary_actor_record->facing);
        }

        effect->direction = (primary_actor_record->facing >> 9) & 7;
        position = &view_reference_entity;
        offset_base = offsets.entries;
        do {
            s32 spread_y;
            s32 spread_x;
            s32 spread_z;

            spread_y = (s16)((rand() & 0x7F) - 0x40);
            spread_x = (s16)((rand() & 0x7F) - 0x40);
            spread_z = (s16)((rand() & 0x7F) - 0x40);

            create_impact_particle_at_offset(NODE_HEADER(effect), effect->direction,
                          0x00C0C0C0, 0x28, spread_y, spread_x, spread_z,
                          (s16)(((u16)position->x.w.i) + ({
                              OffsetPair *offset = &offset_base[effect->direction];
                              offset->x;
                          }) * 128),
                          (s16)(((u16)position->y.w.i) + ({
                              OffsetPair *offset = &offset_base[effect->direction];
                              (s32)(offset->y << 16) >> 9;
                          })),
                          (s16)(((u16)position->z.w.i) - 0x74));
            particle_index++;
        } while (particle_index < 2);

        if (colors->view.tint.parts.tint_r < 0x3D) {
            return;
        }
        colors->view.tint.parts.tint_r -= 2;
        colors->view.tint.parts.tint_g -= 2;
        colors->view.tint.parts.tint_b -= 2;
        return;
    }

    case 3:
        effect->elapsed_ticks = 0;
        effect->spell.phase = effect->spell.phase + 1;
    case 4:
        if (colors->view.tint.parts.tint_r >= 0x3D) {
            colors->view.tint.parts.tint_r -= 2;
            colors->view.tint.parts.tint_g -= 2;
            colors->view.tint.parts.tint_b -= 2;
        }
        effect->ticks_left = effect->ticks_left - 1;
        if (effect->ticks_left > 0) {
            return;
        }
        reset_timer = 0x3C;
        effect->ticks_left = reset_timer;
        effect->spell.phase = effect->spell.phase + 1;
        return;

    case 5:
    {
        s8 color = colors->view.tint.parts.tint_r;
        s32 dungeon_mode;

        if ((u8)color < 0x80) {
            colors->view.tint.parts.tint_r += 10;
            colors->view.tint.parts.tint_g += 10;
            colors->view.tint.parts.tint_b += 10;
        }
        if ((reference_tile_object.flags & 0x8000) == 0) {
            effect->ticks_left = effect->ticks_left - 1;
            if (effect->ticks_left >= 0) {
                return;
            }
        }
        dungeon_mode = impact_effect_update_flag;
        effect->ticks_left = 0;
        if (dungeon_mode == 0) {
            effect->elapsed_ticks = 0;
            effect->spell.phase = effect->spell.phase + 1;
            return;
        } else {
            impact_effect_update_flag = 0;
            return;
        }
    }

    case 6:
    {
        u16 timer = effect->elapsed_ticks;

        effect->elapsed_ticks = timer + 1;
        if ((s16)timer < 4) {
            return;
        }
        colors->view.tint.parts.tint_b = 0x80;
        colors->view.tint.parts.tint_g = 0x80;
        colors->view.tint.parts.tint_r = 0x80;
        {

            g_dungeon_status.active_actor = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count =
                g_dungeon_status.activity_counts.parts.pending_action_count - 1;
        }
        reference_tile_object.depth_bias = 0;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    default:
        return;
    }
}
