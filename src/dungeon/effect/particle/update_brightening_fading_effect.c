#include "shared/sprite_part_command.h"
#include "dungeon/effect.h"
#include "modules/dungeon_ovl_197e800.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/level.h"
#include "dungeon/level/generation_cell.h"
#include "engine/graphics/lit_mesh.h"
#include "dungeon/effect/screen/menu.h"
#include "shared/scratchpad.h"
#include "dungeon/level/terrain_surface_height_g00351.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/dungeon_height_query.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"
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
#include "slus.h"
#include "slus/display_commands.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/particle/brightening_fade.h"
#include "shared/gpu_packets.h"
#include "modules/dungeon_draw_chain.h"
#include "dungeon/effect/particle/terrain_tile_quad.h"
#include "shared/entity_objects.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "sdk/rand.h"
/* Animated terrain grids, tile-region restoration, projected quads, and fading particle transitions. */

extern s32 D_80027328;

/* The module entry occupies the
 * first read-only word. The aligned switch
 * table follows, before the code. */
void (*const dungeon_197e800_entry)(SevenBySevenTileSpellBody *) = update_mt_burn_spell;

/* spell.phase of the spell on seven by seven tiles. */
enum TileGridSpellPhase {
    TILE_GRID_SPELL_BEGIN = 0, /* set up the tiles */
    TILE_GRID_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the effect that brightens */
    TILE_GRID_SPELL_DELAY = 2, /* wait 17 ticks */
    TILE_GRID_SPELL_WAIT_TILES = 3, /* wait until all tile quads have faded, then restore the map */
    TILE_GRID_SPELL_WAIT_PARTS = 4, /* wait until no tile was updated, then remove */
};

/* Advances the object's state and draws its 7-by-7 grid. */
void update_mt_burn_spell(SevenBySevenTileSpellBody *object_bytes)
{
    GameWork *palette = &g_game_work;
    ActorRecord *source;
    LitMeshFace **row;
    LitMeshFace **clear_row;
    LitMeshFace **clear_cell;
    GpuRectBuffer rect;
    s32 row_index;
    s32 col_index;
    s32 y;
    LitMeshFace *cell_face;
    s32 cell_size;
    ActorRecord *map_data;
    u8 config_byte;
    void *created_obj;
    ActorRecord *display;
    ActorRecord *source_obj;
    switch (object_bytes->spell.phase) {
    case TILE_GRID_SPELL_BEGIN:
        row_index = 0;
        brightening_effect_quad_refs = 1;
        config_byte = object_bytes->spell.variant;
        D_80027328 = 0;
        source_obj = object_bytes->spell.caster;
        bright_effect_power_bonus = config_byte;
        bright_effect_attacker_actor = object_bytes->spell.caster;
        bright_effect_source_actor = source_obj;

        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        primary_actor_record->tail.player.attack_spell_id = object_bytes->spell.spell_id;

        clear_row = terrain_effect_cell_surfaces[0];
        do {
            col_index = 6;
            clear_cell = clear_row + 6;
            while (col_index >= 0) {
                *clear_cell = 0;
                clear_cell--;
                col_index--;
            }
            row_index++;
            if (row_index >= 7) {
                break;
            }
            clear_row += 8;
        } while (1);

        brightening_effect_fade_tick = 0;
        map_data = dungeon_player_actor;
        save_tile_surfaces_and_hold_actors(
            (s16)(reference_tile_object.tile_x +
                  (dir_step_x[FACING_DIRECTION(map_data->creature.facing)] * 4)),
            (s16)(reference_tile_object.tile_y +
                  (dir_step_y[FACING_DIRECTION(map_data->creature.facing)] * 4)));
        object_bytes->spell.phase++;
                        /* fallthrough */

    case TILE_GRID_SPELL_WAIT_RELEASE:
        if ((object_bytes->spell.context[0] & ACTION_SPELL_RELEASED) != 0) {
            source = object_bytes->spell.caster;
            created_obj = create_brightening_fading_effect(NODE_HEADER(source)->position, source);
            object_bytes->brightening_effect = created_obj;
            if (created_obj != 0) {
                display = primary_actor_record;
                object_bytes->delay = 0x10;
                display->action_data.halves.high--;
                object_bytes->spell.phase++;
            }
        }
        break;

    case TILE_GRID_SPELL_DELAY:
        object_bytes->delay--;
        if (object_bytes->delay >= 0) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        object_bytes->spell.phase++;
                            /* fallthrough */

    case TILE_GRID_SPELL_WAIT_TILES:
        if (brightening_effect_quad_refs == 0) {
            restore_saved_map_tile_region();
            object_bytes->spell.phase++;
        }
        break;

    case TILE_GRID_SPELL_WAIT_PARTS:
        if (terrain_effect_update_count == 0) {
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(object_bytes);
        }
        break;
    }

    rect.rect.x = 0x340;
    rect.rect.y = 0x180;
    rect.rect.w = 0x70;
    rect.rect.h = 0x70;
    draw_textured_ellipse(&brightening_effect_ellipse_data, &rect, 0, 2);

    for (row_index = 0, cell_size = 0x10, row = terrain_effect_cell_surfaces[0], y = 0x180;
         row_index < 7; row_index++) {
        for (col_index = 0; col_index < 7;) {
            rect.rect.x = 0x340 + col_index * 0x10;
            rect.rect.y = y;
            rect.rect.w = cell_size;
            rect.rect.h = cell_size;
            cell_face = row[col_index];
            draw_buffered_textured_quad_pair(&rect.rect, cell_face);
            col_index++;
        }
        row += 8;
        y += 0x10;
    }

    terrain_effect_update_count = 0;
    bright_terrain_sprite_part.u0 = (palette->frame_counter & 0x1F) + 0x80;
    bright_terrain_sprite_part.v0 = palette->frame_counter & 0x1F;
}

   /* Updates the effect position, brightens and fades its primitive, and marks completion. */
void update_brightening_fading_effect(BrighteningFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 phase;
    u16 phase_value;
    ObjectPosition *base_position;
    SpriteFrameState *source_state;

    terrain_effect_update_count++;
    phase = effect->phase;
    phase_value = effect->phase;

    if (phase == 0) {
        source_state = effect->source_node->sprite;
        if (effect->initialized == 0) {
            if (get_sprite_attachment_offset(source_state->source, source_state,
                              &effect->attachment, 0) != 0) {
                effect->initialized = 1;
            } else if (source_state->flags & SPRITE_OFFSCREEN) {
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
            base_position->z.w.i + effect->attachment.vz;
        if (create_flash_trail_sprites(position) != 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase++;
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
            NODE_MARK_REMOVE(effect);
        }
    }
}





/* Creates an object, initializes its parts, and loads its graphics. */
void *create_brightening_fading_effect(ObjectPosition *origin, ActorRecord *source_body)
{
    GpuRectBuffer rect;
    ObjectNodeHeader *obj;
    ObjectPosition *motion;
    SpriteFrameState *sprite;
    BrighteningFadeBody *effect;
    void *handle;

    obj = allocate_flagged_object_node(NODE_SPRITE);
    if (obj != NULL) {
        rect.words[0] = RECT_WORD(0x340, 0x100);
        rect.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(&shared_effect_ellipse_parameters, &rect, 1, 0);
        rect.words[0] = RECT_WORD(0x360, 0x100);
        rect.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(&brightening_effect_ellipse_parameters, &rect, 1, 0);
        motion = obj->position;
        obj->update_callback = update_brightening_fading_effect;
        motion->x.w.i = origin->x.w.i;
        motion->y.w.i = origin->y.w.i;
        motion->z.w.i = origin->z.w.i;
        sprite = obj->sprite;
        sprite->source = &bright_effect_sprite_source;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
        effect = NODE_BODY(obj);
        effect->source_node = NODE_HEADER(source_body);
    }
    handle = NULL;
    if (obj != NULL) {
        handle = NODE_BODY(obj);
    }
    return handle;
}

/* Interpolates height with jitter until the phase ends, then advances position by velocity. */
void update_shaking_tile_mesh(SettlingTileMeshBody *body, ObjectPosition *motion)
{
    s32 phase_or_height;
    s16 ticks_left;
    u16 counter;

    counter = terrain_effect_update_count;
    phase_or_height = body->phase;
    terrain_effect_update_count = counter + 1;
    if (phase_or_height == 0) {
        ticks_left = body->ticks_left;
        if (ticks_left > 0) {
            s32 fragment_height;
            fragment_height = body->height;
            body->height +=
                (body->starting_height + body->height_offset - fragment_height) / ticks_left;
            motion->z.w.i =
                (body->height + (rand() & 3)) - 2;
        }
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            body->ticks_left = 0x20;
            body->phase++;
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
    obj = allocate_flagged_object_node(NODE_SPRITE);
    if (obj != NULL) {
        mesh = (LitMeshSprite *)obj->sprite;
        cell_x = world_x / TILE_SIZE;
        cell_y = world_y / TILE_SIZE;
        cells = map->cells;
        cell = cells[cell_x + (cell_y << map->shiftX)].kind;
        mesh->mesh_index = cell;
        if (cell == 0) {
            s32 global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            obj->flags |=
                NODE_REMOVE;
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
        mesh->scale[0] = mesh->scale[1] = mesh->scale[2] = ONE;
        mesh->tpage_abr = BLEND_ADD;
        mesh->color.word = COLOR_NEUTRAL;
        mesh->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        coord->ticks_left = 0xC;
        coord->height_offset = coord_60;
        coord->starting_height = world_z;
    }
    return obj;
}

/* Animate nearby tile heights and fade the color, then finalize the dungeon transition. */
void animate_tile_heights_and_attack_actors(TileGridBody *body, ObjectPosition *origin) {
    DungeonParameters *ellipse;
    s32 grid_x;
    s32 grid_y;
    s32 tile_x;
    s32 tile_y;
    s32 scratch;
    s32 offset_y;
    s32 random_value;
    ActorRecord *tile;

    terrain_effect_update_count++;
    if (body->phase == 0) {
        if (!(body->ticks_left & 3)) {
            start_camera_shake(8, 16);
        }
        ellipse = &brightening_effect_ellipse_data;
        ellipse->center_color.c.r += (0xF0 - ellipse->center_color.c.r) / (s16)body->ticks_left;
        ellipse->center_color.c.g += (0x40 - ellipse->center_color.c.g) / (s16)body->ticks_left;
        ellipse->center_color.c.b += (0x20 - ellipse->center_color.c.b) / (s16)body->ticks_left;

        for (grid_y = 1; grid_y < 7; grid_y++) {
            scratch = ((u16)origin->y.w.i >> TILE_SHIFT) - 3;
            tile_y = scratch + grid_y;
            for (grid_x = 1; grid_x < 7; grid_x++) {
                scratch = ((u16)origin->x.w.i >> TILE_SHIFT) - 3;
                tile_x = scratch + grid_x;
                random_value = rand() & 7;
                terrain_effect_height_grid[grid_y][grid_x] += (s8)terrain_effect_height_steps[grid_y][grid_x] - random_value;
                tile = find_eligible_entry_at_coordinates(dungeon_player_actor, tile_x & 0xFFFF, tile_y & 0xFFFF);
                if (tile != 0 && tile != bright_effect_source_actor) {
                    NODE_HEADER(tile)->position->z.w.i =
                        terrain_effect_height_grid[grid_y][grid_x] + origin->z.w.i;
                }
                if (!(rand() & 7)) {
                    spawn_ballistic_tile_fragment_particle(tile_x << TILE_SHIFT, tile_origin(tile_y),
                                  terrain_effect_height_grid[grid_y][grid_x], grid_x,
                                  grid_y);
                }
            }
        }

        body->ticks_left--;
        if ((s16)body->ticks_left <= 0) {
            for (grid_y = 0; grid_y < 7; grid_y++) {
                for (grid_x = 0; grid_x < 7; grid_x++) {
                    scratch = grid_x - 3;
                    tile = find_eligible_entry_at_coordinates(dungeon_player_actor,
                                         (((u16)origin->x.w.i >> TILE_SHIFT) + scratch) & 0xFFFF,
                                         (((u16)origin->y.w.i >> TILE_SHIFT) + (offset_y = grid_y - 3)) & 0xFFFF);
                    if (tile != 0 && tile != bright_effect_source_actor) {
                        apply_attack_power_and_element_effects(
                            tile, 16, bright_effect_power_bonus, 9,
                            calculate_planar_heading(grid_x, grid_y, 3, 3),
                            bright_effect_attacker_actor, 2);
                        tile->creature.property_flags &= ~ACTOR_MOTION_HELD;
                    }
                    create_terrain_tile_quad(grid_x, grid_y, origin);
                }
            }
            body->ticks_left = 8;
            body->phase++;
            return;
        }
    } else {
        body->ticks_left--;
        if ((s16)body->ticks_left <= 0) {
            NODE_MARK_REMOVE(body);
        }
    }
}

/* Project a textured object quad onto the height grid and add it to the ordering table. */
void project_height_grid_object_quad(SpritePartTexture *tile_command, ObjectPosition *origin, SpriteFrameState *sprite, s16 tile_x, s16 tile_y)
{
    GpuContext **render_state = &g_game_work.draw_buffer;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    TerrainQuadPacket *packet;
    SpritePartTexture *texture;
    s16 left;
    s16 top;
    s32 visible_0;
    s32 visible_1;
    s32 visible_2;
    s32 visible_3;
    s32 visible_01;
    s32 visible_012;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->matrix_D0.t[0] = origin->x.w.i + ((tile_x - 3) << 6);
    scratch->matrix_D0.t[1] = origin->y.w.i + ((tile_y - 3) << 6);
    scratch->matrix_D0.t[2] = origin->z.w.i;

    scratch->vertices[0].vz = terrain_effect_height_grid[tile_x][tile_y] / 2;
    scratch->vertices[1].vz = terrain_effect_height_grid[tile_x + 1][tile_y] / 2;
    scratch->vertices[2].vz = terrain_effect_height_grid[tile_x][tile_y + 1] / 2;
    scratch->vertices[3].vz = terrain_effect_height_grid[tile_x + 1][tile_y + 1] / 2;

    packet = g_game_work.draw_buffer->packetCursor;
    PushMatrix();

    scratch->input.vx = sprite->scale_x * 2;
    scratch->input.vy = sprite->scale_y * 2;
    scratch->input.vz = 0x2000;
    scratch->angles.vx = scratch->angles.vz = scratch->angles.vy = 0;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    ReadRotMatrix(&scratch->view_matrix);
    CompMatrix(&scratch->view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    ScaleMatrix(&scratch->matrix_50, &scratch->input);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);

    texture = sprite->source;
    scratch->vertices[0].vx = scratch->vertices[2].vx = left = texture->offset_x;
    scratch->vertices[1].vx = scratch->vertices[3].vx = left + texture->width;
    scratch->vertices[0].vy = scratch->vertices[1].vy = top = texture->offset_y;
    scratch->vertices[2].vy = scratch->vertices[3].vy = top + texture->height;

    scratch->sort_depth = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                          &scratch->vertices[2], &scratch->vertices[3],
                          &packet->xy0.word, &packet->xy1.word,
                          &packet->xy2.word, &packet->xy3.word,
                          &scratch->depth_cue, &scratch->gte_flag);

    if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
        visible_0 = 0;
        if ((u16)(packet->xy0.parts.x + 0x20) < 0x181) {
            visible_0 = (u16)(packet->xy0.parts.y + 0x20) < 0x121;
        }
        visible_1 = 0;
        if ((u16)(packet->xy1.parts.x + 0x20) < 0x181) {
            visible_1 = (u16)(packet->xy1.parts.y + 0x20) < 0x121;
        }
        visible_01 = visible_0 | visible_1;
        visible_2 = 0;
        if ((u16)(packet->xy2.parts.x + 0x20) < 0x181) {
            visible_2 = (u16)(packet->xy2.parts.y + 0x20) < 0x121;
        }
        visible_012 = visible_01 | visible_2;
        visible_3 = 0;
        if ((u16)(packet->xy3.parts.x + 0x20) < 0x181) {
            visible_3 = (u16)(packet->xy3.parts.y + 0x20) < 0x121;
        }

        if ((visible_012 | visible_3) != 0) {
            scratch->uv_u_start = texture->u0;
            scratch->uv_u_extent = texture->width;
            scratch->uv_v_start = texture->v0;
            scratch->uv_v_extent = texture->height;

            packet->uv0.halves.attr = sprite->clut + texture->clut;
            if (sprite->tpage_abr != 0) {
                packet->uv1.halves.attr = sprite->tpage_abr + (texture->tpage & (0xFFFF & ~BLEND_MASK));
            } else {
                packet->uv1.halves.attr = texture->tpage;
            }

            if (scratch->uv_u_start + scratch->uv_u_extent >= 0x100) {
                scratch->uv_u_extent--;
            }
            if (scratch->uv_v_start + scratch->uv_v_extent >= 0x100) {
                scratch->uv_v_extent--;
            }
            scratch->uv_u_extent += scratch->uv_u_start;
            scratch->uv_v_extent += scratch->uv_v_start;
            scratch->uv_v_start <<= 8;
            scratch->uv_v_extent <<= 8;
            packet->uv0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
            packet->uv1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
            packet->uv2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
            packet->uv3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;

            if (scratch->matrix_50.m[0][0] >= 0x1800) {
                packet->uv1.bytes.u = packet->uv3.bytes.u--;
            }
            if (scratch->matrix_50.m[1][1] >= 0x1800) {
                packet->uv2.bytes.v = packet->uv3.bytes.v--;
            }
            if ((s16)packet->xy0.parts.x > (s16)packet->xy3.parts.x) {
                packet->uv1.bytes.u--;
                packet->uv3.bytes.u--;
            }
            if ((s16)packet->xy0.parts.y > (s16)packet->xy3.parts.y) {
                packet->uv2.bytes.v--;
                packet->uv3.bytes.v--;
            }

            packet->color.word = sprite->color.word;
            packet->tag.len = GPU_POLY_FT4_LENGTH;
            packet->color.c.code = GPU_POLY_FT4;
            if (sprite->flags & SPRITE_SEMI_TRANS) {
                packet->color.c.code = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
            }

            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);
            packet++;
        }
    }

    PopMatrix();
    (*render_state)->packetCursor = packet;
}

/* Sets tile bounds and dispatches tiles for a seven-by-seven grid. */
s32 draw_seven_by_seven_tile_grid(TileGridBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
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
        row_arg = (s16)row;
        for (column = 0; column < 7; column++) {
            body->part.u0 = column * 0x10;
            body->part.v0 = tile_y;
            if (column == last_tile) {
                body->part.width = edge_size;
            } else {
                body->part.width = tile_size;
            }
            if (row == last_tile) {
                body->part.height = edge_size;
            } else {
                body->part.height = tile_size;
            }
            project_height_grid_object_quad(&body->part, position, sprite, column, row_arg);
        }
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
    s16 *row;
    void *init_object;
    void (*callback)();
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    TileGridBody *body;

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
    object = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        init_object = object;

        callback = animate_tile_heights_and_attack_actors;

        object->update_callback = callback;
        register_node(init_object, draw_seven_by_seven_tile_grid);
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        render_state = object->sprite;
        render_state->scale_x = render_state->scale_y = ONE * 2;
        render_state->color.word = COLOR_NEUTRAL;
        body = NODE_BODY(object);
        render_state->tpage_abr = BLEND_ADD;
        *(u32 *)&body->part = TILE_PART_HEAD;
        body->part.tpage = 0x13D;
        render_state->source = &body->part;
        body->ticks_left = 0x10;
    }
}

/* Advance motion, fade the effect, and flag expiry when its timer runs out. */
void advance_ballistic_fading_effect(BallisticTileFragmentBody *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u8 brightness;

    terrain_effect_update_count++;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += WORLD_UNITS(4);

    sprite->angle_x += sprite->offset_x;
    sprite->angle_y += sprite->offset_y;

    brightness = sprite->color.c.r;
    brightness = brightness - brightness / body->ticks_left;
    sprite->color.c.b = sprite->color.c.g = sprite->color.c.r = brightness;

    body->ticks_left--;
    if (body->ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

   /* Transform a textured quad and add it to the ordering table if visible. */
void draw_depth_biased_textured_quad(s32 unused, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    MATRIX view_matrix;
    PackedShadedQuadScratch *scratch = PACKED_SHADED_QUAD_SCRATCH;
    GpuContext **render_context = &g_game_work.draw_buffer;
    s32 corner0_visible;
    s32 corner1_visible;
    s32 corner2_visible;
    s32 corner3_visible;
    s32 first_two_visible;
    s32 first_three_visible;
    u32 depth;
    TerrainQuadPacket *packet;
    SpritePartTexture *texture;

    scratch->ordering_table = &(*render_context)->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->object_matrix.t[0] = position->x.w.i;
    scratch->object_matrix.t[1] = position->y.w.i;
    scratch->object_matrix.t[2] = position->z.w.i;
    packet = (*render_context)->packetCursor;
    texture = sprite->source;
    PushMatrix();

    scratch->scale.vx = sprite->scale_x * 2;
    scratch->scale.vy = sprite->scale_y * 2;
    scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->object_matrix);
    ReadRotMatrix(&view_matrix);
    CompMatrix(&view_matrix, &scratch->object_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    scratch->vertices[1].packed.xy = 0x20;
    scratch->vertices[2].packed.xy = scratch->vertices[3].packed.xy = 0x200000;
    scratch->vertices[0].packed.xy = 0;
    scratch->vertices[3].packed.z = 0;
    scratch->vertices[2].packed.z = 0;
    scratch->vertices[1].packed.z = 0;
    scratch->vertices[0].packed.z = 0;
    depth = RotAverage4(&scratch->vertices[0].vector, &scratch->vertices[1].vector,
                          &scratch->vertices[2].vector, &scratch->vertices[3].vector,
                          &packet->xy0.word, &packet->xy1.word,
                          &packet->xy2.word, &packet->xy3.word,
                          &scratch->depth_cue, &scratch->gte_flag) - depth_bias;
    scratch->ot_index = depth;

    if (depth < GPU_ORDER_DEPTH_COUNT) {
        corner0_visible = 0;
        if ((u16)(packet->xy0.parts.x + 0x20) < 0x181) {
            corner0_visible = (u16)(packet->xy0.parts.y + 0x20) < 0x121;
        }
        corner1_visible = 0;
        if ((u16)(packet->xy1.parts.x + 0x20) < 0x181) {
            corner1_visible = (u16)(packet->xy1.parts.y + 0x20) < 0x121;
        }
        corner2_visible = 0;
        first_two_visible = corner0_visible | corner1_visible;
        if ((u16)(packet->xy2.parts.x + 0x20) < 0x181) {
            corner2_visible = (u16)(packet->xy2.parts.y + 0x20) < 0x121;
        }
        corner3_visible = 0;
        first_three_visible = first_two_visible | corner2_visible;
        if ((u16)(packet->xy3.parts.x + 0x20) < 0x181) {
            corner3_visible = (u16)(packet->xy3.parts.y + 0x20) < 0x121;
        }

        if ((first_three_visible | corner3_visible) != 0) {
            packet->uv0.bytes.u = packet->uv2.bytes.u = texture->u0;
            packet->uv1.bytes.u = packet->uv3.bytes.u = texture->u0 + texture->width;
            packet->uv0.bytes.v = packet->uv1.bytes.v = texture->v0;
            packet->uv2.bytes.v = packet->uv3.bytes.v = texture->v0 + texture->height;
            packet->uv1.halves.attr = texture->tpage;
            /* The color and command are written together before setting the packet type. */
            packet->color.word = sprite->color.word;
            packet->tag.len = GPU_POLY_FT4_LENGTH;
            packet->color.c.code = GPU_POLY_FT4;
            if (sprite->flags & SPRITE_SEMI_TRANS) {
                packet->color.c.code = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
            }
            addPrim(&scratch->ordering_table[scratch->ot_index], packet);
            packet++;
        }
    }
    PopMatrix();
    (*render_context)->packetCursor = packet;
}

/* Draw each payload in the linked object chain: the payload follows its node
 * header, and the header's link leads to the next object's header.
 */
s32 draw_chained_tile_fragments(BallisticTileFragmentBody *payload, ObjectPosition *position, SpriteFrameState *sprite)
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


struct ObjectNodeHeader;

/* Spawn a textured particle with randomized motion at the given position. */
void spawn_ballistic_tile_fragment_particle(s16 x, s16 y, s16 z, s16 tile_col, s16 tile_row) {
    s32 random_angle;
    ObjectPosition *position;
    BallisticTileFragmentBody *primitive;
    SpriteFrameState *render;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = advance_ballistic_fading_effect;
        register_node(object, draw_chained_tile_fragments);
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        position->velocity_x.w.i = (rand() & 0xF) - 8;
        position->velocity_y.w.i = (rand() & 0xF) - 8;
        position->velocity_z.w.i = -0x10 - (rand() & 0xF);
        render = object->sprite;
        render->scale_x = render->scale_y = ONE / 4;
        random_angle = rand();
        render->offset_x = rcos(random_angle);
        render->offset_y = rsin(random_angle);
        render->tpage_abr = BLEND_ADD;
        primitive = NODE_BODY(object);
        render->color.word = COLOR_NEUTRAL;
        render->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        *(u32 *)&primitive->part = TILE_PART_HEAD;
        primitive->part.tpage = 0x13D;
        primitive->part.u0 = tile_col * 0x10;
        primitive->part.v0 = ((tile_row << 0x10) >> 0xC) - 0x80;
        primitive->part.width = tile_col == 7 ? 0xF : 0x10;
        primitive->part.height = tile_row == 7 ? 0xF : 0x10;
        primitive->ticks_left = (rand() & 0x1F) + 0x20;
        render->source = &primitive->part;
    }
}


/* Sample a 7 by 7 area around the given tile and flag the tiles found there. */
void save_tile_surfaces_and_hold_actors(s32 input_x, s32 center_y) {
    u16 center_x = input_x;
    s16 tile_x;
    s16 tile_y;
    u16 *sample_row;
    u32 col;
    u32 row;
    ActorRecord *tile;
    LitMeshFace *surface;

    tile_y = center_y - 3;
    row = 0;
    sample_row = bright_effect_height_samples;
    bright_effect_center_column[0] = center_x;
    bright_effect_center_row[0] = center_y;
    while (row < 7) {
        tile_x = center_x - 3;
        for (col = 0; col < 7; col++, tile_x++) {
            MapGrid *map = &g_game_work.map;

            sample_row[col] = -get_tile_base_height_at_coordinates(tile_origin(tile_x), tile_origin(tile_y));
            tile = find_eligible_entry_at_coordinates(dungeon_player_actor, (u16)tile_x, (u16)tile_y);
            if (tile != NULL && tile != bright_effect_source_actor) {
                tile->creature.property_flags |= ACTOR_MOTION_HELD;
            }
            if (tile_x < 0 || tile_x >= (1 << map->shiftX) || tile_y < 0 ||
                tile_y >= (1 << map->shiftY)) {
                surface = NULL;
            } else {
                surface = select_containing_cell_surface(tile_center(tile_x) & 0xFFFF, (tile_center(tile_y)) & 0xFFFF, -0x400);
            }
            terrain_effect_cell_surfaces[row][col] = surface;
        }
        sample_row += 8;
        row++;
        tile_y++;
    }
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
        DungeonGenerationCell *cells;
        s16 column;
        s32 row_index;

        column = first_column;
        columns_copied = 0;
        row_index = row;
        source_tile = source_row;
        do {
            tile_value = *source_tile++;
            columns_copied++;
            cells = map->cells;
            cells[column + (row_index << map->shiftX)].height = tile_value;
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
LitMeshFace *select_containing_cell_surface(s32 world_x, s32 world_y, s16 min_height) {
    TerrainQueryScratch *scratch;
    LitMeshFace *polygon;
    MapVertex *vertices;
    SVECTOR *planes;
    LitMeshFace *best_polygon;
    DungeonGenerationCell *cells;
    MapGrid *map_data;
    s16 cell_index;
    s32 height;
    u16 cell_x;
    u16 cell_y;

    scratch = (TerrainQueryScratch *)0x1F800000;
    scratch->query.best_height = 0x400;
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
    best_polygon = 0;
    if (cells[cell_index].kind != 0) {
        scratch->query.face_offset = -cells[cell_index].height;
        best_polygon = map_data->cell_faces[cells[cell_index].kind];
        polygon = best_polygon;
        if (planes[best_polygon->normal_uv2.halves.normal_index].vz < -0x7FF) {
            do {
                if ((polygon->uv3_flags.parts.flags & 1) == 0) {
                    cell_x = scratch->query.query_x;
                    cell_y = scratch->query.query_y;

                    scratch->p0.word = vertices[polygon->vertex_indices[0]].xy.word;
                    scratch->p0.half.x -= cell_x;
                    scratch->p0.half.y -= cell_y;

                    scratch->p1.word = vertices[polygon->vertex_indices[1]].xy.word;
                    scratch->p1.half.x -= cell_x;
                    scratch->p1.half.y -= cell_y;

                    scratch->p2.word = vertices[polygon->vertex_indices[3]].xy.word;
                    scratch->p2.half.x -= cell_x;
                    scratch->p2.half.y -= cell_y;

                    scratch->p3.word = vertices[polygon->vertex_indices[2]].xy.word;
                    scratch->p3.half.x -= cell_x;
                    scratch->p3.half.y -= cell_y;

                    if (is_point_in_quad(scratch) != 0) {
                        height = (planes[polygon->normal_uv2.halves.normal_index].vx *
                                      (vertices[polygon->vertex_indices[0]].xy.parts.x - (s16)scratch->query.query_x) +
                                  planes[polygon->normal_uv2.halves.normal_index].vy *
                                      (vertices[polygon->vertex_indices[0]].xy.parts.y - scratch->query.query_y) +
                                  planes[polygon->normal_uv2.halves.normal_index].vz * vertices[polygon->vertex_indices[0]].z) /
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

                if ((polygon->uv3_flags.parts.group_counts & 0xF) == 1) {
                    if (polygon->uv3_flags.parts.flags < 0) {
                        break;
                    }
                    if ((polygon->uv3_flags.parts.group_counts & 0xF0) != 0) {
                        polygon += (polygon->uv3_flags.parts.group_counts >> 4) + 1;
                        continue;
                    }
                }
                polygon++;
            } while (planes[polygon->normal_uv2.halves.normal_index].vz < -0x7FF);
        }
    }

    return best_polygon;
}

/* Renders data with the active buffer offset between ordering-table commands. */
void draw_buffered_textured_quad_pair(RECT *cell_rect, LitMeshFace *face)
{
    u8 *start_packet;
    u8 *end_packet;
    s16 buffer_shift;
    u32 *ordering_table;
    s32 mode_offset;
    s32 base_offset;
    GpuContext **draw_contexts;
    GpuContext *draw_context;
    GpuContext *end_context;

    draw_context = g_game_work.draw_buffer;
    draw_contexts = &g_game_work.draw_buffer;
    buffer_shift = draw_context != upper_draw_context;
    ordering_table = &draw_context->orderTag[528];
    start_packet = draw_context->packetCursor; draw_context->packetCursor += 0xC;
    SetDrawArea(start_packet, &g_game_work.draw_buffer->draw.clip);
    {
        AddPrim(ordering_table, start_packet);
    }

    if (face != NULL) {
        s32 needs_shift;

        needs_shift = buffer_shift;
        mode_offset = 0;
        if (needs_shift != 0) {
            mode_offset = -0xE0;
        }
        build_shaded_textured_quad(mode_offset, cell_rect, face, ordering_table);
    }

    {
        s32 needs_shift;

        needs_shift = buffer_shift;
        base_offset = 0;
        if (needs_shift != 0) {
            base_offset = -0xE0;
        }
    }
    build_shaded_textured_quad(base_offset, cell_rect, NULL, ordering_table);

    end_context = *draw_contexts;
    end_packet = end_context->packetCursor; end_context->packetCursor += 0xC;
    SetDrawArea(end_packet, cell_rect);
    AddPrim(ordering_table, end_packet);
}

/* The draw workspace and ordering-table base are reused
 * across packet setup. The output buffer is
 * selected from the comparison with the current context. */


/* Subtracts the 160-pixel screen center from X and adds the supplied offset. */
static __inline__ u16 translate_x(s32 x, u16 offset) { x -= 0xA0; return offset + x; }
static __inline__ s32 translate_y(s32 y, u16 offset, s32 buffer_offset) { y -= 0x78; return y + (offset + buffer_offset); }

/* Builds and submits a shaded textured quad at the requested screen position. */
void build_shaded_textured_quad(s32 y_offset, RECT *cell_rect, LitMeshFace *source_face, u32 *ordering_table) {
    GpuContext *root = g_game_work.draw_buffer;
    TerrainQuadPacket *record;
    GameWork *globals;
    MapVertex *vertex_table;
    PackedShadedQuadScratch *scratch;
    s32 saved_y_offset = y_offset;
    SpritePartTexture *texture_config;
    u16 texture_word;
    s32 corner_uv;
    s32 neutral_color;
    s32 shade;

    record = root->packetCursor;
    globals = &g_game_work;
    scratch = PACKED_SHADED_QUAD_SCRATCH;
    scratch->ordering_table = ordering_table;
    vertex_table = globals->map.vertices;
    PushMatrix();
    scratch->composed_matrix.t[2] = 0;
    scratch->composed_matrix.t[1] = 0;
    scratch->composed_matrix.t[0] = 0;
    scratch->rotation.vz = 0;
    scratch->rotation.vy = 0;
    scratch->rotation.vx = 0;
    RotMatrix(&scratch->rotation, &scratch->composed_matrix);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);
    scratch->vertices[0].packed.z = scratch->vertices[1].packed.z = scratch->vertices[2].packed.z =
        scratch->vertices[3].packed.z = 0x800;
    if (source_face != NULL) {
        scratch->vertices[0].packed.xy = vertex_table[source_face->vertex_indices[0]].xy.word;
        scratch->vertices[1].packed.xy = vertex_table[source_face->vertex_indices[1]].xy.word;
        scratch->vertices[2].packed.xy = vertex_table[source_face->vertex_indices[2]].xy.word;
        scratch->vertices[3].packed.xy = vertex_table[source_face->vertex_indices[3]].xy.word;
        record->uv0.word = source_face->uv_clut;
        record->uv1.word = source_face->uv_page;
        record->uv2.halves.uv = source_face->normal_uv2.halves.uv2;
        neutral_color = COLOR_NEUTRAL;
        corner_uv = source_face->uv3_flags.parts.uv3;
        record->color.word = neutral_color;
        record->uv3.halves.uv = corner_uv;
        SetPolyFT4((struct POLY_FT4 *)record);
    } else {
        scratch->vertices[1].packed.xy = 0x40;
        scratch->vertices[0].packed.xy = 0;
        scratch->vertices[2].packed.xy = 0x400000;
        scratch->vertices[3].packed.xy = 0x400040;
        texture_config = &bright_terrain_sprite_part;
        texture_word = texture_config->tpage;
        record->uv1.halves.attr = texture_word;
        texture_word = texture_config->clut;
        record->uv0.halves.attr = texture_word;
        record->uv2.bytes.u = texture_config->u0;
        record->uv0.bytes.u = record->uv2.bytes.u;
        record->uv3.bytes.u = texture_config->u0 + texture_config->width;
        record->uv1.bytes.u = record->uv3.bytes.u;
        record->uv1.bytes.v = texture_config->v0;
        record->uv0.bytes.v = record->uv1.bytes.v;
        record->uv3.bytes.v = texture_config->v0 + texture_config->height;
        record->uv2.bytes.v = record->uv3.bytes.v;
        shade = ((u8)brightening_effect_fade_tick << 7) / 240;
        record->color.c.r = shade;
        record->color.c.b = shade;
        record->color.c.g = shade;
        SetPolyFT4((struct POLY_FT4 *)record);
    }
    RotTransPers4(&scratch->vertices[0].vector,
                  &scratch->vertices[1].vector,
                  &scratch->vertices[2].vector,
                  &scratch->vertices[3].vector,
                  &record->xy0.word, &record->xy1.word,
                  &record->xy2.word, &record->xy3.word,
                  &scratch->depth_cue, &scratch->gte_flag);

    record->xy0.parts.x = translate_x(record->xy0.parts.x, cell_rect->x);
    record->xy2.parts.x = translate_x(record->xy2.parts.x, cell_rect->x);
    record->xy1.parts.x = translate_x(record->xy1.parts.x, cell_rect->x);
    record->xy3.parts.x = translate_x(record->xy3.parts.x, cell_rect->x);
    record->xy0.parts.y = translate_y(record->xy0.parts.y, cell_rect->y, saved_y_offset);
    record->xy1.parts.y = translate_y(record->xy1.parts.y, cell_rect->y, saved_y_offset);
    record->xy2.parts.y = translate_y(record->xy2.parts.y, cell_rect->y, saved_y_offset);
    record->xy3.parts.y = translate_y(record->xy3.parts.y, cell_rect->y, saved_y_offset);
    AddPrim(scratch->ordering_table, record);
    PopMatrix();
    record++;
    globals->draw_buffer->packetCursor = record;
}

/* Rotate and move a quad, fade its color in and out, then mark it for removal. */
void update_rotating_fading_tile_quad(TerrainTileQuadBody *quad, ObjectPosition *motion, SpriteFrameState *sprite) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    SVECTOR rotation;
    s16 remaining_count;
    s32 blue_step;
    u16 center_z;
    s16 effect_count;
    u8 fade_in_blue;
    u8 fade_in_red;
    u8 fade_in_green;
    u8 fade_out_red;
    u8 fade_out_green;
    u8 fade_out_blue;
    u16 update_count;
    u16 vertex_z;

    scratch->vertices[0].vx = quad->vertices[0].xy.parts.x - motion->x.w.i;
    scratch->vertices[1].vx = quad->vertices[1].xy.parts.x - motion->x.w.i;
    scratch->vertices[2].vx = quad->vertices[2].xy.parts.x - motion->x.w.i;
    scratch->vertices[3].vx = quad->vertices[3].xy.parts.x - motion->x.w.i;
    scratch->vertices[0].vy = quad->vertices[0].xy.parts.y - motion->y.w.i;
    scratch->vertices[1].vy = quad->vertices[1].xy.parts.y - motion->y.w.i;
    scratch->vertices[2].vy = quad->vertices[2].xy.parts.y - motion->y.w.i;
    scratch->vertices[3].vy = quad->vertices[3].xy.parts.y - motion->y.w.i;
    scratch->vertices[0].vz = quad->vertices[0].z - motion->z.w.i;
    scratch->vertices[1].vz = quad->vertices[1].z - motion->z.w.i;
    update_count = terrain_effect_update_count;
    vertex_z = quad->vertices[2].z;
    center_z = motion->z.w.i;
    terrain_effect_update_count = update_count + 1;
    scratch->vertices[2].vz = vertex_z - center_z;
    scratch->vertices[3].vz = quad->vertices[3].z - motion->z.w.i;
    PushMatrix();
    rotation.vx = sprite->angle_x;
    rotation.vy = sprite->angle_y;
    rotation.vz = 0;
    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = 0x1000;
    scratch->matrix_50.t[0] = scratch->matrix_50.t[1] = scratch->matrix_50.t[2] = 0;
    RotMatrix(&rotation, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    RotTransSV(&scratch->vertices[0], &scratch->rotated[0].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[1], &scratch->rotated[1].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[2], &scratch->rotated[2].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[3], &scratch->rotated[3].vector, &scratch->gte_flag);
    PopMatrix();
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    quad->vertices[0].xy.parts.x = scratch->rotated[0].vector.vx + motion->x.w.i;
    quad->vertices[1].xy.parts.x = scratch->rotated[1].vector.vx + motion->x.w.i;
    quad->vertices[2].xy.parts.x = scratch->rotated[2].vector.vx + motion->x.w.i;
    quad->vertices[3].xy.parts.x = scratch->rotated[3].vector.vx + motion->x.w.i;
    quad->vertices[0].xy.parts.y = scratch->rotated[0].vector.vy + motion->y.w.i;
    quad->vertices[1].xy.parts.y = scratch->rotated[1].vector.vy + motion->y.w.i;
    quad->vertices[2].xy.parts.y = scratch->rotated[2].vector.vy + motion->y.w.i;
    quad->vertices[3].xy.parts.y = scratch->rotated[3].vector.vy + motion->y.w.i;
    quad->vertices[0].z = scratch->rotated[0].vector.vz + motion->z.w.i;
    quad->vertices[1].z = scratch->rotated[1].vector.vz + motion->z.w.i;
    quad->vertices[2].z = scratch->rotated[2].vector.vz + motion->z.w.i;
    quad->vertices[3].z = scratch->rotated[3].vector.vz + motion->z.w.i;
    if (quad->fade_phase == 0) {
        fade_in_red = sprite->color.c.r;
        sprite->color.c.r = fade_in_red + ((0xC0 - fade_in_red) / quad->ticks_left);
        fade_in_green = sprite->color.c.g;
        remaining_count = quad->ticks_left;
        fade_in_blue = sprite->color.c.b;
        sprite->color.c.g = fade_in_green + ((0xC0 - fade_in_green) / remaining_count);
        blue_step = (0xC0 - fade_in_blue) / quad->ticks_left;
        sprite->color.c.b = fade_in_blue + blue_step;
        quad->ticks_left--;
        if (quad->ticks_left <= 0) {
            motion->velocity_x.v = ((rand() & 0x1F) - 0x10) << 0x10;
            motion->velocity_y.v = ((rand() & 0x1F) - 0x10) << 0x10;
            motion->velocity_z.v = ((rand() & 0x3F) - 0x20) << 0x10;
            sprite->angle_x = (rand() & 0x3FF) - 0x200;
            sprite->angle_y = (rand() & 0x3FF) - 0x200;
            quad->ticks_left = 0x10;
            quad->fade_phase++;
            return;
        }
    } else {
        fade_out_red = sprite->color.c.r;
        sprite->color.c.r = fade_out_red - (fade_out_red / quad->ticks_left);
        fade_out_green = sprite->color.c.g;
        sprite->color.c.g = fade_out_green - (fade_out_green / quad->ticks_left);
        fade_out_blue = sprite->color.c.b;
        sprite->color.c.b = fade_out_blue - (fade_out_blue / quad->ticks_left);
        quad->ticks_left--;
        if (quad->ticks_left <= 0) {
            remaining_count = brightening_effect_quad_refs;
            if (remaining_count != 0) {
                effect_count = brightening_effect_quad_refs - 1;
                brightening_effect_quad_refs = effect_count;
                if (effect_count == 1) {
                    brightening_effect_quad_refs = 0;
                }
            }
            NODE_MARK_REMOVE(quad);
        }
    }
}


/* Project a textured quad and queue it with semitransparency when its depth is in range. */
s32 project_and_queue_semitransparent_quad(TerrainTileQuadBody *quad, ObjectPosition *unused_position, SpriteFrameState *sprite)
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

    slot = &g_game_work.draw_buffer;
    packet = (*slot)->packetCursor;
    scratch = PACKED_SHADED_QUAD_SCRATCH;
    scratch->ordering_table = &(*slot)->orderTag[GPU_ORDER_DEPTH_BASE];
    for (;;) {
        scratch->vertices[0].packed.xy = quad->vertices[0].xy.word;
        scratch->vertices[1].packed.xy = quad->vertices[1].xy.word;
        scratch->vertices[2].packed.xy = quad->vertices[2].xy.word;
        z0 = quad->vertices[0].z;
        texture = sprite->source;
        xy3 = quad->vertices[3].xy.word;
        scratch->vertices[0].packed.z = z0;
        z = quad->vertices[1].z;
        scratch->vertices[1].packed.z = z;
        z = quad->vertices[2].z;
        scratch->vertices[3].packed.xy = xy3;
        scratch->vertices[2].packed.z = z;
        scratch->vertices[3].packed.z = quad->vertices[3].z;
        depth = RotTransPers4(&scratch->vertices[0].vector, &scratch->vertices[1].vector, &scratch->vertices[2].vector, &scratch->vertices[3].vector,
                              &packet->xy0.word, &packet->xy1.word, &packet->xy2.word, &packet->xy3.word,
                              &scratch->depth_cue, &scratch->gte_flag) - 8;
        scratch->ot_index = depth;
        if (depth < GPU_ORDER_DEPTH_COUNT) {
            packet->uv0.bytes.u = packet->uv2.bytes.u = texture->u0;
            packet->uv1.bytes.u = packet->uv3.bytes.u = texture->u0 + texture->width;
            packet->uv0.bytes.v = packet->uv1.bytes.v = texture->v0;
            packet->uv2.bytes.v = packet->uv3.bytes.v = texture->v0 + texture->height;
            packet->uv1.halves.attr = texture->tpage;
            packet->color.word = sprite->color.word;
            SetPolyFT4((struct POLY_FT4 *)packet);
            draw_packet = packet;
            packet->color.c.code |= GPU_CODE_SEMI_TRANS;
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
void create_terrain_tile_quad(s16 tile_x, s16 tile_y, ObjectPosition *origin) {
    ObjectNodeHeader *object;
    TerrainTileQuadBody *quad;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    s16 row;
    s32 column;
    s32 line;

    object = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    row = tile_y;
    if (object != NULL) {
        s32 x_offset;
        s32 y_offset;
        s32 x;
        s32 y;
        s32 z;

        object->update_callback = update_rotating_fading_tile_quad;
        register_node(object, project_and_queue_semitransparent_quad);
        column = tile_x;
        x_offset = (column - 3) << TILE_SHIFT;
        line = (s16)tile_y;
        y_offset = (line - 3) << TILE_SHIFT;
        position = object->position;
        x = origin->x.w.i + x_offset;
        y = origin->y.w.i + y_offset;
        z = ((terrain_effect_height_grid[line][column] + terrain_effect_height_grid[line][column + 1] + terrain_effect_height_grid[line + 1][column] + terrain_effect_height_grid[line + 1][column + 1]) >> 2) + origin->z.w.i;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        sprite = object->sprite;
        quad = NODE_BODY(object);
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        quad->vertices[0].xy.parts.x = quad->vertices[2].xy.parts.x = origin->x.w.i + x_offset - TILE_SIZE / 2;
        quad->vertices[1].xy.parts.x = quad->vertices[3].xy.parts.x = origin->x.w.i + ((column - 2) << TILE_SHIFT) - TILE_SIZE / 2;
        quad->vertices[0].xy.parts.y = quad->vertices[1].xy.parts.y = origin->y.w.i + y_offset - TILE_SIZE / 2;
        quad->vertices[2].xy.parts.y = quad->vertices[3].xy.parts.y = origin->y.w.i + ((line - 2) << TILE_SHIFT) - TILE_SIZE / 2;
        quad->vertices[0].z = origin->z.w.i + terrain_effect_height_grid[line][column];
        quad->vertices[1].z = origin->z.w.i + terrain_effect_height_grid[line][column + 1];
        quad->vertices[2].z = origin->z.w.i + terrain_effect_height_grid[line + 1][column];
        quad->vertices[3].z = origin->z.w.i + terrain_effect_height_grid[line + 1][column + 1];
        *(u32 *)&quad->part = TILE_PART_HEAD;
        quad->part.tpage = 0x13D;
        quad->part.u0 = column * 16;
        tile_y = line * 16 - 0x80;
        quad->part.v0 = tile_y;
        quad->part.width = column == 6 ? 15 : 16;
        quad->part.height = row == 6 ? 15 : 16;
        sprite->source = &quad->part;
        quad->ticks_left = 8;
        brightening_effect_quad_refs++;
    }
}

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
void update_flash_trail_and_start_tile_grid(FlashTransitionBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    SVECTOR position_offset;
    SVECTOR point;
    s32 distance;
    s32 current_coord;
    s16 smoothed_coord;
    u16 const_reg;

    terrain_effect_update_count++;

    switch (body->phase) {
    case 0:
    {
        s32 direction;

        point.vx = view_reference_entity.x.w.i;
        point.vy = view_reference_entity.y.w.i;
        point.vz = dungeon_player_actor->creature.ground_height - 0x50;
        direction = VIEW_DIRECTION(dungeon_player_actor->creature.facing);
        get_sprite_attachment_offset(actor_direction_sprites[direction], &reference_tile_object,
                      &position_offset, 0);
        point.vx += position_offset.vx;
        body->target_x = point.vx;
        point.vy += position_offset.vy;
        body->target_y = point.vy;
        point.vz += position_offset.vz;
        body->target_z = point.vz;
        body->phase++;
    }
    /* fallthrough */
    case 1:
    {
        s32 step_offset;

        current_coord = body->x;
        step_offset = ((body->target_x - current_coord) / 8) * (body->trail_index + 1);
        position->velocity_x.w.i += (current_coord + step_offset - position->velocity_x.w.i) / body->ticks_left;
    }
        {
            s32 step_offset;

            current_coord = body->y;
            step_offset = ((body->target_y - current_coord) / 8) * (body->trail_index + 1);
            position->velocity_y.w.i += (current_coord + step_offset - position->velocity_y.w.i) / body->ticks_left;
        }
        {
            s32 step_offset;

            current_coord = body->z;
            distance = body->target_z - current_coord;
            step_offset = (distance / 8) * (body->trail_index + 1);
            position->velocity_z.w.i += (current_coord + step_offset - position->velocity_z.w.i) / body->ticks_left;
        }

        smoothed_coord = body->x + ((position->velocity_x.w.i - body->x) >> 2);
        body->x = smoothed_coord;
        position->x.w.i = smoothed_coord;
        smoothed_coord = body->y + ((position->velocity_y.w.i - body->y) >> 2);
        body->y = smoothed_coord;
        position->y.w.i = smoothed_coord;
        smoothed_coord = body->z + ((position->velocity_z.w.i - body->z) >> 2);
        body->z = smoothed_coord;
        position->z.w.i = smoothed_coord;

        body->ticks_left--;
        if (body->ticks_left > 0) {
            return;
        }
        spawn_blinking_sprite_flash(body->target_x, body->target_y, body->target_z);
        const_reg = 5;
        body->ticks_left = const_reg; body->phase++;
        return;

    case 2:
        sprite->color.c.r -= sprite->color.c.r / body->ticks_left;
        body->ticks_left--;
        if (body->ticks_left > 0) {
            return;
        }
        if (body->trail_index == 0) {
            sprite->color.c.r = 0;
            const_reg = 4;
            body->grid_delay = const_reg;
            body->phase++;
            return;
        }
        NODE_MARK_REMOVE(body);
        return;

    case 3:
    {
        s32 direction;
        SpriteFrameState *table;

        table = &reference_tile_object;
        get_sprite_attachment_offset(table->source, table, &point, 0);
        body->grid_delay--;
        if (body->grid_delay > 0) {
            return;
        }
        direction = FACING_DIRECTION(dungeon_player_actor->creature.facing);
        create_animated_tile_grid(
            ((table->tile_x +
                    (dir_step_x[direction] * 4)) << TILE_SHIFT) + TILE_SIZE / 2,
            ((table->tile_y +
                    (dir_step_y[direction] * 4)) << TILE_SHIFT) + TILE_SIZE / 2,
            dungeon_player_actor->creature.ground_height);
        NODE_MARK_REMOVE(body);
        return;
    }
    }
}


/* Allocates and initializes objects at the supplied position across nine slots. */
void *create_flash_trail_sprites(ObjectPosition *position)
{
    s32 slot;
    void (*object_handler)();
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
    FlashTransitionBody *body;
    ObjectPosition *positions;

    slot = 0;
    object_handler = update_flash_trail_and_start_tile_grid;
    control_handler = &bright_effect_sprite_source;
    last_slot = 8;
    while (slot < 9) {
        object = allocate_flagged_object_node(NODE_SPRITE);
        if (object != NULL) {
            object->update_callback = object_handler;
            register_node(object, draw_linked_segment_aligned_quads);
            positions = object->position;
            pos_x = position->x.w.i;
            body = NODE_BODY(object);
            positions->x.w.i = pos_x;
            positions->velocity_x.w.i = pos_x;
            body->x = pos_x;
            pos_y = position->y.w.i;
            positions->y.w.i = pos_y;
            positions->velocity_y.w.i = pos_y;
            body->y = pos_y;
            pos_z = position->z.w.i;
            positions->z.w.i = pos_z;
            positions->velocity_z.w.i = pos_z;
            body->z = pos_z;
            control = object->sprite;
            control->source = control_handler;
            if (slot != last_slot) {
                control->scale_y = ONE / 8;
            } else {
                control->scale_y = ONE / 2;
            }
            slot_offset = (last_slot - slot) * 4;
            control_value = -0x80 - slot_offset;
            control_scale = control->scale_y;
            control->color.c.r = control_value;
            control->scale_x = control_scale;
            body->trail_index = slot;
            if (slot == last_slot) {
                body->trail_index = 7;
            }
            body->ticks_left = last_slot;
        }
        slot += 1;
    }
    return object;
}
