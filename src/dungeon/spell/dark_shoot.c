#include "engine/graphics/lit_mesh.h"
#include "engine/graphics.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/mesh_callbacks_api.h"
#include "shared/vector.h"
#include "shared/audio_commands.h"
#include "sdk/libc.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/level/generation_cell.h"
#include "slus.h"
/* Map surface queries, particle bursts, owner-following effects, and linked mesh rendering. */

struct ObjectPosition;
#include "dungeon/spell/dark_shoot.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/particle.h"
#include "engine/audio.h"
#include "engine/resource.h"
#include "sdk/libgpu.h"
#include "dungeon/system.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "dungeon/data.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "dungeon/effect/camera_follow.h"
#include "engine/node/allocation.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/actor_status_ids.h"

#define IMPACT_CHANNEL_COUNT 3
#define IMPACT_SUBTILE_MASK 3
#define IMPACT_LINK_COUNT 21

void (*const dark_shoot_entry)(ImpactFadeSpell *effect) = update_dark_shoot_spell;
const ImpactGrid impact_grid_offsets = {{
    {-1,-1}, {0,-1}, {1,-1}, {-1,0}, {0,0}, {1,0}, {-1,1}, {0,1}, {1,1}
}};
const SpriteDirectionSteps impact_direction_steps = {{{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}}};

/* Return the highest face holding a point and not above the given height, else the cell's first face, or 0 for an
 * empty cell. */
LitMeshFace *find_impact_surface_polygon(s32 world_x, s32 world_y, s16 min_height) {
    TerrainQueryScratch *scratch;
    LitMeshFace *polygon;
    MapVertex *vertices;
    SVECTOR *planes;
    LitMeshFace *best_polygon;
    DungeonGenerationCell *cells;
    MapGrid *map_data;
    s16 cell_index;
    s32 height;
    u16 local_x;
    u16 local_y;

    scratch = (TerrainQueryScratch *)0x1F800000;
    scratch->query.best_height = TERRAIN_NO_SURFACE;
    scratch->query.query_x = world_x & (TILE_SIZE - 1);
    scratch->query.query_y = world_y & (TILE_SIZE - 1);
    scratch->query.limit = min_height;

    cell_index = (u16)world_x >> TILE_SHIFT;
    scratch->query.cell_index = cell_index;
    map_data = &g_game_work.map;
    cell_index += ((u16)world_y >> TILE_SHIFT) << map_data->shiftX;
    scratch->query.cell_index = cell_index;
    cells = map_data->cells;
    vertices = map_data->vertices;
    planes = map_data->surface_planes;
    best_polygon = NULL;
    if (cells[cell_index].kind != CELL_KIND_EMPTY) {
        scratch->query.face_offset = -cells[cell_index].height;
        best_polygon = map_data->cell_faces[cells[cell_index].kind];
        polygon = best_polygon;
        if (planes[best_polygon->normal_uv2.halves.normal_index].vz < -TERRAIN_FLOOR_NORMAL_Z_LIMIT) {
            do {
                if ((polygon->uv3_flags.parts.flags & LIT_FACE_BLEND) == 0) {
                    local_x = scratch->query.query_x;
                    local_y = scratch->query.query_y;

                    scratch->corners[0].packed_xy = vertices[polygon->vertex_indices[0]].xy.word;
                    scratch->corners[0].half.x -= local_x;
                    scratch->corners[0].half.y -= local_y;

                    scratch->corners[1].packed_xy = vertices[polygon->vertex_indices[1]].xy.word;
                    scratch->corners[1].half.x -= local_x;
                    scratch->corners[1].half.y -= local_y;

                    scratch->corners[2].packed_xy = vertices[polygon->vertex_indices[3]].xy.word;
                    scratch->corners[2].half.x -= local_x;
                    scratch->corners[2].half.y -= local_y;

                    scratch->corners[3].packed_xy = vertices[polygon->vertex_indices[2]].xy.word;
                    scratch->corners[3].half.x -= local_x;
                    scratch->corners[3].half.y -= local_y;

                    if (is_point_in_quad(scratch) != 0) {
                        height =
                            (planes[polygon->normal_uv2.halves.normal_index].vx *
                                 (vertices[polygon->vertex_indices[0]].xy.parts.x -
                                  (s16)scratch->query.query_x) +
                             planes[polygon->normal_uv2.halves.normal_index].vy *
                                 (vertices[polygon->vertex_indices[0]].xy.parts.y -
                                  scratch->query.query_y) +
                             planes[polygon->normal_uv2.halves.normal_index].vz *
                                 vertices[polygon->vertex_indices[0]].z) /
                            planes[polygon->normal_uv2.halves.normal_index].vz;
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

                if ((polygon->uv3_flags.parts.group_counts & LIT_GROUP_COUNT_MASK) == LIT_FACE_GROUP_LAST) {
                    if (polygon->uv3_flags.parts.flags < 0) {
                        break;
                    }
                    if ((polygon->uv3_flags.parts.group_counts & LIT_FACES_BEHIND_MASK) != 0) {
                        polygon += (polygon->uv3_flags.parts.group_counts >> LIT_FACES_BEHIND_SHIFT) + 1;
                        continue;
                    }
                }
                polygon++;
            } while (planes[polygon->normal_uv2.halves.normal_index].vz < -TERRAIN_FLOOR_NORMAL_Z_LIMIT);
        }
    }

    return best_polygon;
}

/* Adjusts node scale by countdown phase, restoring unity and setting completion flags at the end. */
void scale_effect_by_phase(ScalingImpactBody *effect) {
    u32 scale_x;
    u32 scale_y;
    s32 ticks_left;
    u16 old_scale;
    u16 new_scale;
    SpriteFrameState *sprite;

    ticks_left = effect->ticks_left;
    impact_effect_update_flag = 1;

    sprite = effect->scale_target->sprite;

    if (ticks_left >= 31) {
        scale_x = sprite->scale_x;
        scale_y = sprite->scale_y;
        scale_x += 0x88;
        scale_y += 0x88;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
    } else if (ticks_left >= 25) {
        scale_x = sprite->scale_x - 0x88;
        scale_y = sprite->scale_y - 0x88;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
    } else if (ticks_left >= 16) {
        scale_x = sprite->scale_x + 0x88;
        scale_y = sprite->scale_y + 0x88;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
    } else if (ticks_left >= 10) {
        scale_x = sprite->scale_x - 0x88;
        scale_y = sprite->scale_y - 0x88;
        sprite->scale_x = scale_x;
        sprite->scale_y = scale_y;
    } else {
        old_scale = sprite->scale_x;
        if (old_scale < ONE) {
            new_scale = old_scale + 0x88;
            sprite->scale_x = new_scale;
            if (new_scale > ONE) {
                sprite->scale_x = ONE;
            }
        }

        old_scale = sprite->scale_y;
        if (old_scale < ONE) {
            new_scale = old_scale + 0x88;
            sprite->scale_y = new_scale;
            if (new_scale > ONE) {
                sprite->scale_y = ONE;
            }
        }
    }

    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        sprite->scale_x = sprite->scale_y = ONE;
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a hidden controller that makes the target's sprite swell and shrink for 39 updates, then sets it to normal
 * size. */
void create_target_scale_pulse(ObjectNodeHeader *scale_target, IntVector3 *source_pos) {
    ObjectNodeHeader *object;
    ScalingImpactBody *body;
    ObjectPosition *position;
    SpriteFrameState *appearance;
    u16 render_flags;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->ticks_left = 39;
        body->initial_ticks = 39;
        body->scale_target = scale_target;
        object->update_callback = scale_effect_by_phase;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.v = source_pos->x;
        position->y.v = source_pos->y;
        position->z.v = source_pos->z;
        appearance = object->sprite;
        render_flags = appearance->flags;
        appearance->scale_x = appearance->scale_y = ONE;
        appearance->color.c.r = appearance->color.c.g = appearance->color.c.b = COLOR_NEUTRAL_LEVEL;
        appearance->flags = render_flags | SPRITE_HIDDEN;
    }
}

/* Returns a random value from 0 to limit - 1, or 0 when limit is 0. rand() is masked to the smallest of six ranges
 * that covers limit and drawn again until it is below it. */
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
void update_impact_particle_slow_shrink(ImpactParticleWork *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s32 accel_y;
    s32 accel_z;

    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;
    accel_y = effect->accel_y;
    accel_z = effect->accel_z;
    effect->velocity_x += effect->accel_x;
    effect->velocity_y += accel_y;
    effect->velocity_z += accel_z;
    sprite->scale_x -= 0xC8;
    sprite->scale_y -= 0xC8;
    impact_effect_update_flag = 1;
    effect->anim_ticks++;
    if (!(effect->anim_ticks & 1)) {
        advance_sprite_animation_and_textures(sprite);
    }
    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Impact sprites light one randomly chosen channel at a common intensity. */
/* Start the selected channel at the same intensity for additive and subtractive sparks */
#define IMPACT_CHANNEL_LEVEL 0x10

/* Shrinks the struck actor to half size while particles close in on it, then sets its HP to 0. */
void update_shrink_and_defeat_effect(ScalingImpactBody *effect, ObjectPosition *origin) {
    ActorRecord *actor;
    u16 offset_x;
    s32 accel_x;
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
    object = effect->scale_target;
    position = object->position;
    sprite = object->sprite;
    origin->x.v = position->x.v;
    origin->y.v = position->y.v;
    offset_z = (random_bits & 0x3F) - 0x20;
    origin->z.v = position->z.v;
    scale_x = sprite->scale_x;
    actor = NODE_BODY(object);
    if (scale_x > ONE / 2) {
        next_scale_x = scale_x - 0x50;
        sprite->scale_x = next_scale_x;
        if (next_scale_x < ONE / 2) {
            sprite->scale_x = ONE / 2;
        }
    }
    scale_y = sprite->scale_y;
    if (scale_y > ONE / 2) {
        next_scale_y = scale_y - 0x50;
        sprite->scale_y = next_scale_y;
        if (next_scale_y < ONE / 2) {
            sprite->scale_y = ONE / 2;
        }
    }
    if (effect->ticks_left >= 11) {
        particle_index = 0;
        for (; particle_index < 4; particle_index++) {
            object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (object == NULL) {
                continue;
            }
            particle_state = NODE_BODY(object);
            particle_state->ticks_left = 20;
            object->update_callback = update_impact_particle_slow_shrink;
            register_node(object, project_sprite_chain);
            sprite = object->sprite;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            position = object->position;
            position->x.w.i =
                origin->x.w.i + offset_x;
            object->position->y.w.i =
                origin->y.w.i + offset_y;
            object->position->z.w.i =
                origin->z.w.i + offset_z - 16;
            accel_x = 0 - ((offset_x << 16) >> 7);
            particle_state->accel_x = accel_x;
            particle_state->accel_y =
                0 - ((offset_y << 16) >> 7);
            particle_state->accel_z =
                0 - ((offset_z << 16) >> 7);
            sprite = object->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            color_channel = random_below_limit(IMPACT_CHANNEL_COUNT);
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            if (color_channel == 0) {
                sprite->color.c.r = IMPACT_CHANNEL_LEVEL;
            }
            if (color_channel == 1) {
                sprite->color.c.g = IMPACT_CHANNEL_LEVEL;
            }
            if (color_channel == 2) {
                sprite->color.c.b = IMPACT_CHANNEL_LEVEL;
            }
            sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
            sprite->flags |= SPRITE_OWN_CLUT;
            select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        }
    }
    timer = effect->ticks_left;
    next_timer = timer - 1;
    effect->ticks_left = next_timer;
    if (next_timer <= 0) {
        effect->ticks_left = timer;
        if (g_dungeon_status.pending_display_owner == NULL) {
            g_dungeon_status.pending_display_owner = effect->scale_target;
        }
        object = effect->scale_target;
        set_or_clear_actor_status_slot(NODE_BODY(object), STATUS_SHRINK_DEFEAT, 20);
        actor->creature.hp = 0;
        actor->creature.hp_delta = -1;
        actor->creature.target = &dungeon_player_actor->actor;
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a hidden controller that shrinks the target amid particles for 30 updates and then kills it. */
void create_shrink_and_defeat_effect(ObjectNodeHeader *target, ObjectPosition *position) {
    ObjectNodeHeader *effect;
    ScalingImpactBody *effect_state;
    ObjectPosition *effect_position;
    SpriteFrameState *render_state;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_left = 30;
        effect_state->initial_ticks = 30;
        effect_state->scale_target = target;
        effect->update_callback = update_shrink_and_defeat_effect;
        register_node(effect, project_sprite_chain);
        effect_position = effect->position;
        effect_position->x.v = position->x.v;
        effect_position->y.v = position->y.v;
        effect_position->z.v = position->z.v;
        render_state = effect->sprite;
        render_state->flags |= SPRITE_HIDDEN;
    }
}

/* Complete callable clone in selector 72. */

/* Lets an area effect strike every actor except the player again. */
void clear_struck_flags_except_player(void) {
    ActorRecord *actor;
    ObjectNodeHeader *node;

    actor = primary_actor_record;
    for (actor = NODE_BODY(actor->creature.next_actor_header); actor != primary_actor_record;
         actor = NODE_BODY(actor->creature.next_actor_header)) {
        node = NODE_HEADER(actor);
        node->flags &= ~NODE_EFFECT_STRUCK;
    }
}

/* Projects a textured quad and adds it to the ordering table when visible. */
void project_visible_textured_quad(ImpactParticleWork *quad, ObjectPosition *position, SpriteFrameState *render_state,
                                   s16 depth_bias) {
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    POLY_GT4 *packet;
    s32 *packet_words;
    u8 *texture;
    s32 ot_index;
    u16 draw_flags;
    u8 primitive_code;
    MATRIX matrix;

    GpuContext *context = g_game_work.draw_buffer;

    scratch->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_state->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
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

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                           &packet_words[GT4_XY0_WORD], &packet_words[GT4_XY1_WORD], &packet_words[GT4_XY2_WORD],
                           &packet_words[GT4_XY3_WORD], &scratch->depth_cue, &scratch->gte_flag) -
               depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
            SPRITE_ON_SCREEN(packet->x1, packet->y1) |
            SPRITE_ON_SCREEN(packet->x2, packet->y2) |
            SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
            render_state->flags &= ~SPRITE_OFFSCREEN;
            packet->clut = quad->face.clut;
            packet->tpage = quad->face.tpage;
            packet->u0 = quad->face.u0;
            packet->u1 = quad->face.u1;
            packet->u2 = quad->face.u2;
            packet->u3 = quad->face.u3;
            packet->v0 = quad->face.v0;
            packet->v1 = quad->face.v1;
            packet->v2 = quad->face.v2;
            packet->v3 = quad->face.v3;
            packet_words[GT4_COLOR0_WORD] = quad->colors[0].word;
            packet_words[GT4_COLOR1_WORD] = quad->colors[1].word;
            packet_words[GT4_COLOR2_WORD] = quad->colors[2].word;
            packet_words[GT4_COLOR3_WORD] = quad->colors[3].word;

            SetPolyGT4(packet);

            primitive_code = texture[SPRITE_PART_CODE_OFFSET];
            render_state->color.c.cd = primitive_code;
            draw_flags = scratch->render_flags;
            if (draw_flags & SPRITE_SET_SEMI_TRANS) {
                render_state->color.c.cd = (draw_flags & SPRITE_SEMI_TRANS)
                                               ? (primitive_code | GPU_CODE_SEMI_TRANS)
                                               : (primitive_code & GPU_CODE_CLEAR_SEMI_TRANS);
            }

            packet->code |= render_state->color.c.cd;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);
        }
    }

    PopMatrix();
}

/* Complete callable clone in selector 72. */

/* Draw each linked mesh with zero depth bias; follow the node stored before its mesh. */
s32 draw_linked_meshes(ImpactParticleWork *initial_mesh, ObjectPosition *position, SpriteFrameState *sprite) {
    ImpactParticleWork *mesh = initial_mesh;
    ObjectNodeHeader *node;

    for (;;) {
        project_visible_textured_quad(mesh, position, sprite, 0);
        node = NODE_HEADER(mesh)->chain_next;
        if (node == NULL) {
            return 0;
        }
        mesh = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
}

/* For ballistic fragments ImpactParticleWork.axis_or_base_x selects the spin axis. */
enum ImpactSpinAxis {
    IMPACT_SPIN_X = 0, /* Advance the X angle on each ballistic step */
    IMPACT_SPIN_Z = 1, /* Advance the Z angle on each ballistic step */
};

/* Updates motion and rotation and marks the object finished when flagged or expired. */
void update_rotating_ballistic_particle_and_expire(ImpactParticleWork *effect, ObjectPosition *position,
                                                   SpriteFrameState *sprite) {
    s32 x_step;
    u16 offscreen_flag;
    s16 ticks_left;

    impact_effect_update_flag = 1;
    effect->anim_ticks++;
    if (!(effect->anim_ticks & 1)) {
        advance_sprite_animation_and_textures(sprite);
    }
    if (effect->axis_or_base_x == IMPACT_SPIN_X) {
        sprite->angle_x += 0x190;
    }
    if (effect->axis_or_base_x == IMPACT_SPIN_Z) {
        sprite->angle_z += 0x190;
    }
    x_step = effect->velocity_x;
    effect->velocity_z += effect->accel_z;
    if (x_step < 0) {
        x_step += 0xFFFF;
    }
    position->x.w.i += x_step >> 16;
    position->y.w.i += effect->velocity_y / 65536;
    position->z.w.i += effect->velocity_z / 65536;
    offscreen_flag = sprite->flags & SPRITE_OFFSCREEN;
    sprite->flags = offscreen_flag;
    if ((offscreen_flag != 0) || (ticks_left = effect->ticks_left - 1,
                                  effect->ticks_left = ticks_left,
                                  ticks_left <= 0)) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Try four times to spawn a textured fragment with random horizontal offsets, velocity and rotation at the supplied
 * height. */
void spawn_randomized_textured_particles(struct OwnerFollowingWork *unused_source, s32 center_x, s16 center_y,
                                         s16 center_z) {
    s32 saved_x;
    s16 iteration;
    ObjectNodeHeader *particle;
    ImpactParticleWork *particle_work;
    SpriteFrameState *particle_sprite;
    LitMeshFace *quad_template;
    s32 tile_u;
    s32 tile_v;
    s32 uv_span;
    s32 tile_size;
    s32 min_u;
    u16 end_u;
    s32 min_v;
    u16 end_v;
    s32 tile_offset;
    s32 next_tile_index;
    s32 uv_origin;
    s32 tile_end_offset;
    s16 tile_max;
    s16 next_iteration;
    s16 tile_min;
    s32 brightness;
    s32 position_jitter;
    s32 min_x;
    s16 min_y;

    iteration = 0;
    saved_x = center_x;
    brightness = COLOR_NEUTRAL_LEVEL;
    do {
        particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        particle_work = NODE_BODY(particle);
        if (particle != NULL) {
            particle_work->ticks_left = 120;
            particle_work->axis_or_base_x = rand() & 1;
            particle->update_callback = update_rotating_ballistic_particle_and_expire;
            register_node(particle, draw_linked_meshes);

            particle_sprite = particle->sprite;
            particle_sprite->tpage_abr = BLEND_ADD;
            particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            position_jitter = rand();
            min_x = saved_x - 0x20;
            particle->position->x.w.i = min_x + (position_jitter & 0x3F);
            position_jitter = rand() & 0x3F;
            min_y = center_y - 0x20;
            particle->position->y.w.i = min_y + position_jitter;
            particle->position->z.w.i = center_z;
            quad_template = find_impact_surface_polygon((u16)saved_x, (u16)center_y, center_z);
            particle_work->face = *(ImpactFaceCopy *)quad_template;

            if (particle_work->face.u0 > particle_work->face.u2) {
                min_u = particle_work->face.u2;
                end_u = particle_work->face.u0 + 1;
            } else {
                min_u = particle_work->face.u0;
                end_u = particle_work->face.u2 + 1;
            }

            if (particle_work->face.v0 > particle_work->face.v1) {
                min_v = particle_work->face.v1;
                end_v = particle_work->face.v0 + 1;
            } else {
                min_v = particle_work->face.v0;
                end_v = particle_work->face.v1 + 1;
            }

            tile_u = rand() & IMPACT_SUBTILE_MASK;
            tile_v = rand() & IMPACT_SUBTILE_MASK;
            uv_span = end_u - min_u;
            if (uv_span < 0) {
                uv_span += 3;
            }
            tile_offset = tile_u;
            next_tile_index = tile_offset + 1;
            tile_size = uv_span >> 2;
            tile_end_offset = next_tile_index * tile_size;
            tile_offset *= tile_size;
            uv_span = end_v - min_v;
            uv_origin = min_u;
            tile_max = uv_origin + tile_end_offset;
            tile_max -= 1;
            particle_work->face.u0 = particle_work->face.u1 = tile_max;
            tile_min = uv_origin + tile_offset;
            particle_work->face.u2 = particle_work->face.u3 = tile_min;

            if (uv_span < 0) {
                uv_span += 3;
            }
            tile_offset = tile_v;
            next_tile_index = tile_offset + 1;
            tile_size = uv_span >> 2;
            tile_end_offset = next_tile_index * tile_size;
            tile_offset *= tile_size;
            uv_origin = min_v;
            tile_max = uv_origin + tile_end_offset;
            tile_max -= 1;
            particle_work->face.v1 = particle_work->face.v3 = tile_max;
            tile_min = uv_origin + tile_offset;
            particle_work->face.v0 = particle_work->face.v2 = tile_min;

            particle_sprite = particle->sprite;
            particle_sprite->scale_x = particle_sprite->scale_y = ONE;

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

            particle_sprite->angle_x = rand() & ANGLE_MASK;
            particle_sprite->angle_y = rand() & ANGLE_MASK;
            particle_sprite->angle_z = rand() & ANGLE_MASK;
            particle_work->velocity_x = ((rand() & 0x7FFF) - 0x4000) << 5;
            particle_work->velocity_y = ((rand() & 0x7FFF) - 0x4000) << 5;
            particle_work->velocity_z =
                (((rand() & 0x7FFF) - 0x6000) << 6) + 0xFFFE0000;
            particle_work->accel_z = 0x10000;

            particle_sprite->color.c.r = particle_sprite->color.c.g = particle_sprite->color.c.b = brightness;
            select_record_entry_and_value(particle_sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        }
        next_iteration = iteration + 1;
        iteration = next_iteration;
    } while (next_iteration < 4);
}

/* If the floor at a point lies between the two given heights, bursts particles there, shakes the view and plays a
 * sound. */
void check_height_and_burst(ObjectNodeHeader *node, s32 raw_x, s32 raw_y, s32 raw_upper, s16 lower_bound) {
    s16 x = raw_x;
    s16 y = raw_y;
    u16 call_x = x;
    u16 call_y = y;
    struct OwnerFollowingWork *source = NODE_BODY(node);
    s32 upper = (s16)raw_upper;
    s32 shifted_lower;
    s32 lower;
    s32 query_x;
    s32 query_y;
    s16 ground_height;

    if (upper < TERRAIN_NO_FLOOR) {
        query_x = call_x;
        query_y = call_y;
        shifted_lower = lower_bound << 16;
        lower = shifted_lower >> 16;
        ground_height = sample_terrain_surface_height(query_x, query_y, lower);
        if (ground_height < upper && ground_height >= lower) {
            raw_x = x;
            raw_y = y;
            spawn_randomized_textured_particles(source, raw_x, raw_y, upper);
            start_camera_shake(6, 12);
            play_sound_if_enabled(AUDIO_PUSH);
        }
    }
}

/* Starts the deadly shrinking effect on each other actor on a tile within the height bounds that is not yet struck,
 * and marks it struck. */
void shrink_and_defeat_actors_at_tile(ActorRecord *actor, s32 x, s32 y, s16 upper_bound, s16 lower_bound) {
    ActorRecord *head;
    s32 match_x = x;
    s32 match_y = y;
    ObjectNodeHeader *entry;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    s16 actor_z;

    head = actor;
    actor = NODE_BODY(actor->creature.next_actor_header);
    while (actor != head) {
        sprite = NODE_HEADER(actor)->sprite;
        entry = NODE_HEADER(actor);
        position = entry->position;
        if (sprite->tile_x == (match_x & 0xFFFF) && sprite->tile_y == (match_y & 0xFFFF)) {
            actor_z = position->z.w.i;
            if (upper_bound >= actor_z && lower_bound < actor_z) {
                if (!(entry->flags & NODE_EFFECT_STRUCK)) {
                    entry->flags |= NODE_EFFECT_STRUCK;
                    create_shrink_and_defeat_effect(entry, position);
                }
            }
        }
        actor = NODE_BODY(actor->creature.next_actor_header);
    }
}

/* Values of OwnerFollowingWork.state. */
enum ImpactHeadState {
    IMPACT_HEAD_GROW = 0, /* The head grows and animates for 24 ticks before switching to the wait on tick 25 */
    /* Advance the mesh every other tick until the player's action timer reaches zero, then set descent speed */
    IMPACT_HEAD_WAIT_FOR_PLAYER = 1,
    /* Descend for 40 ticks, defeating actors and bursting against terrain across a three-by-three area */
    IMPACT_HEAD_DESCEND = 2,
};

/* ImpactGrid.points holds a square of tile offsets for the falling strike. */
#define IMPACT_GRID_SIDE 3 /* Visit this many tiles per axis and use the same stride between rows */

/* OwnerFollowingWork.max_index caps the head animation. */
enum ImpactFrameLimit {
    IMPACT_GROW_LAST_FRAME = 1, /* Stop the growth animation at the second transform */
    IMPACT_FULL_LAST_FRAME = 0xF, /* Last transform when the whole range is used */
};

/* Head of the strike: grows, waits for the player, then moves down hitting actors and floor in 3 by 3 tiles. The
 * other parts copy the one that owns them. */
void update_falling_area_defeat_effect(OwnerFollowingWork *effect_in, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    ImpactGrid offsets;
    ObjectNodeHeader *owner;
    ObjectPosition *owner_pos;
    SpriteFrameState *owner_visual;
    ActorRecord *primary_actor;
    s32 scale;
    s32 blend_mode;
    u16 sprite_flags;
    s32 state;
    s32 z_speed;
    s16 column;
    s16 row;
    s32 move_ticks;
    s32 anim_ticks;
    SignedPair16 *point;

    offsets = impact_grid_offsets;

    impact_effect_update_flag = 1;
    blend_mode = BLEND_ADD;
    sprite->tpage_abr = blend_mode;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    owner = effect_in->owner;
    primary_actor = primary_actor_record;

    if (owner == NULL) {
        state = (s16)effect_in->state;
        switch (state) {
        case IMPACT_HEAD_GROW:
            move_ticks = effect_in->move_ticks;
            anim_ticks = effect_in->anim_ticks;
            move_ticks--;
            anim_ticks++;
            effect_in->anim_ticks = anim_ticks;
            anim_ticks = (s16)anim_ticks;
            effect_in->move_ticks = move_ticks;
            if (anim_ticks < 25) {
                scale = anim_ticks << 8;
                sprite->offset_x = scale;
                sprite->scale_y = scale;
                sprite->scale_x = scale;
                effect_in->min_index = 0;
                effect_in->max_index = IMPACT_GROW_LAST_FRAME;
                effect_in->entry_step = 1;
                step_entry_index_clamped(sprite, &effect_in->entry_step,
                                         effect_in->min_index, effect_in->max_index);
                copy_effect_transform(&effect_in->transform, sprite->frame_entry);
                break;
            }
            effect_in->move_ticks = 0;
            effect_in->anim_ticks = 0;
            effect_in->state++;
            break;
        case IMPACT_HEAD_WAIT_FOR_PLAYER:
            effect_in->anim_ticks++;
            if (effect_in->anim_ticks & 1) {
                effect_in->min_index = state;
                effect_in->max_index = IMPACT_FULL_LAST_FRAME;
                effect_in->entry_step = state;
                step_entry_index_clamped(sprite, &effect_in->entry_step,
                                         effect_in->min_index, effect_in->max_index);
                copy_effect_transform(&effect_in->transform, sprite->frame_entry);
            }
            if (primary_actor_record->action_timer == 0) {
                effect_in->move_ticks = 0;
                effect_in->velocity_z = 0x200000;
                effect_in->accel_z = 0;
                effect_in->state++;
            }
            break;
        case IMPACT_HEAD_DESCEND: {
            s16 base_x;
            s16 base_y;
            s32 pos_x;
            s32 pos_y;
            s32 biased_x;
            s32 biased_y;

            position->velocity_z.v = position->z.v; /* the height before this step, for the floor crossed on the way */
            z_speed = effect_in->velocity_z + effect_in->accel_z;
            effect_in->velocity_z = z_speed;
            position->z.v += z_speed;
            pos_x = position->x.w.i;
            biased_x = pos_x - TILE_SIZE / 2;
            if (biased_x < 0) {
                biased_x = pos_x + 31;
            }
            pos_y = position->y.w.i;
            biased_y = pos_y - TILE_SIZE / 2;
            if (biased_y < 0) {
                biased_y = pos_y + 31;
            }
            base_x = biased_x >> TILE_SHIFT;
            base_y = biased_y >> TILE_SHIFT;

            column = 0;
            do {
                for (row = 0; row < IMPACT_GRID_SIDE; row++) {
                    s32 point_offset;
                    u16 tile_x;
                    u16 tile_y;
                    point_offset = column * sizeof(SignedPair16) +
                                   row * IMPACT_GRID_SIDE * sizeof(SignedPair16);
                    point = &offsets.points[point_offset / sizeof(SignedPair16)];
                    shrink_and_defeat_actors_at_tile(primary_actor,
                                                     (tile_x = point->x, tile_x = (base_x + tile_x) & 0xFFFF),
                                                     (tile_y = base_y + point->y),
                                                     position->z.w.i,
                                                     position->z.w.i - 0x40);
                    check_height_and_burst(NODE_HEADER(effect_in),
                                           (s16)(position->x.w.i + tile_origin(point->x)),
                                           (s16)(position->y.w.i + tile_origin(point->y)),
                                           position->z.w.i, position->velocity_z.v >> 16);
                }
            } while (++column < IMPACT_GRID_SIDE);

            effect_in->move_ticks++;
            if ((s16)effect_in->move_ticks >= 40) {
                impact_chain_value_cleared_at_end = 0;
                impact_chain_head_position = NULL;
                NODE_SET_REMOVE(effect_in);
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        } break;
        }
    } else {
        if (owner->flags & NODE_REMOVE) {
            NODE_MARK_REMOVE(effect_in);
            return;
        }
        owner_pos = owner->position;
        position->x.w.i = owner_pos->x.w.i;
        position->y.w.i = owner_pos->y.w.i;
        position->z.w.i = owner_pos->z.w.i;
        owner = effect_in->owner;
        sprite_flags = sprite->flags;
        owner_visual = owner->sprite;
        sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->flags = sprite_flags;
        sprite->tpage_abr = blend_mode;
        select_mesh_entry(sprite, owner_visual->frame_index);
        copy_effect_transform(&effect_in->transform, sprite->frame_entry);
        sprite->scale_x = owner_visual->scale_x;
        sprite->scale_y = owner_visual->scale_y;
        sprite->offset_x = owner_visual->offset_x;
        sprite->color.word = owner_visual->color.word;
        sprite->angle_x = owner_visual->angle_x;
        sprite->angle_y = owner_visual->angle_y;
        sprite->angle_z = owner_visual->angle_z;
    }
}

typedef unsigned long uptr;

/* Creates 21 linked objects at an angle-dependent offset, marking them for cleanup if allocation fails. */
ObjectNodeHeader *create_impact_chain(s16 x, s16 y, s16 z, s16 angle) {
    ObjectNodeHeader *objects[IMPACT_LINK_COUNT];
    SpriteDirectionSteps direction_offsets;
    s16 object_index;
    ObjectPosition *position;
    SpriteFrameState *render;
    OwnerFollowingWork *work;
    s32 x_offset;
    s16 y_offset;
    OctantStep *direction;
    ObjectNodeHeader **insert_link;
    ObjectNodeHeader *node;
    u16 node_flags;

    direction_offsets = impact_direction_steps;
    for (object_index = 0; object_index < IMPACT_LINK_COUNT; object_index++) {
        if (object_index != 0) {
            insert_link = &objects[0]->next;
        } else {
            insert_link = &scene_object_list_anchor.next;
        }
        objects[object_index] = alloc_list_node(NODE_WITH_SPRITE, insert_link);
        if (objects[object_index] != NULL) {
            objects[object_index]->update_callback = update_falling_area_defeat_effect;
            direction = &direction_offsets.entries[FACING_DIRECTION(angle)];
            x_offset = direction->x;
            position = objects[object_index]->position;
            position->x.w.i = x + x_offset * 128;
            y_offset = direction->y;
            position->z.w.i = z - 144;
            position->y.w.i = y + y_offset * 128;
            render = objects[object_index]->sprite;
            render->angle_z = angle - ANGLE_QUARTER_TURN;
            render->angle_x = ANGLE_QUARTER_TURN;
            render->scale_x = render->scale_y = render->offset_x = ONE;
            render->source = &owner_following_chain_sources[object_index];
            render->tpage_abr = BLEND_ADD;
            render->color.word = COLOR_NEUTRAL;
            render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            register_node(objects[object_index], draw_linked_model_chain);
            work = NODE_BODY(objects[object_index]);
            if (object_index != 0) {
                work->owner = objects[0];
            } else {
                impact_chain_head_position = position;
            }
            render->offset_x = render->scale_x = render->scale_y = 0;
            work->move_ticks = 60;
            work->spawn_angle = angle;
            work->min_index = 0;
            work->max_index = IMPACT_FULL_LAST_FRAME;
        } else {
            for (object_index--; object_index >= 0; object_index--) {
                node = objects[object_index];
                node_flags = node->flags;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                node->flags = node_flags | NODE_REMOVE;
            }
            return NULL;
        }
    }
    return objects[0];
}

/* Expands an animation entry into a matrix, and scales it to zero when the entry is disabled. */
void copy_effect_transform(MATRIX *dst, AnimEntry *src) {
    VECTOR zero_scale;

    __builtin_memcpy(dst->m, src->m, sizeof(dst->m));
    dst->t[0] = src->t[0];
    dst->t[1] = src->t[1];
    dst->t[2] = src->t[2];
    if (src->enabled == 0) {
        zero_scale.vz = 0;
        zero_scale.vy = 0;
        zero_scale.vx = 0;
        ScaleMatrix(dst, &zero_scale);
    }
}

/* Complete callable clone in selector 72. */

/* Resolve the current entry, apply an index step, and enforce the index bounds. */
void step_entry_index_clamped(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index) {
    s16 step;
    s8 index;
    s32 initial_index = sprite->frame_index;
    LauncherAnimationSlot *source = sprite->source;

    sprite->frame_entry = &source->entries[initial_index];
    step = *index_step;
    if (step > 0) {
        sprite->frame_index++;
    } else if (step < 0) {
        sprite->frame_index--;
    }
    index = sprite->frame_index;
    if (index < (s16)min_index) {
        sprite->frame_index = min_index;
        sprite->flags |=
            SPRITE_ANIM_ENDED;
        return;
    }
    if (index > (s16)max_index) {
        sprite->frame_index = max_index;
        sprite->flags |=
            SPRITE_ANIM_ENDED;
        return;
    }
    sprite->flags &= ~SPRITE_ANIM_ENDED;
}

/* Complete callable clone in selector 72. */

/* Selects the part's own transform entry at the given frame index. */
void select_mesh_entry(SpriteFrameState *sprite, s16 entry_index) {
    LauncherAnimationSlot *source = sprite->source;

    sprite->frame_entry = &source->entries[entry_index];
}

/* Updates effect motion and visual state, marking the effect inactive when its lifetime expires. */
void update_impact_particle_fast_shrink(ImpactParticleWork *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s32 accel_y;
    s32 accel_z;

    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;
    accel_y = effect->accel_y;
    accel_z = effect->accel_z;
    effect->velocity_x += effect->accel_x;
    effect->velocity_y += accel_y;
    effect->velocity_z += accel_z;
    sprite->scale_x -= 500;
    sprite->scale_y -= 500;
    impact_effect_update_flag = 1;
    effect->anim_ticks++;
    if (!(effect->anim_ticks & 1)) {
        advance_sprite_animation_and_textures(sprite);
    }
    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a tinted particle at an offset from the base point that accelerates back toward it. */
void create_impact_particle_at_offset(
    ObjectNodeHeader *unused_owner, s32 unused_1, s32 unused_2, s32 unused_3,
    s16 offset_x, s16 offset_y, s16 offset_z, s16 base_x, s16 base_y, s16 base_z) {
    s16 color_channel;
    ImpactParticleWork *effect_state;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_left = 20;
        effect->update_callback = update_impact_particle_fast_shrink;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->tpage_abr = BLEND_SUBTRACT;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect->position->x.w.i =
            (base_x + offset_x);
        effect->position->y.w.i =
            (base_y + offset_y);
        effect->position->z.w.i = base_z + offset_z;
        effect_state->axis_or_base_x = base_x;
        effect_state->base_y = base_y;
        effect_state->base_z = base_z;
        effect_state->accel_x = 0 - ((offset_x << 16) >> 7);
        effect_state->accel_y = 0 - ((offset_y << 16) >> 7);
        effect_state->accel_z = 0 - ((offset_z << 16) >> 7);
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE * 3;
        color_channel = random_below_limit(IMPACT_CHANNEL_COUNT);
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        if (color_channel == 0) {
            sprite->color.c.r = IMPACT_CHANNEL_LEVEL;
        }
        if (color_channel == 1) {
            sprite->color.c.g = IMPACT_CHANNEL_LEVEL;
        }
        if (color_channel == 2) {
            sprite->color.c.b = IMPACT_CHANNEL_LEVEL;
        }
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
    }
}

/* spell.phase of the spell. */
enum ImpactSpellPhase {
    IMPACT_SPELL_BEGIN = 0,
    IMPACT_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    IMPACT_SPELL_GATHER = 2, /* create particles ahead of the player for 83 ticks, darkening the view down to a limit */
    IMPACT_SPELL_START_FADE = 3, /* clear elapsed_ticks and fall into FADE */
    IMPACT_SPELL_FADE = 4, /* wait; darken the view while it is still above the limit */
    IMPACT_SPELL_RESTORE = 5, /* brighten the view, wait 61 ticks (not with the player off screen), then until no part was updated */
    IMPACT_SPELL_FINISH = 6, /* wait five ticks, set the view back, remove */
};

/* Runs an impact spell: once released, gathers particles ahead of the player as the view darkens, then brightens it
 * again and ends the action. */
void update_dark_shoot_spell(ImpactFadeSpell *effect) {
    s32 rect[2];
    SpriteDirectionSteps offsets = impact_direction_steps;
    GameWork *game_work = &g_game_work;
    s32 rect_xy;
    PlayerRecord *owner;
    s32 reset_timer;

    switch (effect->spell.phase) {
    case IMPACT_SPELL_BEGIN:
        start_camera_tracking_if_near(NODE_HEADER(primary_actor_record), &view_reference_entity, CAMERA_FOLLOW_FRAMES,
                                      1024);
        rect_xy = 0x010003A0;
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;
        rect[0] = rect_xy;
        rect[1] = 0x00400020;
        decode_and_upload_image(particle_fade_image, rect);
        upload_vram_row_and_cache(particle_fade_pixels, CLUT_ID(0, 491), 1, PALETTES_NOT_KEPT);
        clear_struck_flags_except_player();

        owner = (PlayerRecord *)primary_actor_record;
        owner->trail_sprite_source = NULL;
        owner->actor.action_timer = 30;
        impact_effect_update_flag = 1;
        effect->unk_2A = 0;
        effect->spell.phase++;
    /* fallthrough */
    case IMPACT_SPELL_WAIT_RELEASE:
        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        drain_audio_commands_and_service_channels();
        effect->elapsed_ticks = 0;
        effect->spell.phase++;
        return;

    case IMPACT_SPELL_GATHER: {
        u16 timer = effect->elapsed_ticks;
        ActorRecord *effect_owner;
        ObjectPosition *position;
        u16 facing_angle;
        s16 particle_index;

        effect->elapsed_ticks = timer + 1;
        if ((s16)timer >= 82) {
            effect_owner = primary_actor_record;
            effect->ticks_left = 33;
            effect_owner->action_data.halves.high--;
            effect_owner->tail.player.attack_spell_id = effect->spell.spell_id;
            facing_angle = primary_actor_record->creature.facing;
            effect->spell.phase++;
            effect->elapsed_ticks = 0;
            effect->direction = FACING_DIRECTION(facing_angle);
        }

        particle_index = 0;
        if (effect->elapsed_ticks == 74) {
            ObjectPosition *chain_origin = &view_reference_entity;

            create_impact_chain(chain_origin->x.w.i,
                                chain_origin->y.w.i,
                                chain_origin->z.w.i,
                                primary_actor_record->creature.facing);
        }

        effect->direction = FACING_DIRECTION(primary_actor_record->creature.facing);
        position = &view_reference_entity;
        do {
            s32 offset_x;
            s32 offset_y;
            s32 offset_z;

            offset_x = (s16)((rand() & 0x7F) - 0x40);
            offset_y = (s16)((rand() & 0x7F) - 0x40);
            offset_z = (rand() & 0x7F) - 0x40;

            create_impact_particle_at_offset(NODE_HEADER(effect), effect->direction,
                                             0x00C0C0C0, 0x28, offset_x, offset_y, offset_z,
                                             position->x.w.i + offsets.entries[effect->direction].x * 128,
                                             position->y.w.i + offsets.entries[effect->direction].y * 128,
                                             position->z.w.i - 116);
            particle_index++;
        } while (particle_index < 2);

        if (game_work->view.tint.c.r < 0x3D) {
            return;
        }
        game_work->view.tint.c.r -= 2;
        game_work->view.tint.c.g -= 2;
        game_work->view.tint.c.b -= 2;
        return;
    }

    case IMPACT_SPELL_START_FADE:
        effect->elapsed_ticks = 0;
        effect->spell.phase++;
    /* fallthrough */
    case IMPACT_SPELL_FADE:
        if (game_work->view.tint.c.r >= 0x3D) {
            game_work->view.tint.c.r -= 2;
            game_work->view.tint.c.g -= 2;
            game_work->view.tint.c.b -= 2;
        }
        effect->ticks_left--;
        if (effect->ticks_left > 0) {
            return;
        }
        reset_timer = 60;
        effect->ticks_left = reset_timer;
        effect->spell.phase++;
        return;

    case IMPACT_SPELL_RESTORE: {
        u8 tint_red = game_work->view.tint.c.r;
        s32 impact_updated;

        if (tint_red < COLOR_NEUTRAL_LEVEL) {
            game_work->view.tint.c.r += 10;
            game_work->view.tint.c.g += 10;
            game_work->view.tint.c.b += 10;
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            effect->ticks_left--;
            if (effect->ticks_left >= 0) {
                return;
            }
        }
        impact_updated = impact_effect_update_flag;
        effect->ticks_left = 0;
        if (impact_updated == 0) {
            effect->elapsed_ticks = 0;
            effect->spell.phase++;
            return;
        } else {
            impact_effect_update_flag = 0;
            return;
        }
    }

    case IMPACT_SPELL_FINISH: {
        u16 timer = effect->elapsed_ticks++;
        if ((s16)timer < 4) {
            return;
        }
        game_work->view.tint.c.r = game_work->view.tint.c.g =
            game_work->view.tint.c.b = COLOR_NEUTRAL_LEVEL;

        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        reference_tile_object.depth_bias = 0;
        NODE_MARK_REMOVE(effect);
        return;
    }

    default:
        return;
    }
}
