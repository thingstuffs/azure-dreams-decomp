#include "shared/sprite_part_command.h"
#include "modules/dungeon_ovl_197e800.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/level.h"
#include "dungeon/level/generation_cell.h"
#include "engine/graphics/lit_mesh.h"
#include "dungeon/effect/screen/menu.h"
#include "shared/scratchpad.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/dungeon_height_query.h"
#include "shared/audio_commands.h"
/* Animated terrain grids, tile-region restoration, projected quads, and fading particle transitions. */
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/system.h"
#include "slus/display_commands.h"

   /* obj in update_seven_by_seven_tile_grid_spell */

   /* the 0x18 bytes before source in update_seven_by_seven_tile_grid_spell, addressed as source[-1] */

   /* display in update_seven_by_seven_tile_grid_spell */

extern s32 D_80027328;
extern u8 bright_effect_palette_work[];

/* The module entry occupies the
 * first read-only word. The aligned switch
 * table follows, before the code. */
void (*const dungeon_197e800_entry)(void *) = update_seven_by_seven_tile_grid_spell;

/* Advances the object's state and draws its 7-by-7 grid. */
void update_seven_by_seven_tile_grid_spell(void *object)
{
    S_8002401C_0 *object_bytes = object;
    GameWork *palette = &g_game_work;
    ActorRecord *source;
    s32 *row;
    s32 *clear_row;
    s32 *clear_cell;
    GpuRect rect;
    s32 row_index;
    s32 col_index;
    s32 y;
    s32 cell_value;
    s32 cell_size;
    s32 direction_offset;
    ActorRecord *map_data;
    u8 config_byte;
    void *created_obj;
    ActorRecord *display;
    ActorRecord *source_obj;
    s32 dependency_scratch;
    s32 state;

    state = object_bytes->spell.phase;
    switch (state) {
    case 0:
        row_index = 0;
        brightening_effect_update_count = 1;
        config_byte = object_bytes->spell.variant;
        D_80027328 = 0;
        source_obj = object_bytes->spell.caster;
        bright_effect_config_byte = config_byte;
        bright_effect_attacker_actor = object_bytes->spell.caster;
        bright_effect_source_actor = source_obj;

        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        primary_actor_record->tail.player.attack_spell_id = object_bytes->spell.spell_id;

        clear_row = terrain_effect_cell_surfaces[0];
        do {
            col_index = 6;
            clear_cell = clear_row + 6;
            do {
                *clear_cell = 0;
                clear_cell--;
                col_index--;
            } while (col_index >= 0);
            row_index++;
            if (row_index >= 7) {
                break;
            }
            clear_row += 8;
        } while (1);

        brightening_effect_fade_tick = 0;
        map_data = dungeon_actor_ring_anchor;
        direction_offset = (map_data->facing >> 8) & 0xE;
        flag_nearby_seven_by_seven_tiles(
            (s16)(reference_tile_object.tile_x +
                  (dir_step_x[direction_offset >> 1] * 4)),
            (s16)(reference_tile_object.tile_y +
                  (dir_step_y[direction_offset >> 1] * 4)));
        object_bytes->spell.phase++;
                        /* fallthrough */

    case 1:
        if ((object_bytes->spell.context[0] & 0x80) != 0) {
            source = object_bytes->spell.caster;
            created_obj = create_brightening_fading_effect(NODE_HEADER(source)->position, source);
            object_bytes->unk_0C = created_obj;
            if (created_obj != 0) {
                display = primary_actor_record;
                object_bytes->unk_1C = 0x10;
                display->unk_A4.halves.high--;
                object_bytes->spell.phase++;
            }
        }
        break;

    case 2:
        object_bytes->unk_1C--;
        if (object_bytes->unk_1C >= 0) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        object_bytes->spell.phase++;
                            /* fallthrough */

    case 3:
        if (brightening_effect_update_count == 0) {
            restore_saved_map_tile_region();
            object_bytes->spell.phase++;
        }
        break;

    case 4:
        if ((s16)terrain_effect_update_count == 0) {
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_HEADER(object_bytes)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    rect.x = 0x340;
    rect.y = 0x180;
    rect.data.half.z = 0x70;
    rect.data.half.w = 0x70;
    draw_textured_ellipse(brightening_effect_ellipse_data, &rect, 0, 2);

    for (row_index = 0, cell_size = 0x10, row = terrain_effect_cell_surfaces[0], y = 0x180;
         row_index < 7; row_index++) {
        for (col_index = 0; col_index < 7;) {
            rect.x = 0x340 + col_index * 0x10;
            rect.y = y;
            rect.data.half.z = cell_size;
            rect.data.half.w = cell_size;
            cell_value = row[col_index];
            draw_buffered_textured_quad_pair(&rect, cell_value);
            col_index++;
        }
        row += 8;
        y += 0x10;
    }

    terrain_effect_update_count = 0;
    bright_effect_palette_work[8] = (palette->frame_counter & 0x1F) + 0x80;
    bright_effect_palette_work[9] = palette->frame_counter & 0x1F;
}
#include "shared/slus_callbacks.h"
#include "dungeon/effect/particle/brightening_fade.h"

   /* Updates the effect position, brightens and fades its primitive, and marks completion. */
void update_brightening_fading_effect(BrighteningFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 phase;
    u16 phase_value;
    ObjectPosition *base_position;
    SpriteFrameState *source_state;

    terrain_effect_update_count = terrain_effect_update_count + 1;
    phase = effect->phase;
    phase_value = (u16)effect->phase;

    if (phase == 0) {
        source_state = effect->source_node->sprite;
        if (effect->initialized == 0) {
            if (resolve_record_orientation_or_fallback(source_state->source, source_state,
                              &effect->attachment, 0) != 0) {
                effect->initialized = 1;
            } else if (source_state->flags & 0x8000) {
                effect->initialized = 1;
                effect->attachment.vz = -0x40;
            }
            if (effect->initialized == 0) {
                return;
            }
        }

        base_position = effect->source_node->position;
        position->x.w.i =
            base_position->x.w.i + effect->attachment.vx;
        position->y.w.i =
            base_position->y.w.i + effect->attachment.vy;
        position->z.w.i =
            base_position->z.w.i + (u16)effect->attachment.vz;
        if (allocate_nine_position_objects(position) != 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase = (u16)((u16)effect->phase + 1);
        }
    } else if (phase == 1) {
        if (sprite->color.c.r < 0xC0) {
            sprite->color.word += 0x202020;
        } else {
            effect->phase = phase_value + 1;
        }
    } else if (phase == 2) {
        sprite->color.word += 0xFFEFEFF0;
        if (sprite->color.c.r == 0) {
            NODE_HEADER(effect)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}

   /* obj in func_8002453C */

   /* part in func_8002453C */





/* Creates an object, initializes its parts, and loads its graphics. */
void *create_brightening_fading_effect(ObjectPosition *source, ActorRecord *source_body)
{
    GpuRectBuffer rect;
    s32 rect_size;
    ObjectNodeHeader *obj;
    ObjectPosition *motion;
    SpriteFrameState *sprite;
    BrighteningFadeBody *effect;
    void *handle;

    obj = allocate_flagged_object_node(2);
    if (obj != NULL) {
        rect.words[0] = 0x01000340;
        rect_size = 0x200020;
        rect.words[1] = rect_size;
        draw_textured_ellipse(&shared_effect_ellipse_parameters, &rect.rect, 1, 0);
        rect.words[0] = 0x01000360;
        rect.words[1] = rect_size;
        draw_textured_ellipse(&brightening_effect_ellipse_parameters, &rect.rect, 1, 0);
        motion = obj->position;
        obj->update_callback = update_brightening_fading_effect;
        motion->x.w.i = source->x.w.i;
        motion->y.w.i = source->y.w.i;
        motion->z.w.i = source->z.w.i;
        sprite = obj->sprite;
        sprite->source = &bright_effect_sprite_source;
        sprite->scale_y = 0xC00;
        sprite->scale_x = 0xC00;
        effect = NODE_BODY(obj);
        effect->source_node = NODE_HEADER(source_body);
    }
    handle = NULL;
    if (obj != NULL) {
        handle = NODE_BODY(obj);
    }
    return handle;
}

extern s32 rand();

/* Interpolates height with jitter until the phase ends, then advances position by velocity. */
void update_shaking_tile_mesh(SettlingTileMeshBody *state, ObjectPosition *motion)
{
    s32 phase_or_height;
    s16 ticks_left;
    s16 next_ticks;
    u16 counter;

    counter = terrain_effect_update_count;
    phase_or_height = state->phase;
    terrain_effect_update_count = counter + 1;
    if (phase_or_height == 0) {
        ticks_left = state->ticks_left;
        if (ticks_left > 0) {
            s32 fragment_height;
            fragment_height = state->height;
            state->height =
                (u16)state->height +
                ((state->starting_height + state->height_offset - fragment_height) / ticks_left);
            motion->z.w.i =
                ((u16)state->height + (rand() & 3)) - 2;
        }
        next_ticks = (u16)state->ticks_left - 1;
        state->ticks_left = next_ticks;
        if ((next_ticks << 16) <= 0) {
            state->ticks_left = 0x20;
            state->phase = (u16)state->phase + 1;
            return;
        }
    } else {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
    }
}

/* The condition reads the signed
 * counter before updating it. Both
 * paths preserve their counter stores. */


/* Allocate and initialize an object using the map cell at the supplied position. */
void *create_settling_tile_object(s16 world_x, s16 world_y, s16 world_z, s16 coord_60)
{
    ObjectNodeHeader *obj;
    LitMeshSprite *mesh;
    DungeonGenerationCell *cells;
    MapGrid *map;
    SettlingTileMeshBody *coord;
    ObjectPosition *render;
    s32 cell_x;
    s32 cell_y;
    u16 cell;

    map = &g_game_work.map;
    obj = allocate_flagged_object_node(2);
    if (obj != NULL) {
        mesh = (LitMeshSprite *)obj->sprite;
        cell_x = world_x / 64;
        cell_y = world_y / 64;
        cells = map->cells;
        cell = cells[cell_x + (cell_y << map->shiftX)].kind;
        mesh->mesh_index = cell;
        if (cell == 0) {
            u16 obj_flags = obj->flags | 0x8000;
            s32 global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            obj->flags = obj_flags;
            object_flag_block.flags = global_flags;
            return NULL;
        }
        coord = NODE_BODY(obj);
        obj->update_callback = update_shaking_tile_mesh;
        register_node(obj, draw_linked_lit_meshes);
        render = obj->position;
        render->x.w.i = world_x;
        coord->world_x = world_x;
        render->y.w.i = world_y;
        coord->world_y = world_y;
        render->z.w.i = world_z;
        coord->height = world_z;
        mesh->scale[2] = 0x1000;
        mesh->scale[1] = 0x1000;
        mesh->scale[0] = 0x1000;
        mesh->tpage_abr = 0x20;
        mesh->color.word = 0x808080;
        mesh->flags = 0xC;
        coord->ticks_left = 0xC;
        coord->height_offset = coord_60;
        coord->starting_height = world_z;
    }
    return obj;
}

/* Animate nearby tile heights and fade the color, then finalize the dungeon transition. */
void animate_tile_heights_and_transition(DungeonState *state, ObjectPosition *origin) {
    FadeColor *fade_color;
    s32 grid_x;
    s32 grid_y;
    s32 tile_x;
    s32 grid_y_fixed;
    s32 tile_y;
    s32 grid_x_fixed;
    s32 scratch;
    s32 offset_y;
    s32 random_value;
    ActorRecord *tile;
    u16 timer;

    terrain_effect_update_count++;
    if (state->active == 0) {
        if (!(state->timer & 3)) {
            initialize_timed_motion_step(8, 16);
        }
        fade_color = (FadeColor *)&brightening_effect_ellipse_data;
        fade_color->red += (0xF0 - fade_color->red) / (s16)state->timer;
        fade_color->green += (0x40 - fade_color->green) / (s16)state->timer;
        fade_color->blue += (0x20 - fade_color->blue) / (s16)state->timer;

        grid_y = 1;
        do {
            grid_x = 1;
            scratch = ((u16)origin->y.w.i >> 6) - 3;
            tile_y = scratch + grid_y;
            do {
                scratch = ((u16)origin->x.w.i >> 6) - 3;
                tile_x = scratch + grid_x;
                random_value = func_80069EF8() & 7;
                terrain_effect_height_grid[grid_y][grid_x] += (s8)terrain_effect_height_steps[grid_y][grid_x] - random_value;
                tile = find_eligible_entry_at_coordinates(dungeon_actor_ring_anchor, tile_x & 0xFFFF, tile_y & 0xFFFF);
                if (tile != 0 && tile != bright_effect_source_actor) {
                    NODE_HEADER(tile)->position->z.w.i =
                        terrain_effect_height_grid[grid_y][grid_x] + origin->z.w.i;
                }
                if (!(func_80069EF8() & 7)) {
                    spawn_ballistic_tile_fragment_particle((s16)(tile_x << 6), (s16)(tile_y << 6),
                                  (s16)terrain_effect_height_grid[grid_y][grid_x], (s16)grid_x,
                                  (s16)grid_y);
                }
                grid_x++;
            } while (grid_x < 7);
            grid_y++;
        } while (grid_y < 7);

        timer = state->timer - 1;
        state->timer = timer;
        if ((timer << 16) <= 0) {
            grid_y = 0;
            do {
                grid_x = 0;
                grid_y_fixed = grid_y << 16;
                grid_x_fixed = grid_x;
                do {
                    scratch = grid_x - 3;
                    tile = find_eligible_entry_at_coordinates(dungeon_actor_ring_anchor,
                                         (((u16)origin->x.w.i >> 6) + scratch) & 0xFFFF,
                                         (((u16)origin->y.w.i >> 6) + (offset_y = grid_y - 3)) & 0xFFFF);
                    if (tile != 0 && tile != bright_effect_source_actor) {
                        apply_attack_power_and_element_effects(
                            tile, 16, bright_effect_config_byte, 9,
                            (s16)calculate_planar_heading(grid_x_fixed >> 16,
                                               grid_y_fixed >> 16, 3, 3),
                            bright_effect_attacker_actor, 2);
                        tile->flags14 &= 0xFFEFFFFF;
                    }
                    create_terrain_tile_quad(grid_x_fixed >> 16, grid_y_fixed >> 16, origin);
                    grid_x_fixed += 0x10000;
                    grid_x++;
                } while (grid_x < 7);
                grid_y++;
            } while (grid_y < 7);
            state->timer = 8;
            state->active++;
            return;
        }
    } else {
        timer = state->timer - 1;
        state->timer = timer;
        if ((timer << 16) <= 0) {
            NODE_HEADER(state)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
#include "shared/gpu_packets.h"

   /* scratch in project_height_grid_object_quad */

   /* table in project_height_grid_object_quad */

   /* table2 in project_height_grid_object_quad */

   /* base in project_height_grid_object_quad */

   /* object in project_height_grid_object_quad */

   /* texture in project_height_grid_object_quad */

   /* packet in project_height_grid_object_quad */

   /* *global in project_height_grid_object_quad */

#define VFIELD(p, type, offset) (*(volatile type *)((u8 *)(p) + (offset)))

/* Updates the texture V coordinate and the adjusted width. */
static __inline__ void set_v_width(HeightGridQuadScratch *scratch, s32 v, s32 width)
{
    VFIELD(scratch, s32, 0x10) = width;
    scratch->texture_v = v;
}

/* Project a textured object quad onto the height grid and add it to the ordering table. */
void project_height_grid_object_quad(SpritePartTexture *tile_command, ObjectPosition *origin, SpriteFrameState *object, s16 tile_x, s16 tile_y)
{
    GpuContext **render_state = &g_game_work.draw_buffer;
    HeightGridQuadScratch *scratch = (HeightGridQuadScratch *)0x1F800000;
    u8 *height_grid = ((u8 *)terrain_effect_height_grid);
    GpuContext *render_ctx;
    TerrainQuadPacket *packet;
    SpritePartTexture *texture;
    S_8195F43C_2 *height_row;
    S_8195F43C_3 *next_height_row;
    u32 depth;
    s16 left;
    s16 right;
    s16 top;
    s16 bottom;
    s32 visible_0;
    s32 visible_1;
    s32 visible_2;
    s32 visible_3;
    s32 visible_01;
    s32 visible_012;
    s32 edge_uv;
    u32 address_mask;
    u32 tag_mask;
    u16 page_offset;
    s32 scale_y;

    (void)tile_command;
    render_ctx = *render_state;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->object_matrix.t[0] = origin->x.w.i + ((tile_x - 3) << 6);
    scratch->object_matrix.t[1] = origin->y.w.i + ((tile_y - 3) << 6);
    scratch->object_matrix.t[2] = origin->z.w.i;

    height_row = (S_8195F43C_2 *)((u32)(tile_y * 2) +
        (unsigned long)(height_grid + tile_x * 0x10));
    height_grid += 0x10;
    next_height_row = (S_8195F43C_3 *)((u32)(tile_y * 2) +
        (unsigned long)(height_grid + tile_x * 0x10));
    {

        depth = height_row->unk_00;
        scratch->vertices[0].vz = (s16)depth / 2;
    }
    scratch->vertices[1].vz = (s16)next_height_row->unk_00 / 2;
    scratch->vertices[2].vz = (s16)height_row->unk_02 / 2;
    scratch->vertices[3].vz = (s16)next_height_row->unk_02 / 2;

    packet = render_ctx->packetCursor;
    PushMatrix();

    /* BYTES: Keep the scale read between the two word stores and the angle clears. */
    VFIELD(scratch, u32, 0x30) = object->scale_x * 2;
    scale_y = object->scale_y;
    VFIELD(scratch, u32, 0x38) = 0x2000;
    VFIELD(scratch, u16, 0x102) = 0;
    VFIELD(scratch, u16, 0x104) = 0;
    VFIELD(scratch, u16, 0x100) = 0;
    scratch->scale.y = scale_y * 2;
    RotMatrix(&scratch->object_angles, &scratch->object_matrix);
    ReadRotMatrix(&scratch->camera_matrix);
    CompMatrix(&scratch->camera_matrix, &scratch->object_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = object->source;
    left = texture->offset_x;
    scratch->vertices[2].vx = left;
    scratch->vertices[0].vx = left;
    right = left + texture->width;
    scratch->vertices[3].vx = right;
    scratch->vertices[1].vx = right;
    top = texture->offset_y;
    scratch->vertices[1].vy = top;
    scratch->vertices[0].vy = top;
    bottom = top + texture->height;
    scratch->vertices[3].vy = bottom;
    scratch->vertices[2].vy = bottom;

    depth = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                          &scratch->vertices[2], &scratch->vertices[3],
                          &packet->xy0.word, &packet->xy1.word,
                          &packet->xy2.word, &packet->xy3.word,
                          &scratch->depth_cue, &scratch->gte_flag);
    scratch->sort_depth = depth;

    if (depth < 0x1E0U) {
        visible_0 = 0;
        if ((u16)(packet->xy0.parts.x + 0x20) < 0x181U) {
            visible_0 = (u16)(packet->xy0.parts.y + 0x20) < 0x121U;
        }
        visible_1 = 0;
        if ((u16)(packet->xy1.parts.x + 0x20) < 0x181U) {
            visible_1 = (u16)(packet->xy1.parts.y + 0x20) < 0x121U;
        }
        visible_01 = visible_0 | visible_1;
        visible_2 = 0;
        if ((u16)(packet->xy2.parts.x + 0x20) < 0x181U) {
            visible_2 = (u16)(packet->xy2.parts.y + 0x20) < 0x121U;
        }
        visible_012 = visible_01 | visible_2;
        visible_3 = 0;
        if ((u16)(packet->xy3.parts.x + 0x20) < 0x181U) {
            visible_3 = (u16)(packet->xy3.parts.y + 0x20) < 0x121U;
        }

        if ((visible_012 | visible_3) != 0) {
            scratch->texture_u = texture->u0;
            scratch->texture_width = texture->width;
            scratch->texture_v = texture->v0;
            scratch->texture_height = texture->height;

            packet->uv0.h.attr = object->clut + texture->clut;
            page_offset = object->tpage_abr;
            if (page_offset != 0) {
                packet->uv1.h.attr = page_offset + (texture->tpage & 0xFF9F);
            } else {
                packet->uv1.h.attr = texture->tpage;
            }

            {
                s32 u;
                s32 width;

                u = scratch->texture_u;
                width = scratch->texture_width;
                if (u + width >= 0x100) {
                    scratch->texture_width = width - 1;
                }
            }
            {
                s32 v;
                s32 height;

                v = scratch->texture_v;
                height = scratch->texture_height;
                if (v + height >= 0x100) {
                    scratch->texture_height = height - 1;
                }
            }

            {
                s32 v_end;
                u16 uv_row;
                u16 packed_u;

                {
                    s32 v;

                    {
                        s32 width;

                        width = scratch->texture_width;
                        edge_uv = scratch->texture_u;
                        v = scratch->texture_v;
                        width += edge_uv;
                        edge_uv = v;
                        set_v_width(scratch, edge_uv, width);
                    }
                    {

                        v_end = VFIELD(scratch, s32, 0x14);
                        edge_uv <<= 8;
                        scratch->texture_v = edge_uv;
                        uv_row = VFIELD(scratch, u16, 0xC);
                        v_end += v;
                    }
                }
                VFIELD(scratch, s32, 0x14) = v_end;
                packed_u = (u16)scratch->texture_u;
                scratch->texture_height = v_end << 8;
                packet->uv0.h.uv = uv_row + packed_u;
            }
            packet->uv1.h.uv = (u16)scratch->texture_v + (u16)scratch->texture_width;
            packet->uv2.h.uv = (u16)scratch->texture_height + (u16)scratch->texture_u;
            packet->uv3.h.uv = (u16)scratch->texture_height + (u16)scratch->texture_width;

            if (scratch->composed_matrix.m[0][0] >= 0x1800) {
                edge_uv = packet->uv3.b.texel_u;
                {
                    s32 edge_uv_prev;

                    edge_uv_prev = edge_uv + 0xFF;
                    packet->uv3.b.texel_u = edge_uv_prev;
                }
                packet->uv1.b.texel_u = edge_uv;
            }
            if (scratch->composed_matrix.m[1][1] >= 0x1800) {
                edge_uv = packet->uv3.b.texel_v;
                {
                    s32 edge_uv_prev;

                    edge_uv_prev = edge_uv + 0xFF;
                    packet->uv3.b.texel_v = edge_uv_prev;
                }
                packet->uv2.b.texel_v = edge_uv;
            }
            if ((s16)packet->xy0.parts.x > (s16)packet->xy3.parts.x) {
                packet->uv1.b.texel_u--;
                packet->uv3.b.texel_u--;
            }
            if ((s16)packet->xy0.parts.y > (s16)packet->xy3.parts.y) {
                packet->uv2.b.texel_v--;
                packet->uv3.b.texel_v--;
            }

            packet->color.word = object->color.word;
            packet->tag.link.len = 9;
            packet->color.c.code = 0x2C;
            if (object->flags & 4) {
                packet->color.c.code = 0x2E;
            }

            address_mask = 0x00FFFFFF;
            tag_mask = 0xFF000000;
            packet->tag.w = (packet->tag.w & tag_mask) |
                (scratch->ordering_table[scratch->sort_depth] & address_mask);
            scratch->ordering_table[scratch->sort_depth] =
                (scratch->ordering_table[scratch->sort_depth] & tag_mask) |
                ((u32)packet & address_mask);
            packet++;
        }
    }

    PopMatrix();
    (*render_state)->packetCursor = packet;
}

/* Sets tile bounds and dispatches tiles for a seven-by-seven grid. */
s32 draw_seven_by_seven_tile_grid(SpritePartTexture *tile_data, ObjectPosition *draw_arg_1, SpriteFrameState *draw_arg_2) {
    s32 column;
    s32 row;
    s32 tile_y;
    s32 row_arg;
    s32 tile_size;
    s32 edge_size;
    s32 last_tile;

    row = 0;
    last_tile = 6;
    edge_size = 0xF;
    tile_size = 0x10;
    tile_y = -0x80;
    do {
        column = 0;
        row_arg = (s16)row;
        do {
            tile_data->u0 = column * 0x10;
            tile_data->v0 = tile_y;
            if (column == last_tile) {
                tile_data->width = edge_size;
            } else {
                tile_data->width = tile_size;
            }
            if (row == last_tile) {
                tile_data->height = edge_size;
            } else {
                tile_data->height = tile_size;
            }
            project_height_grid_object_quad(tile_data, draw_arg_1, draw_arg_2, (s16)column, row_arg);
            column += 1;
        } while (column < 7);
        row += 1;
        tile_y += 0x10;
    } while (row < 7);
    return 0;
}

/* Clears the 8-by-8 grid and initializes an object at the given position. */
void create_animated_tile_grid(s16 x, s16 y, s16 z) {
    s16 row_index;
    s16 column_index;
    s16 next_row;
    s16 next_column;
    u16 *row;
    void *init_object;
    void *callback;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    S_8195FB34_3 *object_data;

    row_index = 0;
    do {
        column_index = 0;
        row = terrain_effect_height_grid[row_index];
        do {
            row[column_index] = 0;
            next_column = column_index + 1;
            column_index = next_column;
        } while (next_column < 8);
        next_row = row_index + 1;
        row_index = next_row;
    } while (next_row < 8);
    object = allocate_flagged_object_node(0x202);
    if (object != NULL) {
        init_object = object;

        callback = animate_tile_heights_and_transition;

        object->update_callback = callback;
        register_node(init_object, draw_seven_by_seven_tile_grid);
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        render_state = object->sprite;
        render_state->scale_y = 0x2000;
        render_state->scale_x = 0x2000;
        render_state->color.word = 0x808080;
        object_data = NODE_BODY(object);
        render_state->tpage_abr = 0x20;
        object_data->unk_00 = 0xF8F82CC0;
        object_data->unk_04 = 0x13D;
        render_state->source = object_data;
        object_data->unk_4C = 0x10;
    }
}

/* Advance motion, fade the effect, and flag expiry when its timer runs out. */
void advance_ballistic_fading_effect(BallisticTileFragmentBody *state, ObjectPosition *motion, SpriteFrameState *effect)
{
    u8 brightness;
    s16 ticks_left;

    terrain_effect_update_count++;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += 0x40000;

    effect->angle_x += effect->offset_x;
    effect->angle_y += effect->offset_y;

    brightness = effect->color.c.r;
    brightness = brightness - brightness / state->ticks_left;
    effect->color.c.b = effect->color.c.g = effect->color.c.r = brightness;

    ticks_left = state->ticks_left - 1;
    state->ticks_left = ticks_left;
    if ((ticks_left << 16) <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

   /* Transform a textured quad and add it to the ordering table if visible. */
void draw_depth_biased_textured_quad(s32 unused, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    s32 view_matrix[8];
    S_8195FD40_0 *scratch = (S_8195FD40_0 *)0x1F800000;
    GpuContext **render_context = &g_game_work.draw_buffer;
    u32 *ot_entry;
    s32 packet_addr;
    s32 corner0_visible;
    s32 corner1_visible;
    s32 corner2_visible;
    s32 corner3_visible;
    s32 first_two_visible;
    s32 first_three_visible;
    s8 u_right;
    s8 v_bottom;
    u32 depth;
    u8 u_left;
    u8 v_top;
    TerrainQuadPacket *packet;
    SpritePartTexture *texture;

    (void)unused;
    scratch->ordering_table = &(*render_context)->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->object_matrix.t[0] = position->x.w.i;
    scratch->object_matrix.t[1] = position->y.w.i;
    scratch->object_matrix.t[2] = position->z.w.i;
    packet = (*render_context)->packetCursor;
    texture = sprite->source;
    PushMatrix();

    scratch->unk_30 = sprite->scale_x * 2;
    scratch->unk_34 = sprite->scale_y * 2;
    scratch->unk_38 = 0x2000;
    scratch->unk_100 = sprite->angle_x;
    scratch->unk_104 = sprite->angle_z;
    scratch->unk_102 = sprite->angle_y;
    RotMatrix(&scratch->unk_100, &scratch->object_matrix);
    ReadRotMatrix(&view_matrix);
    CompMatrix(&view_matrix, &scratch->object_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->unk_30);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    scratch->vertices[1].xy = 0x20;
    scratch->vertices[3].xy = 0x200000;
    scratch->vertices[2].xy = 0x200000;
    scratch->vertices[0].xy = 0;
    scratch->vertices[3].z = 0;
    scratch->vertices[2].z = 0;
    scratch->vertices[1].z = 0;
    scratch->vertices[0].z = 0;
    depth = RotAverage4(&scratch->vertices[0].xy, &scratch->vertices[1].xy,
                          &scratch->vertices[2].xy, &scratch->vertices[3].xy,
                          &packet->xy0.word, &packet->xy1.word,
                          &packet->xy2.word, &packet->xy3.word,
                          &scratch->depth_cue, &scratch->gte_flag) - depth_bias;
    scratch->unk_C0 = depth;

    if (depth < 0x1E0U) {
        corner0_visible = 0;
        if ((u16)(packet->xy0.parts.x + 0x20) < 0x181U) {
            corner0_visible = (u16)(packet->xy0.parts.y + 0x20) < 0x121U;
        }
        corner1_visible = 0;
        if ((u16)(packet->xy1.parts.x + 0x20) < 0x181U) {
            corner1_visible = (u16)(packet->xy1.parts.y + 0x20) < 0x121U;
        }
        corner2_visible = 0;
        first_two_visible = corner0_visible | corner1_visible;
        if ((u16)(packet->xy2.parts.x + 0x20) < 0x181U) {
            corner2_visible = (u16)(packet->xy2.parts.y + 0x20) < 0x121U;
        }
        corner3_visible = 0;
        first_three_visible = first_two_visible | corner2_visible;
        if ((u16)(packet->xy3.parts.x + 0x20) < 0x181U) {
            corner3_visible = (u16)(packet->xy3.parts.y + 0x20) < 0x121U;
        }

        if ((first_three_visible | corner3_visible) != 0) {
            u_left = texture->u0;
            packet->uv2.b.texel_u = u_left;
            packet->uv0.b.texel_u = u_left;
            u_right = texture->u0 + texture->width;
            packet->uv3.b.texel_u = u_right;
            packet->uv1.b.texel_u = u_right;
            v_top = texture->v0;
            packet->uv1.b.texel_v = v_top;
            packet->uv0.b.texel_v = v_top;
            v_bottom = texture->v0 + texture->height;
            packet->uv3.b.texel_v = v_bottom;
            packet->uv2.b.texel_v = v_bottom;
            packet->uv1.h.attr = texture->tpage;
            /* The color and command are written together before setting the packet type. */
            packet->color.word = sprite->color.word;
            packet->tag.link.len = 9;
            packet->color.c.code = 0x2C;
            if (sprite->flags & 4) {
                packet->color.c.code = 0x2E;
            }
            packet_addr = (unsigned long)packet & 0xFFFFFF;
            packet->tag.w = (packet->tag.w & 0xFF000000) |
                (scratch->ordering_table[scratch->unk_C0] & 0xFFFFFF);
            /* BYTES: Direct table indexing changes the draw routine. Keep the byte displacement. */
            ot_entry = (u32 *)((scratch->unk_C0 * 4) +
                               (unsigned long)scratch->ordering_table);
            packet++;
            *ot_entry = (*ot_entry & 0xFF000000) | packet_addr;
        }
    }
    PopMatrix();
    (*render_context)->packetCursor = packet;
}
#include "modules/dungeon_draw_chain.h"

/* Draw each payload in the linked object chain: the payload follows its node
 * header, and the header's link leads to the next object's header.
 */
s32 draw_linked_object_chain(BallisticTileFragmentBody *payload, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectNodeHeader *next;
    while (1) {
        draw_depth_biased_textured_quad((s32)payload, position, sprite, sprite->depth_bias);
        next = NODE_HEADER(payload)->chain_next;
        if (next == 0) return 0;
        payload = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
}


   /* object in spawn_ballistic_tile_fragment_particle */

   /* position in spawn_ballistic_tile_fragment_particle */

   /* render in spawn_ballistic_tile_fragment_particle */

   /* primitive in spawn_ballistic_tile_fragment_particle */

struct ObjectNodeHeader;
extern s32 rand();

/* Spawn a textured particle with randomized motion at the given position. */
void spawn_ballistic_tile_fragment_particle(s16 x, s16 y, s16 z, s16 tile_col, s16 tile_row) {
    s32 random_angle;
    s32 primitive_word;
    s16 tile_row_copy;
    ObjectPosition *position;
    BallisticTileFragmentBody *primitive;
    SpriteFrameState *render;
    ObjectNodeHeader *object;

    tile_row_copy = tile_row;
    object = allocate_flagged_object_node(0x202);
    if (object != NULL) {
        object->update_callback = advance_ballistic_fading_effect;
        register_node(object, draw_linked_object_chain);
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        position->velocity_x.w.i = (rand() & 0xF) - 8;
        position->velocity_y.w.i = (rand() & 0xF) - 8;
        position->velocity_z.w.i = -0x10 - (rand() & 0xF);
        render = object->sprite;
        render->scale_y = 0x400;
        render->scale_x = 0x400;
        random_angle = rand();
        render->offset_x = rcos(random_angle);
        render->offset_y = rsin(random_angle);
        render->tpage_abr = 0x20;
        primitive = NODE_BODY(object);
        render->flags = 0xC;
        render->color.word = 0x808080;
        primitive_word = 0xF8F82CC0;
        /* BYTES: Splitting the packed texture command changes the creator. */
        *(s32 *)&primitive->part.flags = primitive_word;
        primitive->part.tpage = 0x13D;
        primitive->part.u0 = (s8)(tile_col * 0x10);
        primitive->part.v0 = (s8)(((s32)(tile_row << 0x10) >> 0xC) - 0x80);
        primitive->part.width = tile_col == 7 ? 0xF : 0x10;
        primitive->part.height = tile_row_copy == 7 ? 0xF : 0x10;
        primitive->ticks_left = (rand(primitive_word) & 0x1F) + 0x20;
        render->source = &primitive->part;
    }
}


/* Sample a 7 by 7 area around the given tile and flag the tiles found there. */
void flag_nearby_seven_by_seven_tiles(s32 input_x, s32 center_y) {
    u16 center_x = input_x;
    MapGrid *width_ref = &g_game_work.map;
    s32 one = 1;
    s16 tile_x;
    s32 signed_y;
    s32 tile_y;
    u16 *sample_row;
    s32 world_y;
    s32 sample_y;
    u16 *sample_ptr;
    u32 col;
    u32 row;
    s32 sample_x;
    s32 tile_sample;
    ActorRecord *map;
    ActorRecord *tile;
    u32 output_row;
    s32 output_value;

    tile_y = center_y - 3;
    row = 0;
    sample_row = bright_effect_height_samples;
    *bright_effect_center_column = center_x;
    *bright_effect_center_row = center_y;
    do {
        tile_x = center_x - 3;
        col = 0;
        tile_sample = tile_y << 16;
        signed_y = tile_sample >> 16;
        world_y = signed_y;
        world_y <<= 6;
        sample_y = world_y + 0x20;
        sample_ptr = sample_row;
        do {
            tile_sample = get_surface_height_at_coordinates((tile_x << 6) & 0xFFC0, (u16)world_y);
            map = (dungeon_actor_ring_anchor);
            *sample_ptr = 0 - tile_sample;
            tile = find_eligible_entry_at_coordinates(map, (u16)tile_x, (u16)tile_y);
            if ((tile != NULL) && (tile != bright_effect_source_actor)) {
                tile->flags14 |= 0x100000;
            }
            sample_x = (s16)tile_x;
            if (sample_x < 0 || sample_x >= (one << width_ref->shiftX) || signed_y < 0 ||
                signed_y >= (one << width_ref->shiftY)) {
                output_value = 0;
            } else {
                sample_x <<= 6;
                sample_x += 0x20;
                sample_x &= 0xFFE0;
                output_value = select_containing_cell_surface(sample_x, sample_y & 0xFFFF, -0x400);
            }
            tile_sample = (u32)&terrain_effect_cell_surfaces[0][0];
            output_row = (u32)tile_sample;
            output_row += row << 5;
            ((s32 *)output_row)[col] = output_value;
            sample_ptr += 1;
            col += 1;
            tile_x += 1;
        } while (col < 7U);
        sample_row += 8;
        row += 1;
        tile_y += 1;
    } while (row < 7U);
}


/* Copies a 7-by-7 tile region from the source grid into the dungeon map around the current coordinates. */
void restore_saved_map_tile_region(void)
{
    GameWork *work;
    MapGrid *map;
    s16 row;
    s16 first_column;
    s32 rows_copied;
    s32 columns_copied;
    u16 *source_row;
    u16 *source_tile;
    u16 tile_value;
    u8 center_row;
    u8 center_column;

    work = &g_game_work;
    map = &work->map;
    rows_copied = 0;
    source_row = bright_effect_height_samples;
    center_row = bright_effect_center_row[0];
    center_column = bright_effect_center_column[0];
    row = center_row - 3;
    first_column = center_column - 3;
    do {
        s16 column;
        s32 row_index;

        column = first_column;
        columns_copied = 0;
        row_index = row;
        source_tile = source_row;
        do {
            tile_value = *source_tile++;
            columns_copied++;
            ((DungeonGenerationCell *)map->cells)[column + (row_index << map->shiftX)].value = tile_value;
            column++;
            if (columns_copied >= 7) {
                break;
            }
        } while (1);
        source_row += 8;
        rows_copied++;
        row++;
    } while (rows_copied < 7);
}


   /* Select a cell surface at the given position using plane height and containment tests. */
void *select_containing_cell_surface(s32 world_x, s32 world_y, s16 min_height) {
    S_81960530_0 *scratch;
    LitMeshFace *polygon;
    u8 *vertices;
    SVECTOR *planes;
    LitMeshFace *best_polygon;
    DungeonGenerationCell *map_entry;
    PackedQuadVertex *vertex;
    SVECTOR *plane_vertex;
    MapGrid *map_data;
    SVECTOR *plane;
    s16 cell_index;
    s32 height;
    u16 cell_x;
    u16 cell_y;

    scratch = (S_81960530_0 *)0x1F800000;
    scratch->query.best_height = 0x400;
    scratch->query.query_x = world_x & 0x3F;
    scratch->query.query_y = world_y & 0x3F;
    scratch->query.limit = min_height;

    cell_index = (u16)world_x >> 6;
    scratch->query.cell_index = cell_index;
    map_data = &g_game_work.map;
    cell_index += ((u16)world_y >> 6) << map_data->shiftX;
    scratch->query.cell_index = cell_index;
    map_entry = (DungeonGenerationCell *)((long)cell_index * 6 + (unsigned long)map_data->cells);
    vertices = map_data->vertices;
    planes = map_data->surface_planes;
    best_polygon = 0;
    if (map_entry->kind != 0) {
        scratch->query.face_offset = -(u16)map_entry->value;
        best_polygon = map_data->cell_faces[map_entry->kind];
        polygon = best_polygon;
        if (planes[best_polygon->normal_index].vz < -0x7FF) {
            do {
                if ((polygon->flags & 1) == 0) {
                    cell_x = scratch->query.query_x;
                    cell_y = scratch->query.query_y;

                    vertex = (PackedQuadVertex *)((unsigned long)polygon->vertex_indices[0] * sizeof(*vertex) + (unsigned long)vertices);
                    scratch->unk_154.at00.v = vertex->xy;
                    scratch->unk_154.at00u.v = scratch->unk_154.at00p.v - cell_x;
                    scratch->unk_154.at02.v = scratch->unk_154.at02u.v - cell_y;

                    vertex = (PackedQuadVertex *)((unsigned long)polygon->vertex_indices[1] * sizeof(*vertex) + (unsigned long)vertices);
                    scratch->unk_158.at00.v = vertex->xy;
                    scratch->unk_158.at00u.v = scratch->unk_158.at00p.v - cell_x;
                    scratch->unk_158.at02.v = scratch->unk_158.at02u.v - cell_y;

                    vertex = (PackedQuadVertex *)((unsigned long)polygon->vertex_indices[3] * sizeof(*vertex) + (unsigned long)vertices);
                    scratch->unk_15C.at00.v = vertex->xy;
                    scratch->unk_15C.at00u.v = scratch->unk_15C.at00p.v - cell_x;
                    scratch->unk_15C.at02.v = scratch->unk_15C.at02u.v - cell_y;

                    vertex = (PackedQuadVertex *)((unsigned long)polygon->vertex_indices[2] * sizeof(*vertex) + (unsigned long)vertices);
                    scratch->unk_160.at00.v = vertex->xy;
                    scratch->unk_160.at00u.v = scratch->unk_160.at00p.v - cell_x;
                    scratch->unk_160.at02.v = scratch->unk_160.at02u.v - cell_y;

                    if (is_point_in_quad(scratch) != 0) {
                        plane = (SVECTOR *)((unsigned long)polygon->normal_index * sizeof(*plane) + (unsigned long)planes);
                        plane_vertex = (SVECTOR *)((unsigned long)polygon->vertex_indices[0] * sizeof(*plane_vertex)
                            + (unsigned long)vertices);
                        height = (plane->vx * (plane_vertex->vx
                            - (s16)scratch->query.query_x) +
                                  plane->vy * (plane_vertex->vy
                                      - (s16)scratch->query.query_y) +
                                  plane->vz * plane_vertex->vz) /
                                plane->vz;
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
            } while (planes[polygon->normal_index].vz < -0x7FF);
        }
    }

    return best_polygon;
}

/* Renders data with the active buffer offset between ordering-table commands. */
void draw_buffered_textured_quad_pair(void *draw_data, s32 draw_mode)
{
    u8 *start_packet;
    u8 *end_packet;
    s16 buffer_shift;
    void *ordering_table;
    s32 mode_offset;
    s32 base_offset;
    GpuContext **draw_contexts;
    GpuContext *draw_context;
    GpuContext *end_context;

    draw_context = g_game_work.draw_buffer;
    draw_contexts = &g_game_work.draw_buffer;
    buffer_shift = draw_context != upper_draw_context;
    start_packet = draw_context->packetCursor;
    ordering_table = &draw_context->orderTag[528];
    draw_context->packetCursor = start_packet + 0xC;
    SetDrawArea(start_packet, g_game_work.draw_buffer, draw_context);
    {
        void *packet_table;
        u8 *packet_addr;

        packet_table = ordering_table;
        packet_addr = start_packet;
        AddPrim(packet_table, packet_addr);
    }

    if (draw_mode != 0) {
        s32 needs_shift;

        needs_shift = buffer_shift;
        mode_offset = 0;
        if (needs_shift != 0) {
            mode_offset = -0xE0;
        }
        build_shaded_textured_quad(mode_offset, draw_data, draw_mode, ordering_table);
    }

    {
        s32 needs_shift;

        needs_shift = buffer_shift;
        base_offset = 0;
        if (needs_shift != 0) {
            base_offset = -0xE0;
        }
    }
    build_shaded_textured_quad(base_offset, draw_data, 0, ordering_table);

    end_context = *draw_contexts;
    end_packet = end_context->packetCursor;
    end_context->packetCursor = end_packet + 0xC;
    SetDrawArea(end_packet, draw_data);
    AddPrim(ordering_table, end_packet);
}

/* The draw workspace and ordering-table base are reused
 * across packet setup. The output buffer is
 * selected from the comparison with the current context. */

extern u8 bright_effect_palette_work[12];
typedef struct TextureConfig {
    u8 pad0[4];
    u16 word4;
    u16 word6;
    u8 byte8;
    u8 byte9;
    u8 byteA;
    u8 byteB;
} TextureConfig;

/* Subtracts the 160-pixel screen center from X and adds the supplied offset. */
static __inline__ u16 translate_x(s32 x, u16 offset) { x -= 0xA0; return offset + x; }

/* Builds and submits a shaded textured quad at the requested screen position. */
void build_shaded_textured_quad(s32 y_offset, Input *origin, Input *quad_data, s32 draw_depth) {
    GpuContext *root = g_game_work.draw_buffer;
    TerrainQuadPacket *record;
    Input *quad_input = quad_data;
    GameWork *globals;
    TableEntry *vertex_table;
    Bank56_8196096C_Scratch *scratch;
    s32 saved_y_offset = y_offset;
    TextureConfig *texture_config;
    u16 texture_word;
    s32 corner_uv;
    s32 neutral_color;
    s32 shade;

    record = root->packetCursor;
    globals = &g_game_work;
    scratch = (Bank56_8196096C_Scratch *)0x1F800000;
    scratch->value = draw_depth;
    vertex_table = globals->map.vertices;
    PushMatrix();
    scratch->matrix.t[2] = 0;
    scratch->matrix.t[1] = 0;
    scratch->matrix.t[0] = 0;
    scratch->rotation.vz = 0;
    scratch->rotation.vy = 0;
    scratch->rotation.vx = 0;
    RotMatrix(&scratch->rotation, &scratch->matrix);
    SetTransMatrix(&scratch->matrix);
    SetRotMatrix(&scratch->matrix);
    scratch->vertices[3].z = 0x800;
    scratch->vertices[2].z = 0x800;
    scratch->vertices[1].z = 0x800;
    scratch->vertices[0].z = 0x800;
    if (quad_input != 0) {
        scratch->vertices[0].xy = vertex_table[quad_input->index0].value;
        scratch->vertices[1].xy = vertex_table[quad_input->index1].value;
        scratch->vertices[2].xy = vertex_table[quad_input->index2].value;
        scratch->vertices[3].xy = vertex_table[quad_input->index3].value;
        record->uv0.w = quad_input->value8;
        record->uv1.w = quad_input->valueC;
        record->uv2.h.uv = quad_input->value12;
        neutral_color = 0x808080;
        corner_uv = quad_input->value14;
        record->color.word = neutral_color;
        record->uv3.h.uv = corner_uv;
        SetPolyFT4(record);
    } else {
        scratch->vertices[1].xy = 0x40;
        scratch->vertices[0].xy = 0;
        scratch->vertices[2].xy = 0x400000;
        scratch->vertices[3].xy = 0x400040;
        texture_config = (TextureConfig *)bright_effect_palette_work;
        texture_word = texture_config->word4;
        record->uv1.h.attr = texture_word;
        texture_word = texture_config->word6;
        record->uv0.h.attr = texture_word;
        record->uv2.b.texel_u = texture_config->byte8;
        record->uv0.b.texel_u = record->uv2.b.texel_u;
        record->uv3.b.texel_u = texture_config->byte8 + texture_config->byteA;
        record->uv1.b.texel_u = record->uv3.b.texel_u;
        record->uv1.b.texel_v = texture_config->byte9;
        record->uv0.b.texel_v = record->uv1.b.texel_v;
        record->uv3.b.texel_v = texture_config->byte9 + texture_config->byteB;
        record->uv2.b.texel_v = record->uv3.b.texel_v;
        shade = ((u8)brightening_effect_fade_tick << 7) / 240;
        record->color.c.r = shade;
        record->color.c.b = shade;
        record->color.c.g = shade;
        SetPolyFT4(record);
    }
    RotTransPers4(&scratch->vertices[0],
                  &scratch->vertices[1],
                  &scratch->vertices[2],
                  &scratch->vertices[3],
                  &record->xy0.parts.x, &record->xy1.parts.x,
                  &record->xy2.parts.x, &record->xy3.parts.x,
                  &scratch->depth_cue, &scratch->gte_flag);

    record->xy0.parts.x = translate_x(record->xy0.parts.x, origin->index0);
    record->xy2.parts.x = translate_x(record->xy2.parts.x, origin->index0);
    record->xy1.parts.x = translate_x(record->xy1.parts.x, origin->index0);
    record->xy3.parts.x = translate_x(record->xy3.parts.x, origin->index0);
    {
        s32 coord_y;
        coord_y = record->xy0.parts.y - 0x78;
        coord_y += origin->index1 + saved_y_offset;
        record->xy0.parts.y = coord_y;
        coord_y = record->xy1.parts.y;
        coord_y -= 0x78;
        coord_y += origin->index1 + saved_y_offset;
        record->xy1.parts.y = coord_y;
        coord_y = record->xy2.parts.y;
        coord_y -= 0x78;
        coord_y += origin->index1 + saved_y_offset;
        record->xy2.parts.y = coord_y;
        coord_y = record->xy3.parts.y;
        coord_y -= 0x78;
        coord_y += origin->index1 + saved_y_offset;
        record->xy3.parts.y = coord_y;
    }
    AddPrim(scratch->value, record);
    PopMatrix();
    record++;
    globals->draw_buffer->packetCursor = record;
}

   /* scratch in update_rotating_fading_tile_quad */

   /* the 0x2 bytes before arg0 in update_rotating_fading_tile_quad, addressed as arg0[-1] */

   /* arg0 in update_rotating_fading_tile_quad */

   /* arg1 in update_rotating_fading_tile_quad */

   /* arg2 in update_rotating_fading_tile_quad */

s32 rand();

#include "dungeon/effect/particle/terrain_tile_quad.h"

/* Rotate and move a quad, fade its color in and out, then mark it for removal. */
void update_rotating_fading_tile_quad(TerrainTileQuadBody *quad, ObjectPosition *motion, SpriteFrameState *effect) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    u16 rotation[3];
    s16 remaining_count;
    s16 fade_in_ticks;
    s16 fade_out_ticks;
    s32 blue_step;
    u16 center_z;
    u16 effect_count;
    u8 fade_in_blue;
    u8 fade_in_red;
    u8 fade_in_green;
    u8 fade_out_red;
    u8 fade_out_green;
    u8 fade_out_blue;
    u16 update_count;
    u16 vertex_z;
    TerrainTileQuadBody *quad_body = quad;

    scratch->vertices[0].vx = quad_body->vertices[0].vx - motion->x.w.i;
    scratch->vertices[1].vx = quad_body->vertices[1].vx - motion->x.w.i;
    scratch->vertices[2].vx = quad_body->vertices[2].vx - motion->x.w.i;
    scratch->vertices[3].vx = quad_body->vertices[3].vx - motion->x.w.i;
    scratch->vertices[0].vy = quad_body->vertices[0].vy - motion->y.w.i;
    scratch->vertices[1].vy = quad_body->vertices[1].vy - motion->y.w.i;
    scratch->vertices[2].vy = quad_body->vertices[2].vy - motion->y.w.i;
    scratch->vertices[3].vy = quad_body->vertices[3].vy - motion->y.w.i;
    scratch->vertices[0].vz = quad_body->vertices[0].vz - motion->z.w.i;
    scratch->vertices[1].vz = quad_body->vertices[1].vz - motion->z.w.i;
    update_count = terrain_effect_update_count;
    vertex_z = quad_body->vertices[2].vz;
    center_z = motion->z.w.i;
    terrain_effect_update_count = (u16)(update_count + 1);
    scratch->vertices[2].vz = vertex_z - center_z;
    scratch->vertices[3].vz = quad_body->vertices[3].vz - motion->z.w.i;
    PushMatrix(center_z);
    rotation[0] = effect->angle_x;
    rotation[1] = effect->angle_y;
    rotation[2] = 0;
    scratch->input.vx = effect->scale_x;
    scratch->input.vy = effect->scale_y;
    scratch->input.vz = 0x1000;
    scratch->matrix_50.t[2] = 0;
    scratch->matrix_50.t[1] = 0;
    scratch->matrix_50.t[0] = 0;
    RotMatrix(rotation, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    func_80065320(&scratch->vertices[0], &scratch->rotated[0], &scratch->gte_flag);
    func_80065320(&scratch->vertices[1], &scratch->rotated[1], &scratch->gte_flag);
    func_80065320(&scratch->vertices[2], &scratch->rotated[2], &scratch->gte_flag);
    func_80065320(&scratch->vertices[3], &scratch->rotated[3], &scratch->gte_flag);
    PopMatrix();
    motion->x.v = (s32)(motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32)(motion->y.v + motion->velocity_y.v);
    motion->z.v = (s32)(motion->z.v + motion->velocity_z.v);
    quad_body->vertices[0].vx = (u16)(scratch->rotated[0].vx + motion->x.w.i);
    quad_body->vertices[1].vx = (u16)(scratch->rotated[1].vx + motion->x.w.i);
    quad_body->vertices[2].vx = (u16)(scratch->rotated[2].vx + motion->x.w.i);
    quad_body->vertices[3].vx = (u16)(scratch->rotated[3].vx + motion->x.w.i);
    quad_body->vertices[0].vy = (u16)(scratch->rotated[0].vy + motion->y.w.i);
    quad_body->vertices[1].vy = (u16)(scratch->rotated[1].vy + motion->y.w.i);
    quad_body->vertices[2].vy = (u16)(scratch->rotated[2].vy + motion->y.w.i);
    quad_body->vertices[3].vy = (u16)(scratch->rotated[3].vy + motion->y.w.i);
    quad_body->vertices[0].vz = (u16)(scratch->rotated[0].vz + motion->z.w.i);
    quad_body->vertices[1].vz = (u16)(scratch->rotated[1].vz + motion->z.w.i);
    quad_body->vertices[2].vz = (u16)(scratch->rotated[2].vz + motion->z.w.i);
    quad_body->vertices[3].vz = (u16)(scratch->rotated[3].vz + motion->z.w.i);
    if (quad_body->fade_phase == 0) {
        fade_in_red = effect->color.c.r;
        effect->color.c.r = (u8)(fade_in_red + ((s32)(0xC0 - fade_in_red) / (s16)quad_body->ticks_left));
        fade_in_green = effect->color.c.g;
        remaining_count = quad_body->ticks_left;
        fade_in_blue = effect->color.c.b;
        effect->color.c.g = (u8)(fade_in_green + ((s32)(0xC0 - fade_in_green) / remaining_count));
        blue_step = (s32)(0xC0 - fade_in_blue) / (s16)quad_body->ticks_left;
        effect->color.c.b = (u8)(fade_in_blue + blue_step);
        fade_in_ticks = (u16)quad_body->ticks_left - 1;
        quad_body->ticks_left = fade_in_ticks;
        if ((fade_in_ticks << 0x10) <= 0) {
            motion->velocity_x.v = (s32)(((rand() & 0x1F) - 0x10) << 0x10);
            motion->velocity_y.v = (s32)(((rand() & 0x1F) - 0x10) << 0x10);
            motion->velocity_z.v = (s32)(((rand() & 0x3F) - 0x20) << 0x10);
            effect->angle_x = (u16)((rand() & 0x3FF) - 0x200);
            effect->angle_y = (u16)((rand() & 0x3FF) - 0x200);
            quad_body->ticks_left = 0x10;
            quad_body->fade_phase = quad_body->fade_phase + 1;
            return;
        }
    } else {
        fade_out_red = effect->color.c.r;
        effect->color.c.r = (u8)(fade_out_red - ((s32)fade_out_red / (s16)quad_body->ticks_left));
        fade_out_green = effect->color.c.g;
        effect->color.c.g = (u8)(fade_out_green - ((s32)fade_out_green / (s16)quad_body->ticks_left));
        fade_out_blue = effect->color.c.b;
        effect->color.c.b = (u8)(fade_out_blue - ((s32)fade_out_blue / (s16)quad_body->ticks_left));
        fade_out_ticks = (u16)quad_body->ticks_left - 1;
        quad_body->ticks_left = fade_out_ticks;
        if ((fade_out_ticks << 0x10) <= 0) {
            remaining_count = brightening_effect_update_count;
            if (remaining_count != 0) {
                effect_count = brightening_effect_update_count - 1;
                brightening_effect_update_count = effect_count;
                if ((s16)effect_count == 1) {
                    brightening_effect_update_count = 0U;
                }
            }
            NODE_HEADER(quad)->flags |= 0x8000;
            object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        }
    }
}


/* Project a textured quad and queue it with semitransparency when its depth is in range. */
s32 project_and_queue_semitransparent_quad(Quad *quad, ObjectPosition *unused, SpriteFrameState *sprite)
{
    PackedShadedQuadScratch *scratch;
    TerrainQuadPacket *packet;
    SpritePartTexture *texture;
    TerrainQuadPacket *draw_packet;
    ObjectNodeHeader *link;
    u32 depth;
    GpuContext **slot;
    u32 xy3;
    u16 z0;
    u16 z;
    u16 z3;

    slot = &g_game_work.draw_buffer;
    packet = (*slot)->packetCursor;
    scratch = PACKED_SHADED_QUAD_SCRATCH;
    scratch->ordering_table = &(*slot)->orderTag[GPU_ORDER_DEPTH_BASE];
    for (;;) {
        scratch->vertices[0].xy = quad->v[0].xy;
        scratch->vertices[1].xy = quad->v[1].xy;
        scratch->vertices[2].xy = quad->v[2].xy;
        z0 = quad->v[0].z;
        texture = sprite->source;
        xy3 = quad->v[3].xy;
        scratch->vertices[0].z = z0;
        z = quad->v[1].z;
        scratch->vertices[1].z = z;
        z = quad->v[2].z;
        scratch->vertices[3].xy = xy3;
        scratch->vertices[2].z = z;
        z3 = quad->v[3].z;
        scratch->vertices[3].z = z3;
        depth = RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                              &packet->xy0.word, &packet->xy1.word, &packet->xy2.word, &packet->xy3.word,
                              &scratch->depth_cue, &scratch->gte_flag) - 8;
        scratch->ot_index = depth;
        if (depth < 480) {
            packet->uv0.b.texel_u = packet->uv2.b.texel_u = texture->u0;
            packet->uv1.b.texel_u = packet->uv3.b.texel_u = texture->u0 + texture->width;
            packet->uv0.b.texel_v = packet->uv1.b.texel_v = texture->v0;
            packet->uv2.b.texel_v = packet->uv3.b.texel_v = texture->v0 + texture->height;
            packet->uv1.h.attr = texture->tpage;
            packet->color.word = sprite->color.word;
            SetPolyFT4(packet);
            draw_packet = packet;
            packet->color.c.code |= 2;
            packet++;
            AddPrim(scratch->ordering_table + scratch->ot_index, draw_packet);
        }
        link = NODE_HEADER(quad)->chain_next;
        if (link == 0) {
            break;
        }
        quad = NODE_BODY(link);
        sprite = link->sprite;
    }
    (*slot)->packetCursor = packet;
    return 0;
}

   /* Creates a terrain tile quad using grid heights and the supplied origin. */
void create_terrain_tile_quad(s16 tile_x, s32 tile_y, ObjectPosition *origin) {
    s16 left_x;
    s16 right_x;
    s16 top_y;
    s16 bottom_y;
    s32 row;
    s32 bottom_heights_addr;
    s16 *bottom_heights;
    s32 y_offset;
    s32 column;
    s32 x_offset;
    s32 x_or_height;
    s32 y_or_color;
    s32 height;
    s32 height_tr;
    s32 height_bl;
    s32 height_br;
    s32 origin_height;
    s16 saved_row;
    s8 *height_row;
    ObjectPosition *output;
    TerrainTileQuadBody *quad;
    s16 *top_heights;
    s16 *top_row;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0x202);
    saved_row = tile_y;
    if (object != NULL) {
        s32 local_x_or_height;
        s32 local_height;
        s32 local_y;
        object->update_callback = update_rotating_fading_tile_quad;
        register_node(object, project_and_queue_semitransparent_quad);
        column = (s16) tile_x;
        x_offset = (column - 3);
        x_offset <<= 6;
        row = (u32) tile_y << 16;
        row >>= 16;
        height_row = ((s8 *)terrain_effect_height_grid);
        tile_y = row;
        tile_y <<= 4;
        top_heights = (s16 *)(tile_y + (unsigned long)height_row);
        top_row = top_heights;
        bottom_heights_addr = column << 1;
        top_heights = (s16 *)(bottom_heights_addr + (unsigned long)top_row);
        height_row += 0x10;
        height_row = (s8 *)(tile_y + (unsigned long)height_row);
        bottom_heights_addr += (s32)height_row;
        bottom_heights = (s16 *)bottom_heights_addr;
        y_offset = (row - 3) << 6;
        output = object->position;
        local_x_or_height = origin->x.w.i;
        local_y = origin->y.w.i;
        local_height = top_heights[0];
        height_tr = (u16)top_heights[1];
        height_tr = (u32)height_tr << 16;
        height_tr >>= 16;
        height_bl = (u16)bottom_heights[0];
        height_bl = (u32)height_bl << 16;
        height_bl >>= 16;
        height_br = (u16)bottom_heights[1];
        height_br = (u32)height_br << 16;
        height_br >>= 16;
        origin_height = origin->z.w.i;
        origin_height = (u32)origin_height << 16;
        origin_height >>= 16;
        local_x_or_height += x_offset;
        local_x_or_height <<= 16;
        local_x_or_height = (u32)local_x_or_height >> 16;
        local_y += y_offset;
        local_y <<= 16;
        local_y = (u32)local_y >> 16;
        local_height += height_tr;
        local_height += height_bl;
        local_height += height_br;
        local_height >>= 2;
        local_height += origin_height;
        output->z.w.i = local_height;
        output->x.w.i = local_x_or_height;
        output = (s16 *)output + 3;
        output->x.w.frac = local_y;
        sprite = object->sprite;
        quad = NODE_BODY(object);
        sprite->scale_y = 0x800;
        sprite->scale_x = 0x800;
        sprite->flags = 0xC;
        left_x = (origin->x.w.i + x_offset) - 0x20;
        quad->vertices[2].vx = left_x;
        quad->vertices[0].vx = left_x;
        right_x = (origin->x.w.i + ((column - 2) << 6)) - 0x20;
        quad->vertices[3].vx = right_x;
        quad->vertices[1].vx = right_x;
        top_y = (origin->y.w.i + y_offset) - 0x20;
        quad->vertices[1].vy = top_y;
        quad->vertices[0].vy = top_y;
        row -= 2;
        row <<= 2;
        row <<= 2;
        row <<= 2;
        bottom_y = (origin->y.w.i + row) - 0x20;
        quad->vertices[3].vy = bottom_y;
        quad->vertices[2].vy = bottom_y;
        quad->vertices[0].vz = (s16) (origin->z.w.i + (u16) top_heights[0]);
        quad->vertices[1].vz = (s16) (origin->z.w.i + (u16) top_heights[1]);
        tile_y -= 0x80;
        quad->vertices[2].vz = (s16) (origin->z.w.i + (u16)bottom_heights[0]);
        height = (u16)origin->z.w.i;
        x_or_height = (u16)bottom_heights[1];
        height += x_or_height;
        quad->vertices[3].vz = height;
        y_or_color = 0xF8F82CC0;
        height = 0x13D;
        /* The flags, code and both texture offsets are copied as one word. */
        *(u32 *)&quad->part = y_or_color;
        quad->part.tpage = height;
        height = column * 0x10;
        quad->part.data.texture.u0 = (s8) height;
        height = 6;
        quad->part.data.texture.v0 = (s8) tile_y;
        if (column == height) {
            height = 0xF;
        } else {
            height = 0x10;
        }
        height_bl = (s8)height;
        quad->part.data.texture.width = height_bl;
        height = saved_row;
        x_or_height = 6;
        if (height == x_or_height) {
            height = 0xF;
        } else {
            height = 0x10;
        }
        height_tr = height;
        height_tr = (u32)height_tr << 24;
        height_tr >>= 24;
        quad->part.data.texture.height = height_tr;
        sprite->source = &quad->part;
        quad->ticks_left = 8;
        brightening_effect_update_count++;
    }
}
#include "shared/entity_objects.h"

#include "dungeon/player/actor_sprite_sources.h"

/* Moves a point
 * toward the actor's
 * sprite offset,
 * flashes and fades
 * it, then may
 * create a tile
 * grid ahead.
 * The opening state
 * falls through into
 * the movement step,
 * and the
 * fade exits share
 * the state update. */
void interpolate_target_and_finish_transition(State *state, Target *target, SpriteFrameState *color)
{
    SVECTOR position_offset;
    SVECTOR position;
    s32 distance;
    s32 current_coord;
    s16 smoothed_coord;
    u16 phase_value;
    u16 const_reg;

    terrain_effect_update_count++;

    switch (state->state) {
    case 0:
    {
        s32 transform_offset;

        position.vx = ((u16)view_reference_entity.x.w.i);
        position.vy = ((u16)view_reference_entity.y.w.i);
        position.vz = dungeon_actor_ring_anchor->ground_height - 0x50;
        transform_offset = ((g_game_work.view.camera_rotation.parts.viewAngle + dungeon_actor_ring_anchor->facing + 0x100) >> 7) & 0x1C;
        resolve_record_orientation_or_fallback(((S_func_819615E4_3 *)((s32)transform_offset + (unsigned long)actor_direction_sprites))->unk_00, ((&reference_tile_object)),
                      &position_offset, 0);
        position.vx += position_offset.vx;
        state->x = position.vx;
        position.vy += position_offset.vy;
        state->y = position.vy;
        position.vz += position_offset.vz;
        state->z = position.vz;
        state->state++;
    }
    case 1:
    {
        s32 step_offset;

        current_coord = state->cur_x;
        distance = state->x - current_coord;
        if (distance < 0) {
            distance += 7;
        }
        step_offset = (distance >> 3) * (state->step + 1);
        target->x = (u16)target->x +
            (current_coord + step_offset - target->x) / state->timer;
    }
    {
        s32 step_offset;

        current_coord = state->cur_y;
        distance = state->y - current_coord;
        if (distance < 0) {
            distance += 7;
        }
        step_offset = (distance >> 3) * (state->step + 1);
        target->y = (u16)target->y +
            (current_coord + step_offset - target->y) / state->timer;
    }
    {
        s32 step_offset;

        current_coord = state->cur_z;
        distance = state->z - current_coord;
        step_offset = (distance / 8) * (state->step + 1);
        target->z = (u16)target->z +
            (current_coord + step_offset - target->z) / state->timer;
    }

    smoothed_coord = (u16)state->cur_x + ((target->x - state->cur_x) >> 2);
    state->cur_x = smoothed_coord;
    target->cur_x = smoothed_coord;
    smoothed_coord = (u16)state->cur_y + ((target->y - state->cur_y) >> 2);
    state->cur_y = smoothed_coord;
    target->cur_y = smoothed_coord;
    smoothed_coord = (u16)state->cur_z + ((target->z - state->cur_z) >> 2);
    state->cur_z = smoothed_coord;
    target->cur_z = smoothed_coord;

    phase_value = state->timer - 1;
    state->timer = phase_value;
    if ((s16)phase_value > 0) {
        return;
    }
    spawn_blinking_sprite_flash(state->x, state->y, state->z);
    phase_value = state->state;
    const_reg = 5;
    state->timer = const_reg;
    state->state = phase_value + 1;
    return;

    case 2:
    color->color.c.r -= color->color.c.r / state->timer;
    phase_value = state->timer - 1;
    state->timer = phase_value;
    if ((s16)phase_value > 0) {
        return;
    }
    if (state->step == 0) {
        color->color.c.r = 0;
        const_reg = 4;
        state->phase = const_reg;
        phase_value = state->state;
        state->state = phase_value + 1;
        return;
    }
    NODE_HEADER(state)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    return;

    case 3:
    {
        s32 direction;
        SpriteFrameState *table;

        table = &reference_tile_object;
        resolve_record_orientation_or_fallback(table->source, table, &position, 0);
        phase_value = state->phase - 1;
        state->phase = phase_value;
        if ((s16)phase_value > 0) {
            return;
        }
        direction = ((dungeon_actor_ring_anchor->facing >> 9) & 7);
        create_animated_tile_grid(
            (s16)(((table->tile_x +
                    (dir_step_x[direction] * 4)) << 6) + 0x20),
            (s16)(((table->tile_y +
                    (dir_step_y[direction] * 4)) << 6) + 0x20),
            dungeon_actor_ring_anchor->ground_height);
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    }
    return;
}


#include "dungeon/effect/mesh/linked_mesh_processor.h"

/* Allocates and initializes objects at the supplied position across nine slots. */
void *allocate_nine_position_objects(ObjectPosition *position)
{
    s32 slot;
    s32 *object_handler;
    s32 *control_handler;
    s32 last_slot;
    ObjectNodeHeader *object;
    s16 slot_offset;
    s16 control_value;
    u16 control_scale;
    u16 pos_x;
    u16 pos_y;
    u16 pos_z;
    SpriteFrameState *control;
    S_81961A04_3 *state;
    ObjectPosition *positions;

    slot = 0;
    object_handler = interpolate_target_and_finish_transition;
    control_handler = &bright_effect_sprite_source;
    last_slot = 8;
    do {
        object = allocate_flagged_object_node(2);
        if (object != NULL) {
            object->update_callback = object_handler;
            register_node(object, &linked_mesh_processor_address);
            positions = object->position;
            pos_x = position->x.w.i;
            state = NODE_BODY(object);
            positions->x.w.i = pos_x;
            positions->velocity_x.w.i = pos_x;
            state->unk_38 = pos_x;
            pos_y = position->y.w.i;
            positions->y.w.i = pos_y;
            positions->velocity_y.w.i = pos_y;
            state->unk_3A = pos_y;
            pos_z = position->z.w.i;
            positions->z.w.i = pos_z;
            positions->velocity_z.w.i = pos_z;
            state->unk_3C = pos_z;
            control = object->sprite;
            control->source = control_handler;
            if (slot != last_slot) {
                control->scale_y = 0x200U;
            } else {
                control->scale_y = 0x800U;
            }
            slot_offset = (last_slot - slot) * 4;
            control_value = -0x80 - slot_offset;
            control_scale = control->scale_y;
            control->color.c.r = (s8)control_value;
            control->scale_x = control_scale;
            state->unk_54 = slot;
            if (slot == last_slot) {
                state->unk_54 = 7;
            }
            state->unk_4C = last_slot;
        }
        slot += 1;
    } while (slot < 9);
    return object;
}
