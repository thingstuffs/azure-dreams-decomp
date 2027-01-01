#include "shared/sprite_part_command.h"
#include "dungeon/effect.h"
#include "dungeon/spell/mt_burn.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/level.h"
#include "dungeon/level/generation_cell.h"
#include "engine/graphics/lit_mesh.h"
#include "dungeon/effect/screen/menu.h"
#include "shared/scratchpad.h"
#include "dungeon/level/sample_terrain_surface_height.h"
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
#include "town/player/overlay_height_data.h"

#define MT_BURN_TRAIL_SLOTS 9

/* Animated terrain grids, tile-region restoration, projected quads, and fading particle transitions. */

/* The module entry occupies the
 * first read-only word. The aligned switch
 * table follows, before the code. */
void (*const mt_burn_entry)(SevenBySevenTileSpellBody *) = update_mt_burn_spell;

/* spell.phase of the spell on seven by seven tiles. */
enum TileGridSpellPhase {
    TILE_GRID_SPELL_BEGIN = 0, /* set up the tiles */
    TILE_GRID_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the effect that brightens */
    TILE_GRID_SPELL_DELAY = 2, /* wait 17 ticks */
    TILE_GRID_SPELL_WAIT_TILES = 3, /* wait until all tile quads have faded, then restore the map */
    TILE_GRID_SPELL_WAIT_PARTS = 4, /* wait until no part was updated, then remove */
};

/* The Mt Burn terrain texture is divided into cells with a shortened outer edge. */
enum MtBurnTileTexture {
    MT_BURN_EDGE_TEXELS = 15, /* Width or height of the last span, one texel short of a full one */
    MT_BURN_CELL_TEXELS = 16, /* Use this cell size for texture strides and the full span of an interior tile */
};

/* brightening_effect_quad_refs counts live terrain quads plus an initial reference until completion. */
enum MtBurnQuadCount {
    MT_BURN_TILES_DONE = 0, /* Allow map restoration when all the detached quads have faded */
    MT_BURN_COUNT_BIAS = 1, /* Reserve a reference to prevent map restoration before the quads spawn */
};

/* Advances the object's state and draws its 7-by-7 grid. */
void update_mt_burn_spell(SevenBySevenTileSpellBody *body) {
    GameWork *game_work = &g_game_work;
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
    ActorRecord *anchor_actor;
    u8 variant;
    BrighteningFadeBody *brightening_effect;
    ActorRecord *primary_actor;
    ActorRecord *caster;
    switch (body->spell.phase) {
    case TILE_GRID_SPELL_BEGIN:
        row_index = 0;
        brightening_effect_quad_refs = MT_BURN_COUNT_BIAS;
        variant = body->spell.variant;
        mt_burn_value_cleared_at_begin = 0;
        caster = body->spell.caster;
        bright_effect_power_bonus = variant;
        bright_effect_attacker_actor = body->spell.caster;
        bright_effect_source_actor = caster;

        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;
        primary_actor_record->tail.player.attack_spell_id = body->spell.spell_id;

        clear_row = terrain_effect_cell_surfaces[0];
        do {
            col_index = MT_BURN_LAST_TILE;
            clear_cell = clear_row + MT_BURN_LAST_TILE;
            while (col_index >= 0) {
                *clear_cell = NULL;
                clear_cell--;
                col_index--;
            }
            row_index++;
            if (row_index >= MT_BURN_GRID_SIDE) {
                break;
            }
            clear_row += MT_BURN_ROW_STRIDE;
        } while (1);

        brightening_effect_fade_tick = 0;
        anchor_actor = &dungeon_player_actor->actor;
        save_tile_surfaces_and_hold_actors(
            (s16)(reference_tile_object.tile_x +
                  (dir_step_x[FACING_DIRECTION(anchor_actor->creature.facing)] * 4)),
            (s16)(reference_tile_object.tile_y +
                  (dir_step_y[FACING_DIRECTION(anchor_actor->creature.facing)] * 4)));
        body->spell.phase++;
                        /* fallthrough */

    case TILE_GRID_SPELL_WAIT_RELEASE:
        if ((body->spell.context[0] & ACTION_SPELL_RELEASED) != 0) {
            source = body->spell.caster;
            brightening_effect = create_brightening_fading_effect(NODE_HEADER(source)->position, source);
            body->brightening_effect = brightening_effect;
            if (brightening_effect != NULL) {
                primary_actor = primary_actor_record;
                body->delay = 16;
                primary_actor->action_data.halves.high--;
                body->spell.phase++;
            }
        }
        break;

    case TILE_GRID_SPELL_DELAY:
        body->delay--;
        if (body->delay >= 0) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        body->spell.phase++;
                            /* fallthrough */

    case TILE_GRID_SPELL_WAIT_TILES:
        if (brightening_effect_quad_refs == MT_BURN_TILES_DONE) {
            restore_saved_map_tile_region();
            body->spell.phase++;
        }
        break;

    case TILE_GRID_SPELL_WAIT_PARTS:
        if (terrain_effect_update_count == 0) {
            g_dungeon_status.active_actor = NULL;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(body);
        }
        break;
    }

    rect.rect.x = 832;
    rect.rect.y = 384;
    rect.rect.w = 112;
    rect.rect.h = 112;
    draw_textured_ellipse(&brightening_effect_ellipse_data, &rect, ELLIPSE_KEEP_RECT, ELLIPSE_ADDITIVE);

    for (row_index = 0, cell_size = MT_BURN_CELL_TEXELS, row = terrain_effect_cell_surfaces[0], y = 384;
         row_index < MT_BURN_GRID_SIDE; row_index++) {
        for (col_index = 0; col_index < MT_BURN_GRID_SIDE;) {
            rect.rect.x = 832 + col_index * MT_BURN_CELL_TEXELS;
            rect.rect.y = y;
            rect.rect.w = cell_size;
            rect.rect.h = cell_size;
            cell_face = row[col_index];
            draw_buffered_textured_quad_pair(&rect.rect, cell_face);
            col_index++;
        }
        row += MT_BURN_ROW_STRIDE;
        y += MT_BURN_CELL_TEXELS;
    }

    terrain_effect_update_count = 0;
    bright_terrain_sprite_part.rect.u0 = (game_work->frame_counter & 0x1F) + 128;
    bright_terrain_sprite_part.rect.v0 = game_work->frame_counter & 0x1F;
}

/* Values of BrighteningFadeBody.phase. */
enum MtBurnFadePhase {
    /* The flash finds its attachment or uses an offscreen offset and creates a trail before brightening */
    MT_BURN_ATTACH_AND_EMIT = 0,
    MT_BURN_BRIGHTEN = 1, /* Brighten the flash by 32 per channel until red reaches 192 */
    MT_BURN_FADE = 2, /* Dim the flash by 16 per tick and remove it when red reaches zero */
};

   /* Updates the effect position, brightens and fades its primitive, and marks completion. */
void update_brightening_fading_effect(BrighteningFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 phase;
    u16 phase_value;
    ObjectPosition *base_position;
    SpriteFrameState *source_state;

    terrain_effect_update_count++;
    phase = effect->phase;
    phase_value = effect->phase;

    if (phase == MT_BURN_ATTACH_AND_EMIT) {
        source_state = effect->source_node->sprite;
        if (effect->initialized == 0) {
            if (get_sprite_attachment_offset(source_state->source, source_state,
                                             &effect->attachment, 0) != NULL) {
                effect->initialized = 1;
            } else if (source_state->flags & SPRITE_OFFSCREEN) {
                effect->initialized = 1;
                effect->attachment.vz = -64;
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
        if (create_flash_trail_sprites(position) != NULL) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase++;
        }
    } else if (phase == MT_BURN_BRIGHTEN) {
        if (sprite->color.c.r < 0xC0) {
            sprite->color.word += 0x202020;
        } else {
            effect->phase = phase_value + 1;
        }
    } else if (phase == MT_BURN_FADE) {
        sprite->color.word += 0xFFEFEFF0;
        if (sprite->color.c.r == 0) {
            NODE_MARK_REMOVE(effect);
        }
    }
}

/* Creates an object, initializes its parts, and loads its graphics. */
struct BrighteningFadeBody *create_brightening_fading_effect(ObjectPosition *origin, ActorRecord *source_body) {
    GpuRectBuffer rect;
    ObjectNodeHeader *obj;
    ObjectPosition *motion;
    SpriteFrameState *sprite;
    BrighteningFadeBody *effect;
    BrighteningFadeBody *effect_body;

    obj = alloc_flagged_object_node(NODE_SPRITE);
    if (obj != NULL) {
        rect.words[0] = RECT_WORD(832, 256);
        rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&shared_effect_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        rect.words[0] = RECT_WORD(864, 256);
        rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&brightening_effect_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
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
    effect_body = NULL;
    if (obj != NULL) {
        effect_body = NODE_BODY(obj);
    }
    return effect_body;
}

/* SettlingTileMeshBody.phase selects how to move a heaved tile. */
enum SettlingTilePhase {
    SETTLING_TILE_SHAKE = 0, /* Move toward the offset height and add a small random shake */
    SETTLING_TILE_DRIFT = 1, /* Add all three velocity components to the tile position */
};

/* Interpolates height with jitter until the phase ends, then advances position by velocity. */
void update_shaking_tile_mesh(SettlingTileMeshBody *body, ObjectPosition *motion) {
    s32 phase;
    s16 ticks_left;
    u16 counter;

    counter = terrain_effect_update_count;
    phase = body->phase;
    terrain_effect_update_count = counter + 1;
    if (phase == SETTLING_TILE_SHAKE) {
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
            body->ticks_left = 32;
            body->phase++;
            return;
        }
    } else {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
    }
}

/* Allocate and initialize an object using the map cell at the supplied position. */
struct ObjectNodeHeader *create_settling_tile_object(s16 world_x, s16 world_y, s16 world_z, s16 height_offset) {
    ObjectNodeHeader *obj;
    LitMeshSprite *mesh;
    DungeonGenerationCell *cells;
    MapGrid *map;
    SettlingTileMeshBody *body;
    ObjectPosition *position;
    s32 cell_x;
    s32 cell_y;
    u16 cell_kind;

    map = &g_game_work.map;
    obj = alloc_flagged_object_node(NODE_SPRITE);
    if (obj != NULL) {
        mesh = (LitMeshSprite *)obj->sprite;
        cell_x = world_x / TILE_SIZE;
        cell_y = world_y / TILE_SIZE;
        cells = map->cells;
        cell_kind = cells[cell_x + (cell_y << map->shiftX)].kind;
        mesh->mesh_index = cell_kind;
        if (cell_kind == CELL_KIND_EMPTY) {
            s32 global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            obj->flags |=
                NODE_REMOVE;
            object_flag_block.flags = global_flags;
            return NULL;
        }
        body = NODE_BODY(obj);
        obj->update_callback = update_shaking_tile_mesh;
        register_node(obj, draw_linked_lit_meshes);
        position = obj->position;
        position->x.w.i = world_x;
        body->world_x = world_x;
        position->y.w.i = world_y;
        body->world_y = world_y;
        position->z.w.i = world_z;
        body->height = world_z;
        mesh->scale[0] = mesh->scale[1] = mesh->scale[2] = ONE;
        mesh->tpage_abr = BLEND_ADD;
        mesh->color.word = COLOR_NEUTRAL;
        mesh->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body->ticks_left = 12;
        body->height_offset = height_offset;
        body->starting_height = world_z;
    }
    return obj;
}

/* The terrain ellipse center approaches these channel targets during grid deformation. */
enum MtBurnCenterColor {
    MT_BURN_CENTER_BLUE = 0x20, /* Move the ellipse center's blue channel toward this level */
    MT_BURN_CENTER_GREEN = 0x40, /* Move the ellipse center's green channel toward this level */
    MT_BURN_CENTER_RED = 0xF0, /* Move the ellipse center's red channel toward this level */
};

/* TileGridBody.phase controls the deforming grid and its removal delay. */
enum MtBurnGridPhase {
    MT_BURN_DEFORM_GRID = 0, /* Change the heights and ellipse color, then attack and create one quad per tile */
    MT_BURN_WAIT_GRID_REMOVAL = 1, /* Count down eight more ticks and remove the grid */
};

/* Heaves the tiles and turns the ellipse red, then attacks the actors there, leaves a quad on each tile and
 * goes eight ticks later. */
void animate_tile_heights_and_attack_actors(TileGridBody *body, ObjectPosition *origin) {
    DungeonParameters *ellipse;
    s32 grid_x;
    s32 grid_y;
    s32 tile_x;
    s32 tile_y;
    s32 first_tile_or_offset;
    s32 offset_y;
    s32 roll;
    ActorRecord *actor;

    terrain_effect_update_count++;
    if (body->phase == MT_BURN_DEFORM_GRID) {
        if (!(body->ticks_left & 3)) {
            start_camera_shake(8, 16);
        }
        ellipse = &brightening_effect_ellipse_data;
        ellipse->center_color.c.r += (MT_BURN_CENTER_RED - ellipse->center_color.c.r) / (s16)body->ticks_left;
        ellipse->center_color.c.g += (MT_BURN_CENTER_GREEN - ellipse->center_color.c.g) / (s16)body->ticks_left;
        ellipse->center_color.c.b += (MT_BURN_CENTER_BLUE - ellipse->center_color.c.b) / (s16)body->ticks_left;

        for (grid_y = 1; grid_y < MT_BURN_GRID_SIDE; grid_y++) {
            first_tile_or_offset = ((u16)origin->y.w.i >> TILE_SHIFT) - MT_BURN_CENTER_TILE;
            tile_y = first_tile_or_offset + grid_y;
            for (grid_x = 1; grid_x < MT_BURN_GRID_SIDE; grid_x++) {
                first_tile_or_offset = ((u16)origin->x.w.i >> TILE_SHIFT) - MT_BURN_CENTER_TILE;
                tile_x = first_tile_or_offset + grid_x;
                roll = rand() & 7;
                terrain_effect_height_grid[grid_y][grid_x] += (s8)terrain_effect_height_steps[grid_y][grid_x] - roll;
                actor =
                    find_eligible_entry_at_coordinates(&dungeon_player_actor->actor, tile_x & 0xFFFF, tile_y & 0xFFFF);
                if (actor != NULL && actor != bright_effect_source_actor) {
                    NODE_HEADER(actor)->position->z.w.i =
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
            for (grid_y = 0; grid_y < MT_BURN_GRID_SIDE; grid_y++) {
                for (grid_x = 0; grid_x < MT_BURN_GRID_SIDE; grid_x++) {
                    first_tile_or_offset = grid_x - MT_BURN_CENTER_TILE;
                    actor = find_eligible_entry_at_coordinates(
                        &dungeon_player_actor->actor,
                        (((u16)origin->x.w.i >> TILE_SHIFT) + first_tile_or_offset) & 0xFFFF,
                        (((u16)origin->y.w.i >> TILE_SHIFT) + (offset_y = grid_y - MT_BURN_CENTER_TILE)) & 0xFFFF);
                    if (actor != NULL && actor != bright_effect_source_actor) {
                        apply_attack_power_and_element_effects(
                            actor, 16, bright_effect_power_bonus, 9,
                            compute_planar_heading(grid_x, grid_y, MT_BURN_CENTER_TILE, MT_BURN_CENTER_TILE),
                            bright_effect_attacker_actor, 2);
                        actor->creature.property_flags &= ~ACTOR_MOTION_HELD;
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
void project_height_grid_object_quad(SpritePartTexture *unused_tile_part, ObjectPosition *origin,
                                     SpriteFrameState *sprite, s16 tile_x, s16 tile_y) {
    GpuContext **draw_buffer_slot = &g_game_work.draw_buffer;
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
    scratch->matrix_D0.t[0] = origin->x.w.i + ((tile_x - MT_BURN_CENTER_TILE) << TILE_SHIFT);
    scratch->matrix_D0.t[1] = origin->y.w.i + ((tile_y - MT_BURN_CENTER_TILE) << TILE_SHIFT);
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
    scratch->vertices[1].vx = scratch->vertices[3].vx = left + texture->rect.width;
    scratch->vertices[0].vy = scratch->vertices[1].vy = top = texture->offset_y;
    scratch->vertices[2].vy = scratch->vertices[3].vy = top + texture->rect.height;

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
            scratch->uv_u_start = texture->rect.u0;
            scratch->uv_u_extent = texture->rect.width;
            scratch->uv_v_start = texture->rect.v0;
            scratch->uv_v_extent = texture->rect.height;

            packet->uv0.halves.attr = sprite->clut + texture->clut;
            if (sprite->tpage_abr != 0) {
                packet->uv1.halves.attr = sprite->tpage_abr + (texture->tpage & ~BLEND_MASK);
            } else {
                packet->uv1.halves.attr = texture->tpage;
            }

            if (scratch->uv_u_start + scratch->uv_u_extent >= SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_u_extent--;
            }
            if (scratch->uv_v_start + scratch->uv_v_extent >= SPRITE_UV_LIMIT) {
                scratch->uv_v_extent--;
            }
            scratch->uv_u_extent += scratch->uv_u_start;
            scratch->uv_v_extent += scratch->uv_v_start;
            scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
            scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
            packet->uv0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
            packet->uv1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
            packet->uv2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
            packet->uv3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;

            if (scratch->matrix_50.m[0][0] >= SPRITE_UV_TRIM_SCALE) {
                packet->uv1.bytes.u = packet->uv3.bytes.u--;
            }
            if (scratch->matrix_50.m[1][1] >= SPRITE_UV_TRIM_SCALE) {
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
            packet->color.c.cd = GPU_POLY_FT4;
            if (sprite->flags & SPRITE_SEMI_TRANS) {
                packet->color.c.cd = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
            }

            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);
            packet++;
        }
    }

    PopMatrix();
    (*draw_buffer_slot)->packetCursor = packet;
}

/* Sets tile bounds and dispatches tiles for a seven-by-seven grid. */
s32 draw_seven_by_seven_tile_grid(TileGridBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 column;
    s32 row;
    s32 texture_v;
    s32 row_arg;
    s32 tile_size;
    s32 edge_size;
    s32 last_tile;

    row = 0;
    last_tile = MT_BURN_LAST_TILE;
    edge_size = MT_BURN_EDGE_TEXELS;
    tile_size = MT_BURN_CELL_TEXELS;
    texture_v = -128;
    do {
        row_arg = (s16)row;
        for (column = 0; column < MT_BURN_GRID_SIDE; column++) {
            body->part.rect.u0 = column * MT_BURN_CELL_TEXELS;
            body->part.rect.v0 = texture_v;
            if (column == last_tile) {
                body->part.rect.width = edge_size;
            } else {
                body->part.rect.width = tile_size;
            }
            if (row == last_tile) {
                body->part.rect.height = edge_size;
            } else {
                body->part.rect.height = tile_size;
            }
            project_height_grid_object_quad(&body->part, position, sprite, column, row_arg);
        }
        row += 1;
        texture_v += MT_BURN_CELL_TEXELS;
    } while (row < MT_BURN_GRID_SIDE);
    return 0;
}

/* Clears the 8-by-8 corner heights and creates the tile grid object at the given position. */
void create_animated_tile_grid(s16 x, s16 y, s16 z) {
    s16 row_index;
    s16 column_index;
    s16 next_row;
    s16 next_column;
    s16 *row;
    ObjectNodeHeader *node;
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
    object = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        node = object;

        callback = animate_tile_heights_and_attack_actors;

        object->update_callback = callback;
        register_node(node, draw_seven_by_seven_tile_grid);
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
        body->ticks_left = 16;
    }
}

/* Advance motion, fade the effect, and flag expiry when its timer runs out. */
void update_ballistic_fading_effect(BallisticTileFragmentBody *body, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    u8 brightness;

    terrain_effect_update_count++;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_z.v += WORLD_UNITS(4);

    sprite->angle_x += sprite->offset_x;
    sprite->angle_y += sprite->offset_y;

    brightness = sprite->color.c.r;
    brightness -= brightness / body->ticks_left;
    sprite->color.c.b = sprite->color.c.g = sprite->color.c.r = brightness;

    body->ticks_left--;
    if (body->ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

   /* Transform a textured quad and add it to the ordering table if visible. */
void draw_depth_biased_textured_quad(BallisticTileFragmentBody *unused, ObjectPosition *position,
                                     SpriteFrameState *sprite, s16 depth_bias) {
    MATRIX view_matrix;
    PackedShadedQuadScratch *scratch = PACKED_SHADED_QUAD_SCRATCH;
    GpuContext **render_context = &g_game_work.draw_buffer;
    s32 corner0_visible;
    s32 corner1_visible;
    s32 corner2_visible;
    s32 corner3_visible;
    s32 either_first_corner_visible;
    s32 any_first_three_visible;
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
    depth = RotAverage4(&scratch->vertices[0].vector, &scratch->vertices[1].vector, &scratch->vertices[2].vector,
                        &scratch->vertices[3].vector, &packet->xy0.word, &packet->xy1.word, &packet->xy2.word,
                        &packet->xy3.word, &scratch->depth_cue, &scratch->gte_flag) -
            depth_bias;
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
        either_first_corner_visible = corner0_visible | corner1_visible;
        if ((u16)(packet->xy2.parts.x + 0x20) < 0x181) {
            corner2_visible = (u16)(packet->xy2.parts.y + 0x20) < 0x121;
        }
        corner3_visible = 0;
        any_first_three_visible = either_first_corner_visible | corner2_visible;
        if ((u16)(packet->xy3.parts.x + 0x20) < 0x181) {
            corner3_visible = (u16)(packet->xy3.parts.y + 0x20) < 0x121;
        }

        if ((any_first_three_visible | corner3_visible) != 0) {
            packet->uv0.bytes.u = packet->uv2.bytes.u = texture->rect.u0;
            packet->uv1.bytes.u = packet->uv3.bytes.u = texture->rect.u0 + texture->rect.width;
            packet->uv0.bytes.v = packet->uv1.bytes.v = texture->rect.v0;
            packet->uv2.bytes.v = packet->uv3.bytes.v = texture->rect.v0 + texture->rect.height;
            packet->uv1.halves.attr = texture->tpage;
            /* The color and command are written together before setting the packet type. */
            packet->color.word = sprite->color.word;
            packet->tag.len = GPU_POLY_FT4_LENGTH;
            packet->color.c.cd = GPU_POLY_FT4;
            if (sprite->flags & SPRITE_SEMI_TRANS) {
                packet->color.c.cd = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
            }
            addPrim(&scratch->ordering_table[scratch->ot_index], packet);
            packet++;
        }
    }
    PopMatrix();
    (*render_context)->packetCursor = packet;
}

/* Draws this tile fragment, then every one chained to its node by chain_next, each as a textured quad with its sprite's
 * depth bias.
 */
s32 draw_chained_tile_fragments(BallisticTileFragmentBody *payload, ObjectPosition *position,
                                SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    while (1) {
        draw_depth_biased_textured_quad(payload, position, sprite, sprite->depth_bias);
        next = NODE_HEADER(payload)->chain_next;
        if (next == NULL) return 0;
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
    BallisticTileFragmentBody *body;
    SpriteFrameState *render;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = update_ballistic_fading_effect;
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
        body = NODE_BODY(object);
        render->color.word = COLOR_NEUTRAL;
        render->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        *(u32 *)&body->part = TILE_PART_HEAD;
        body->part.tpage = 0x13D;
        body->part.rect.u0 = tile_col * MT_BURN_CELL_TEXELS;
        body->part.rect.v0 = ((tile_row << 16) >> 12) - 128;
        body->part.rect.width = tile_col == 7 ? MT_BURN_EDGE_TEXELS : MT_BURN_CELL_TEXELS;
        body->part.rect.height = tile_row == 7 ? MT_BURN_EDGE_TEXELS : MT_BURN_CELL_TEXELS;
        body->ticks_left = (rand() & 0x1F) + 0x20;
        render->source = &body->part;
    }
}

/* Saves the heights and faces of the 7 by 7 tiles around the given tile and holds the actors on them, except
 * the caster. */
void save_tile_surfaces_and_hold_actors(s32 input_x, s32 center_y) {
    u16 center_x = input_x;
    s16 tile_x;
    s16 tile_y;
    u16 *sample_row;
    u32 col;
    u32 row;
    ActorRecord *actor;
    LitMeshFace *surface;

    tile_y = center_y - MT_BURN_CENTER_TILE;
    row = 0;
    sample_row = bright_effect_height_samples;
    bright_effect_center_column[0] = center_x;
    bright_effect_center_row[0] = center_y;
    while (row < MT_BURN_GRID_SIDE) {
        tile_x = center_x - MT_BURN_CENTER_TILE;
        for (col = 0; col < MT_BURN_GRID_SIDE; col++, tile_x++) {
            MapGrid *map = &g_game_work.map;

            sample_row[col] = -get_tile_base_height_at_coordinates(tile_origin(tile_x), tile_origin(tile_y));
            actor = find_eligible_entry_at_coordinates(&dungeon_player_actor->actor, (u16)tile_x, (u16)tile_y);
            if (actor != NULL && actor != bright_effect_source_actor) {
                actor->creature.property_flags |= ACTOR_MOTION_HELD;
            }
            if (tile_x < 0 || tile_x >= (1 << map->shiftX) || tile_y < 0 ||
                tile_y >= (1 << map->shiftY)) {
                surface = NULL;
            } else {
                surface = select_containing_cell_surface(tile_center(tile_x) & 0xFFFF, (tile_center(tile_y)) & 0xFFFF,
                                                         TERRAIN_FROM_TOP);
            }
            terrain_effect_cell_surfaces[row][col] = surface;
        }
        sample_row += MT_BURN_ROW_STRIDE;
        row++;
        tile_y++;
    }
}

/* Puts the saved heights of the 7-by-7 tiles back into the map. */
void restore_saved_map_tile_region(void) {
    GameWork *work;
    MapGrid *map;
    s16 row;
    s16 first_column;
    s32 rows_copied;
    s32 columns_copied;
    u16 *source_row;
    u16 *source_tile;
    u16 saved_height;
    u8 center_row;
    u8 center_column;

    work = &g_game_work;
    map = &work->map;
    rows_copied = 0;
    source_row = bright_effect_height_samples;
    center_row = bright_effect_center_row[0];
    center_column = bright_effect_center_column[0];
    row = center_row - MT_BURN_CENTER_TILE;
    first_column = center_column - MT_BURN_CENTER_TILE;
    do {
        DungeonGenerationCell *cells;
        s16 column;
        s32 row_index;

        column = first_column;
        columns_copied = 0;
        row_index = row;
        source_tile = source_row;
        do {
            saved_height = *source_tile++;
            columns_copied++;
            cells = map->cells;
            cells[column + (row_index << map->shiftX)].height = saved_height;
            column++;
            if (columns_copied >= MT_BURN_GRID_SIDE) {
                break;
            }
        } while (1);
        source_row += MT_BURN_ROW_STRIDE;
        rows_copied++;
        row++;
    } while (rows_copied < MT_BURN_GRID_SIDE);
}

   /* Return the highest face holding a point and not above the given height, else the cell's first face, or 0 for an
    * empty cell. */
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
                        height = (planes[polygon->normal_uv2.halves.normal_index].vx *
                                      (vertices[polygon->vertex_indices[0]].xy.parts.x - (s16)scratch->query.query_x) +
                                  planes[polygon->normal_uv2.halves.normal_index].vy *
                                      (vertices[polygon->vertex_indices[0]].xy.parts.y - scratch->query.query_y) +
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

/* Renders data with the active buffer offset between ordering-table commands. */
void draw_buffered_textured_quad_pair(RECT *cell_rect, LitMeshFace *face) {
    DR_AREA *start_packet;
    DR_AREA *end_packet;
    s16 is_lower_buffer;
    u32 *ordering_table;
    s32 y_offset;
    s32 base_offset;
    GpuContext **draw_buffer_slot;
    GpuContext *draw_context;
    GpuContext *end_context;

    draw_context = g_game_work.draw_buffer;
    draw_buffer_slot = &g_game_work.draw_buffer;
    is_lower_buffer = draw_context != upper_draw_context;
    ordering_table = &draw_context->orderTag[GPU_ORDER_BEFORE_SCENE];
    start_packet = draw_context->packetCursor;
    draw_context->packetCursor += DR_AREA_BYTES;
    SetDrawArea(start_packet, &g_game_work.draw_buffer->draw.clip);
    AddPrim(ordering_table, start_packet);

    if (face != NULL) {
        y_offset = 0;
        if (is_lower_buffer != 0) {
            y_offset = -OVERLAY_BUFFER_HEIGHT;
        }
        build_shaded_textured_quad(y_offset, cell_rect, face, ordering_table);
    }

    base_offset = 0;
    if (is_lower_buffer != 0) {
        base_offset = -OVERLAY_BUFFER_HEIGHT;
    }
    build_shaded_textured_quad(base_offset, cell_rect, NULL, ordering_table);

    end_context = *draw_buffer_slot;
    end_packet = end_context->packetCursor;
    end_context->packetCursor += DR_AREA_BYTES;
    SetDrawArea(end_packet, cell_rect);
    AddPrim(ordering_table, end_packet);
}

/* Subtracts the 160-pixel screen center from X and adds the supplied offset. */
static __inline__ u16 translate_x(s32 x, u16 offset) {
    x -= 160;
    return offset + x;
}
static __inline__ s32 translate_y(s32 y, u16 offset, s32 buffer_offset) {
    y -= 120;
    return y + (offset + buffer_offset);
}

/* Builds and submits a shaded textured quad at the requested screen position. */
void build_shaded_textured_quad(s32 y_offset, RECT *cell_rect, LitMeshFace *source_face, u32 *ordering_table) {
    GpuContext *draw_buffer = g_game_work.draw_buffer;
    TerrainQuadPacket *packet;
    GameWork *game_work;
    MapVertex *vertex_table;
    PackedShadedQuadScratch *scratch;
    s32 saved_y_offset = y_offset;
    SpritePartTexture *texture_config;
    u16 texture_word;
    s32 corner_uv;
    s32 neutral_color;
    s32 shade;

    packet = draw_buffer->packetCursor;
    game_work = &g_game_work;
    scratch = PACKED_SHADED_QUAD_SCRATCH;
    scratch->ordering_table = ordering_table;
    vertex_table = game_work->map.vertices;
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
        scratch->vertices[3].packed.z = 2048;
    if (source_face != NULL) {
        scratch->vertices[0].packed.xy = vertex_table[source_face->vertex_indices[0]].xy.word;
        scratch->vertices[1].packed.xy = vertex_table[source_face->vertex_indices[1]].xy.word;
        scratch->vertices[2].packed.xy = vertex_table[source_face->vertex_indices[2]].xy.word;
        scratch->vertices[3].packed.xy = vertex_table[source_face->vertex_indices[3]].xy.word;
        packet->uv0.word = source_face->uv_clut;
        packet->uv1.word = source_face->uv_page;
        packet->uv2.halves.uv = source_face->normal_uv2.halves.uv2;
        neutral_color = COLOR_NEUTRAL;
        corner_uv = source_face->uv3_flags.parts.uv3;
        packet->color.word = neutral_color;
        packet->uv3.halves.uv = corner_uv;
        SetPolyFT4((struct POLY_FT4 *)packet);
    } else {
        scratch->vertices[1].packed.xy = 0x40;
        scratch->vertices[0].packed.xy = 0;
        scratch->vertices[2].packed.xy = 0x400000;
        scratch->vertices[3].packed.xy = 0x400040;
        texture_config = &bright_terrain_sprite_part;
        texture_word = texture_config->tpage;
        packet->uv1.halves.attr = texture_word;
        texture_word = texture_config->clut;
        packet->uv0.halves.attr = texture_word;
        packet->uv2.bytes.u = texture_config->rect.u0;
        packet->uv0.bytes.u = packet->uv2.bytes.u;
        packet->uv3.bytes.u = texture_config->rect.u0 + texture_config->rect.width;
        packet->uv1.bytes.u = packet->uv3.bytes.u;
        packet->uv1.bytes.v = texture_config->rect.v0;
        packet->uv0.bytes.v = packet->uv1.bytes.v;
        packet->uv3.bytes.v = texture_config->rect.v0 + texture_config->rect.height;
        packet->uv2.bytes.v = packet->uv3.bytes.v;
        shade = ((u8)brightening_effect_fade_tick << 7) / 240;
        packet->color.c.r = shade;
        packet->color.c.b = shade;
        packet->color.c.g = shade;
        SetPolyFT4((struct POLY_FT4 *)packet);
    }
    RotTransPers4(&scratch->vertices[0].vector,
                  &scratch->vertices[1].vector,
                  &scratch->vertices[2].vector,
                  &scratch->vertices[3].vector,
                  &packet->xy0.word, &packet->xy1.word,
                  &packet->xy2.word, &packet->xy3.word,
                  &scratch->depth_cue, &scratch->gte_flag);

    packet->xy0.parts.x = translate_x(packet->xy0.parts.x, cell_rect->x);
    packet->xy2.parts.x = translate_x(packet->xy2.parts.x, cell_rect->x);
    packet->xy1.parts.x = translate_x(packet->xy1.parts.x, cell_rect->x);
    packet->xy3.parts.x = translate_x(packet->xy3.parts.x, cell_rect->x);
    packet->xy0.parts.y = translate_y(packet->xy0.parts.y, cell_rect->y, saved_y_offset);
    packet->xy1.parts.y = translate_y(packet->xy1.parts.y, cell_rect->y, saved_y_offset);
    packet->xy2.parts.y = translate_y(packet->xy2.parts.y, cell_rect->y, saved_y_offset);
    packet->xy3.parts.y = translate_y(packet->xy3.parts.y, cell_rect->y, saved_y_offset);
    AddPrim(scratch->ordering_table, packet);
    PopMatrix();
    packet++;
    game_work->draw_buffer->packetCursor = packet;
}

/* TerrainTileQuadBody.fade_phase selects the color ramp for a rotating tile fragment. */
enum TerrainQuadFadePhase {
    TERRAIN_QUAD_FADE_IN = 0, /* Brighten toward light gray, then choose a random velocity and rotation */
    TERRAIN_QUAD_FADE_OUT = 1, /* Dim the moving quad to black and release it when its ticks run out */
};

/* Rotate and move a quad, fade its color in and out, then mark it for removal. */
void update_rotating_fading_tile_quad(TerrainTileQuadBody *quad, ObjectPosition *position, SpriteFrameState *sprite) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    SVECTOR rotation;
    s16 ticks_left;
    s16 active_effects;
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

    scratch->vertices[0].vx = quad->vertices[0].xy.parts.x - position->x.w.i;
    scratch->vertices[1].vx = quad->vertices[1].xy.parts.x - position->x.w.i;
    scratch->vertices[2].vx = quad->vertices[2].xy.parts.x - position->x.w.i;
    scratch->vertices[3].vx = quad->vertices[3].xy.parts.x - position->x.w.i;
    scratch->vertices[0].vy = quad->vertices[0].xy.parts.y - position->y.w.i;
    scratch->vertices[1].vy = quad->vertices[1].xy.parts.y - position->y.w.i;
    scratch->vertices[2].vy = quad->vertices[2].xy.parts.y - position->y.w.i;
    scratch->vertices[3].vy = quad->vertices[3].xy.parts.y - position->y.w.i;
    scratch->vertices[0].vz = quad->vertices[0].z - position->z.w.i;
    scratch->vertices[1].vz = quad->vertices[1].z - position->z.w.i;
    update_count = terrain_effect_update_count;
    vertex_z = quad->vertices[2].z;
    center_z = position->z.w.i;
    terrain_effect_update_count = update_count + 1;
    scratch->vertices[2].vz = vertex_z - center_z;
    scratch->vertices[3].vz = quad->vertices[3].z - position->z.w.i;
    PushMatrix();
    rotation.vx = sprite->angle_x;
    rotation.vy = sprite->angle_y;
    rotation.vz = 0;
    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = ONE;
    scratch->matrix_50.t[0] = scratch->matrix_50.t[1] = scratch->matrix_50.t[2] = 0;
    RotMatrix(&rotation, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    RotTransSV(&scratch->vertices[0], &scratch->rotated[0].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[1], &scratch->rotated[1].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[2], &scratch->rotated[2].vector, &scratch->gte_flag);
    RotTransSV(&scratch->vertices[3], &scratch->rotated[3].vector, &scratch->gte_flag);
    PopMatrix();
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    quad->vertices[0].xy.parts.x = scratch->rotated[0].vector.vx + position->x.w.i;
    quad->vertices[1].xy.parts.x = scratch->rotated[1].vector.vx + position->x.w.i;
    quad->vertices[2].xy.parts.x = scratch->rotated[2].vector.vx + position->x.w.i;
    quad->vertices[3].xy.parts.x = scratch->rotated[3].vector.vx + position->x.w.i;
    quad->vertices[0].xy.parts.y = scratch->rotated[0].vector.vy + position->y.w.i;
    quad->vertices[1].xy.parts.y = scratch->rotated[1].vector.vy + position->y.w.i;
    quad->vertices[2].xy.parts.y = scratch->rotated[2].vector.vy + position->y.w.i;
    quad->vertices[3].xy.parts.y = scratch->rotated[3].vector.vy + position->y.w.i;
    quad->vertices[0].z = scratch->rotated[0].vector.vz + position->z.w.i;
    quad->vertices[1].z = scratch->rotated[1].vector.vz + position->z.w.i;
    quad->vertices[2].z = scratch->rotated[2].vector.vz + position->z.w.i;
    quad->vertices[3].z = scratch->rotated[3].vector.vz + position->z.w.i;
    if (quad->fade_phase == TERRAIN_QUAD_FADE_IN) {
        fade_in_red = sprite->color.c.r;
        sprite->color.c.r = fade_in_red + ((0xC0 - fade_in_red) / quad->ticks_left);
        fade_in_green = sprite->color.c.g;
        ticks_left = quad->ticks_left;
        fade_in_blue = sprite->color.c.b;
        sprite->color.c.g = fade_in_green + ((0xC0 - fade_in_green) / ticks_left);
        blue_step = (0xC0 - fade_in_blue) / quad->ticks_left;
        sprite->color.c.b = fade_in_blue + blue_step;
        quad->ticks_left--;
        if (quad->ticks_left <= 0) {
            position->velocity_x.v = ((rand() & 0x1F) - 0x10) << 16;
            position->velocity_y.v = ((rand() & 0x1F) - 0x10) << 16;
            position->velocity_z.v = ((rand() & 0x3F) - 0x20) << 16;
            sprite->angle_x = (rand() & 0x3FF) - 0x200;
            sprite->angle_y = (rand() & 0x3FF) - 0x200;
            quad->ticks_left = 16;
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
            active_effects = brightening_effect_quad_refs;
            if (active_effects != MT_BURN_TILES_DONE) {
                effect_count = brightening_effect_quad_refs - 1;
                brightening_effect_quad_refs = effect_count;
                if (effect_count == MT_BURN_COUNT_BIAS) {
                    brightening_effect_quad_refs = MT_BURN_TILES_DONE;
                }
            }
            NODE_MARK_REMOVE(quad);
        }
    }
}

/* Project a textured quad and queue it with semitransparency when its depth is in range. */
s32 project_and_queue_semitransparent_quad(TerrainTileQuadBody *quad, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite) {
    PackedShadedQuadScratch *scratch;
    TerrainQuadPacket *packet;
    SpritePartTexture *texture;
    TerrainQuadPacket *draw_packet;
    ObjectNodeHeader *link;
    u32 depth;
    GpuContext **draw_buffer_slot;
    u32 xy3;
    u16 z0;
    u16 z;

    draw_buffer_slot = &g_game_work.draw_buffer;
    packet = (*draw_buffer_slot)->packetCursor;
    scratch = PACKED_SHADED_QUAD_SCRATCH;
    scratch->ordering_table = &(*draw_buffer_slot)->orderTag[GPU_ORDER_DEPTH_BASE];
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
        depth = RotTransPers4(&scratch->vertices[0].vector, &scratch->vertices[1].vector, &scratch->vertices[2].vector,
                              &scratch->vertices[3].vector, &packet->xy0.word, &packet->xy1.word, &packet->xy2.word,
                              &packet->xy3.word, &scratch->depth_cue, &scratch->gte_flag) -
                8;
        scratch->ot_index = depth;
        if (depth < GPU_ORDER_DEPTH_COUNT) {
            packet->uv0.bytes.u = packet->uv2.bytes.u = texture->rect.u0;
            packet->uv1.bytes.u = packet->uv3.bytes.u = texture->rect.u0 + texture->rect.width;
            packet->uv0.bytes.v = packet->uv1.bytes.v = texture->rect.v0;
            packet->uv2.bytes.v = packet->uv3.bytes.v = texture->rect.v0 + texture->rect.height;
            packet->uv1.halves.attr = texture->tpage;
            packet->color.word = sprite->color.word;
            SetPolyFT4((struct POLY_FT4 *)packet);
            draw_packet = packet;
            packet->color.c.cd |= GPU_CODE_SEMI_TRANS;
            packet++;
            AddPrim(scratch->ordering_table + scratch->ot_index, draw_packet);
        }
        link = NODE_HEADER(quad)->chain_next;
        if (link == NULL) {
            break;
        }
        quad = NODE_BODY(link);
        sprite = link->sprite;
    }
    (*draw_buffer_slot)->packetCursor = packet;
    return 0;
}

   /* Creates a terrain tile quad using grid heights and the supplied origin. */
void create_terrain_tile_quad(s16 tile_x, s16 tile_y, ObjectPosition *origin) {
    s16 texture_v;
    ObjectNodeHeader *object;
    TerrainTileQuadBody *quad;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    s16 row;
    s32 column;
    s32 line;

    object = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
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
        x_offset = (column - MT_BURN_CENTER_TILE) << TILE_SHIFT;
        line = (s16)tile_y;
        y_offset = (line - MT_BURN_CENTER_TILE) << TILE_SHIFT;
        position = object->position;
        x = origin->x.w.i + x_offset;
        y = origin->y.w.i + y_offset;
        z = ((terrain_effect_height_grid[line][column] + terrain_effect_height_grid[line][column + 1] +
              terrain_effect_height_grid[line + 1][column] + terrain_effect_height_grid[line + 1][column + 1]) >>
             2) +
            origin->z.w.i;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        sprite = object->sprite;
        quad = NODE_BODY(object);
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        quad->vertices[0].xy.parts.x = quad->vertices[2].xy.parts.x = origin->x.w.i + x_offset - TILE_SIZE / 2;
        quad->vertices[1].xy.parts.x = quad->vertices[3].xy.parts.x =
            origin->x.w.i + ((column - 2) << TILE_SHIFT) - TILE_SIZE / 2;
        quad->vertices[0].xy.parts.y = quad->vertices[1].xy.parts.y = origin->y.w.i + y_offset - TILE_SIZE / 2;
        quad->vertices[2].xy.parts.y = quad->vertices[3].xy.parts.y =
            origin->y.w.i + ((line - 2) << TILE_SHIFT) - TILE_SIZE / 2;
        quad->vertices[0].z = origin->z.w.i + terrain_effect_height_grid[line][column];
        quad->vertices[1].z = origin->z.w.i + terrain_effect_height_grid[line][column + 1];
        quad->vertices[2].z = origin->z.w.i + terrain_effect_height_grid[line + 1][column];
        quad->vertices[3].z = origin->z.w.i + terrain_effect_height_grid[line + 1][column + 1];
        *(u32 *)&quad->part = TILE_PART_HEAD;
        quad->part.tpage = 0x13D;
        quad->part.rect.u0 = column * MT_BURN_CELL_TEXELS;
        texture_v = line * MT_BURN_CELL_TEXELS - 128;
        quad->part.rect.v0 = texture_v;
        quad->part.rect.width = column == MT_BURN_LAST_TILE ? MT_BURN_EDGE_TEXELS : MT_BURN_CELL_TEXELS;
        quad->part.rect.height = row == MT_BURN_LAST_TILE ? MT_BURN_EDGE_TEXELS : MT_BURN_CELL_TEXELS;
        sprite->source = &quad->part;
        quad->ticks_left = 8;
        brightening_effect_quad_refs++;
    }
}

/* FlashTransitionBody.trail_index selects the flash that starts the terrain grid. */
enum MtBurnTrailIndex {
    MT_BURN_GRID_TRIGGER_INDEX = 0, /* Keep the first flash alive to start the tile grid after a short delay */
    /* Place the extra large flash at the same interpolation endpoint as the last small flash */
    MT_BURN_TRAIL_END_INDEX = 7,
};

enum MtBurnFlashPhase {
    MT_FLASH_ATTACH = 0,
    MT_FLASH_TRAVEL = 1,
    MT_FLASH_FADE = 2,
    MT_FLASH_WAIT_GRID = 3,
};

/* Moves a point
 * toward the actor's
 * sprite offset,
 * flashes and fades
 * it, then may
 * create a tile
 * grid ahead.
 * After the fade only the first sprite goes on: it
 * waits four ticks and creates the tile grid. */
void update_flash_trail_and_start_tile_grid(FlashTransitionBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    SVECTOR position_offset;
    SVECTOR point;
    s32 distance;
    s32 current_coord;
    s16 smoothed_coord;
    u16 delay;

    terrain_effect_update_count++;

    switch (body->phase) {
    case MT_FLASH_ATTACH: {
        s32 direction;

        point.vx = view_reference_entity.x.w.i;
        point.vy = view_reference_entity.y.w.i;
        point.vz = dungeon_player_actor->actor.creature.ground_height - 80;
        direction = VIEW_DIRECTION(dungeon_player_actor->actor.creature.facing);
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
    case MT_FLASH_TRAVEL:
        current_coord = body->x;
        position->velocity_x.w.i += (current_coord + (body->target_x - current_coord) / 8 * (body->trail_index + 1) -
                                     position->velocity_x.w.i) /
                                    body->ticks_left;
        current_coord = body->y;
        position->velocity_y.w.i += (current_coord + (body->target_y - current_coord) / 8 * (body->trail_index + 1) -
                                     position->velocity_y.w.i) /
                                    body->ticks_left;
        current_coord = body->z;
        distance = body->target_z - current_coord;
        position->velocity_z.w.i +=
            (current_coord + distance / 8 * (body->trail_index + 1) - position->velocity_z.w.i) / body->ticks_left;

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
        delay = 5;
        body->ticks_left = delay;
        body->phase++;
        return;

    case MT_FLASH_FADE:
        sprite->color.c.r -= sprite->color.c.r / body->ticks_left;
        body->ticks_left--;
        if (body->ticks_left > 0) {
            return;
        }
        if (body->trail_index == MT_BURN_GRID_TRIGGER_INDEX) {
            sprite->color.c.r = 0;
            delay = 4;
            body->grid_delay = delay;
            body->phase++;
            return;
        }
        NODE_MARK_REMOVE(body);
        return;

    case MT_FLASH_WAIT_GRID: {
        s32 direction;
        SpriteFrameState *reference_sprite;

        reference_sprite = &reference_tile_object;
        get_sprite_attachment_offset(reference_sprite->source, reference_sprite, &point, 0);
        body->grid_delay--;
        if (body->grid_delay > 0) {
            return;
        }
        direction = FACING_DIRECTION(dungeon_player_actor->actor.creature.facing);
        create_animated_tile_grid(
            ((reference_sprite->tile_x + (dir_step_x[direction] * 4)) << TILE_SHIFT) + TILE_SIZE / 2,
            ((reference_sprite->tile_y + (dir_step_y[direction] * 4)) << TILE_SHIFT) + TILE_SIZE / 2,
            dungeon_player_actor->actor.creature.ground_height);
        NODE_MARK_REMOVE(body);
        return;
    }
    }
}

/* Try to start nine flash trail sprites at the supplied position. Give the last slot half scale and the others
 * one-eighth scale. */
struct ObjectNodeHeader *create_flash_trail_sprites(ObjectPosition *position) {
    s32 slot;
    void (*object_handler)();
    s32 *sprite_source;
    s32 last_slot;
    ObjectNodeHeader *object;
    s16 slot_offset;
    s16 red;
    u16 scale;
    u16 pos_x;
    u16 pos_y;
    u16 pos_z;
    SpriteFrameState *sprite;
    FlashTransitionBody *body;
    ObjectPosition *positions;

    slot = 0;
    object_handler = update_flash_trail_and_start_tile_grid;
    sprite_source = &bright_effect_sprite_source;
    last_slot = 8;
    while (slot < MT_BURN_TRAIL_SLOTS) {
        object = alloc_flagged_object_node(NODE_SPRITE);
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
            sprite = object->sprite;
            sprite->source = sprite_source;
            if (slot != last_slot) {
                sprite->scale_y = ONE / 8;
            } else {
                sprite->scale_y = ONE / 2;
            }
            slot_offset = (last_slot - slot) * 4;
            red = -0x80 - slot_offset;
            scale = sprite->scale_y;
            sprite->color.c.r = red;
            sprite->scale_x = scale;
            body->trail_index = slot;
            if (slot == last_slot) {
                body->trail_index = MT_BURN_TRAIL_END_INDEX;
            }
            body->ticks_left = last_slot;
        }
        slot += 1;
    }
    return object;
}
