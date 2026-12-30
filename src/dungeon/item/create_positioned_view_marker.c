#include "dungeon/effect/shaded_quad_scratch.h"
#include "shared/vec3s.h"
#include "slus/stream_cue.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "common.h"
#include "shared/scratchpad.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/audio_commands.h"
#include "shared/game_state.h"
#include "shared/sound_state.h"
#include "shared/entity_height_offsets.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "sdk/abs.h"
#include "sdk/rand.h"
/* Dungeon tile actions, map boundary updates, actor transitions, and linked particle effects. */
#include "shared/sprite_frame_state.h"
#include "slus.h"

#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "modules/dungeon_ovl_7ce800.h"
#include "shared/monster_ids.h"
#include "dungeon/item.h"
#include "dungeon/item/slot_view_marker.h"
#include "dungeon/player.h"
#include "engine/cd.h"
#include "engine/cd/cd_command_queue.h"
#include "dungeon/level.h"
#include "dungeon/system.h"
#include "dungeon/player/object.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "dungeon/actor/spell_effect_cache_data.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/runtime_dispatch.h"
#include "shared/sys_flags.h"
#include "dungeon/data.h"
#include "shared/record_ptrs.h"
#include "shared/entity_objects.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "dungeon/item/converging_color_particle.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/item/owner_attached_color_effect.h"
#include "dungeon/effect/screen.h"
#include "shared/dir_step.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "shared/action_log_codes.h"
#include "shared/disc_layout.h"
#include "dungeon/monster/kewne_uncached.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/effect.h"

/* Advances sprite animation and textures for the third argument, leaving the first two unused. */
void animate_view_marker_sprite(ObjectNodeHeader *unused_first, ObjectPosition *unused_position,
                                SpriteFrameState *sprite) {
    advance_sprite_animation_and_textures(sprite);
}

/* Creates and initializes an object at the given coordinates with adjusted height. */
void create_positioned_view_marker(s16 x, s16 y) {
    SpriteFrameState *render_state;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    u32 tint;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_SPRITE_4);
    if (object != NULL) {
        object->update_callback = animate_view_marker_sprite;
        register_node(object, project_sprite_chain);
        render_state = object->sprite;
        tint = g_game_work.view.tint.word;
        render_state->scale_x = render_state->scale_y = ONE;
        render_state->color.word = tint;
        select_record_entry_and_value(render_state, ribbon_sprite_entries, 0);
        render_state->tpage_abr = BLEND_ADD;
        render_state->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        /* BYTES: with x and y passed plain, the masked values take two more saved registers. */
        position->z.w.i = sample_terrain_surface_height(x & 0xFFFF, y & 0xFFFF, TERRAIN_FROM_TOP) - 8;
    }
}

/* Byte size and final action log index of the door transition script. */
enum MarkerScriptSize {
    MARKER_SCRIPT_END_INDEX = 4, /* Set the final script index and wait for the playback cursor to reach it */
    MARKER_SCRIPT_BYTES = 10, /* Copy the complete door script into the action log */
};

/* SlotViewMarkerBody.slot selects one of the two tower door leaves. */
enum MarkerSlot {
    MARKER_CUE_SLOT = 0, /* Only this leaf seeks and plays the tower door sound */
    MARKER_OPPOSITE_SLOT = 1, /* The opposite leaf rests half a turn away and starts each reverse scan */
};

/* SlotViewMarkerBody.state controls door rotation, sound and shaking. */
enum MarkerState {
    MARKER_IDLE = 0, /* At rest, until the player has passed the doorway */
    MARKER_WAIT_CD = 1, /* Wait for the CD queue to empty before playing the lead cue and turning */
    MARKER_WAIT_RETURN_CD = 2, /* Wait for the CD queue before turning back to the rest angle */
    MARKER_TURN = 3, /* Move toward the target angle and wait for the script and any first-visit sound */
    MARKER_SEEK_AND_SHAKE = 4, /* Seek the door cue and start shaking before the return turn */
    MARKER_SNAP_QUARTER_TURN = 17, /* Set the target and mesh to a quarter turn immediately, then idle */
    MARKER_RETURN_FAST = 20, /* Select the rest angle without starting a new seek or shake */
};

/* Turns and shakes the marker, with slot zero handling the CD cues. If it stops off its rest angle and the player's
 * tile Y is below 61, starts the return turn and blocks tile (31, 62). */
void update_view_marker_turn_and_block_cell(SlotViewMarkerBody *body, ObjectPosition *position, LitMeshSprite *mesh) {
    GameWork *work = &g_game_work;
    MapGrid *map = &work->map;
    DungeonGenerationCell *cells = map->cells;
    GameState *game;
    s32 height;

    switch (body->state) {
    case MARKER_WAIT_CD:
    case MARKER_WAIT_RETURN_CD:
        if (get_cd_command_queue_depth() != 0) {
            return;
        }
        if (body->slot == MARKER_CUE_SLOT) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        }
        body->state = MARKER_TURN;
        break;
    case MARKER_SNAP_QUARTER_TURN:
        body->target_angle = ANGLE_QUARTER_TURN;
        mesh->rotation[2] = body->target_angle;
        body->state = MARKER_IDLE;
        break;
    case MARKER_TURN:
        if (body->turn_steps > 0) {
            mesh->rotation[2] += (body->target_angle - mesh->rotation[2]) / body->turn_steps;
        }
        body->turn_steps--;
        game = GAME_STATE;
        if (game->log.head.cursor < MARKER_SCRIPT_END_INDEX) {
            if (body->turn_steps < 0) {
                body->turn_steps = 0;
            }
            break;
        }
        if (game->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
            g_dungeon_status.activity_counts.parts.pending_action_count = 1;
        }
        if (body->turn_steps > 0) {
            break;
        }
        if (game->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != 0) {
                body->turn_steps = 0;
                break;
            }
            if (game->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
                g_dungeon_status.activity_counts.parts.pending_action_count = 0;
            }
        }
        mesh->rotation[2] = body->target_angle;
        body->state = MARKER_IDLE;
        break;
    case MARKER_SEEK_AND_SHAKE:
        if (body->slot == MARKER_CUE_SLOT) {
            sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_DOOR_FROM, TOWER_SOUND_DOOR_TO);
            Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        }
        body->turn_steps = 96;
        body->shake_timer = 96;
        /* fallthrough */
    case MARKER_RETURN_FAST:
        body->state = MARKER_WAIT_RETURN_CD;
        body->target_angle = body->rest_angle;
        break;
    }
    if (body->shake_timer != 0) {
        body->shake_timer--;
        height = position->z.w.i;
        if (body->shake_timer & 1) {
            position->z.w.i = height + 1;
        } else {
            position->z.w.i = height - 1;
        }
        if (body->shake_timer == 0) {
            position->z.w.i = body->base_z;
        }
    }
    if (body->state != MARKER_IDLE) {
        return;
    }
    if (reference_tile_object.tile_y >= 61) {
        return;
    }
    if (body->target_angle == body->rest_angle) {
        return;
    }
    body->state = MARKER_SEEK_AND_SHAKE;
    cells[(62 << map->shiftX) + 31].flags |= TILE_BLOCKED;
}

const PackedDirectionOffsets dungeon_7ce800_directions = {{
    {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}
}};

struct ObjectPosition;

/* LitMeshSprite.mesh_index used for both tower door leaves. */
#define MESH_TOWER_DOOR 0x70 /* Draw each rotating leaf of the tower entrance with this mesh */

/* Creates a turning lit mesh 192 above the ground at this point and stores it in its slot; the one of slot 1 is
 * turned half around. */
void create_slot_positioned_effect(s32 x, s32 y, s32 slot) {
    ObjectNodeHeader *object;
    LitMeshSprite *mesh;
    ObjectPosition *position;
    SlotViewMarkerBody *body;
    s16 height;
    s32 color;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_SPRITE_4);
    if (object != NULL) {
        object->update_callback = update_view_marker_turn_and_block_cell;
        register_node(object, draw_linked_lit_meshes);
        color = default_textured_quad_color[0];
        mesh = (LitMeshSprite *)object->sprite;
        mesh->scale[0] = mesh->scale[1] = mesh->scale[2] = ONE;
        mesh->depth_bias = 4;
        mesh->color.word = color;
        mesh->mesh_index = MESH_TOWER_DOOR;
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        height = sample_terrain_surface_height(x, y, TERRAIN_FROM_TOP) - 192;
        body = NODE_BODY(object);
        position->z.w.i = height;
        body->base_z = height;
        body->slot_copy = slot;
        if (slot != MARKER_CUE_SLOT) {
            mesh->rotation[2] = body->rest_angle = ANGLE_HALF_TURN;
        }
        view_marker_slots[slot] = body;
        body->slot = slot;
    }
}

/* At log repeat count 3, cursor 0, sets the turn state of both view markers and removes itself. */
void trigger_view_marker_rotation(MarkerTransitionBody *transition) {
    SlotViewMarkerBody **state_slot;
    SlotViewMarkerBody **state_table;
    SlotViewMarkerBody *marker;
    s16 state;
    s32 slot_index;
    DungeonGlobalStatus *dungeon_status;

    if (GAME_STATE->log.head.repeat == 3 && GAME_STATE->log.head.cursor == 0) {
        slot_index = MARKER_OPPOSITE_SLOT;
        dungeon_status = &g_dungeon_status;
        state_table = view_marker_slots;
        state_slot = state_table + MARKER_OPPOSITE_SLOT;
        while (slot_index >= 0) {
            marker = *state_slot;
            if (marker != NULL) {
                state = MARKER_SEEK_AND_SHAKE;
                if (dungeon_status->flags & TURN_FAST) {
                    state = MARKER_RETURN_FAST;
                }
                marker->state = state;
            }
            slot_index -= 1;
            state_slot -= 1;
        }
        NODE_MARK_REMOVE(transition);
    }
}

/* Starts the marker turn: puts both markers in state 17, sets up the scripted log and blocks three map cells. */
void start_view_marker_transition(void) {
    SlotViewMarkerBody **state_slot;
    SlotViewMarkerBody *marker;
    DungeonGenerationCell *cells;
    s32 index;
    GameWork *world_state;
    MapGrid *map_grid;
    RuntimeDispatchState *dispatch;
    SlotViewMarkerBody **state_table;
    s32 state_code;
    ObjectNodeHeader *effect;

    world_state = &g_game_work;
    map_grid = &world_state->map;
    cells = world_state->map.cells;
    index = MARKER_OPPOSITE_SLOT;
    state_code = MARKER_SNAP_QUARTER_TURN;
    state_table = view_marker_slots;
    state_slot = state_table + MARKER_OPPOSITE_SLOT;
    dispatch = &runtime_dispatch_state;
    dispatch->spawn_x = 31;
    dispatch->spawn_y = 62;
    dispatch->entry_flags |= 1;
    do {
        marker = *state_slot;
        if (marker != NULL) {
            marker->state = state_code;
        }
        index -= 1;
        state_slot -= 1;
    } while (index >= 0);
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (effect != NULL) {
        GameState *game;
        MarkerTransitionBody *transition = NODE_BODY(effect);

        effect->update_callback = trigger_view_marker_rotation;
        transition->transition_parameter = 0x38;
        game = GAME_STATE;
        if (!(game->log.head.flags & LOG_PLAYBACK)) {
            __builtin_memcpy(game->log.entries, view_marker_transition_log_script, MARKER_SCRIPT_BYTES);
            game->log.head.cursor = 0;
            game->log.head.repeat = 0;
            game->log.head.write_index = MARKER_SCRIPT_END_INDEX;
            game->log.head.flags |= LOG_PLAYBACK;
        }
    }
    for (index = 30; index < 33; index++) {
        cells[index + (62 << map_grid->shiftX)].flags |= TILE_BLOCKED;
    }
}

/* Lets every Selfi on the floor know that the next scene is due, and puts the reference tile at column 31. */
void mark_selfi_actors(void) {
    void *first_entity;
    ActorRecord *entity;

    entity = &dungeon_player_actor->actor;
    first_entity = entity;
    do {
        if (entity->creature.species == MONSTER_SELFI) {
            entity->creature.property_flags |= ACTOR_EVENT_PENDING;
        }
        entity = NODE_BODY(entity->creature.next_actor_header);
    } while (entity != first_entity);
    reference_tile_object.tile_x = 31;
}

/* The mode of lift_scripted_map_boundary. */
enum BoundaryLiftMode {
    /* Leave the boundary in place while the reference tile is outside the two trigger positions */
    BOUNDARY_LIFT_NONE = 0,
    BOUNDARY_LIFT_RIGHT = 1, /* The right trigger at (32, 36) starts playback at entry 0 and opens the boundary */
    BOUNDARY_LIFT_LEFT = 2, /* The left trigger at (31, 36) starts playback at entry 1 and opens the boundary */
};

/* Lift the scripted boundary: pick the mode from the reference tile position, unblock the listed tiles and remove the
 * owner. */
void lift_scripted_map_boundary(void *body) {
    MapGrid *map = &scene_geometry;
    DungeonGenerationCell *cells = map->cells;
    GameState *game;
    ActorRecord *player;
    ActorRecord *familiar;
    s16 mode = BOUNDARY_LIFT_NONE;
    s32 i;
    s32 row;

    if (!(g_dungeon_status.flags & TURN_COUNT_DUE)) {
        return;
    }
    if (dungeon_player_actor->actor.creature.property_flags & ACTOR_MOTION_HELD) {
        return;
    }
    if (reference_tile_object.tile_y != 36) {
        return;
    }
    if (reference_tile_object.tile_x == 31) {
        mode = BOUNDARY_LIFT_LEFT;
    } else if (reference_tile_object.tile_x == 32) {
        mode = BOUNDARY_LIFT_RIGHT;
    }
    if (mode == BOUNDARY_LIFT_NONE) {
        return;
    }

    clear_player_linked_action_flags();
    __builtin_memcpy(GAME_STATE->log.entries, map_boundary_lift_timed_sequence,
                     sizeof(map_boundary_lift_timed_sequence));
    game = GAME_STATE;
    game->log.head.cursor = mode - 1;
    game->log.head.repeat = 0;
    game->log.head.write_index = 0;
    game->log.head.flags |= LOG_PLAYBACK;

    cells[(35 << map->shiftX) + 31].flags &= ~TILE_BLOCKED;
    cells[(35 << map->shiftX) + 32].flags &= ~TILE_BLOCKED;

    for (i = 16; i < 29; i++) {
        cells[i + (17 << map->shiftX)].flags &= ~TILE_BLOCKED;
    }

    for (i = 35; i < 48; i++) {
        cells[i + (17 << map->shiftX)].flags &= ~TILE_BLOCKED;
    }

    for (row = 18; row < 32; row++) {
        cells[(row << map->shiftX) + 16].flags &= ~TILE_BLOCKED;
        cells[(row << map->shiftX) + 47].flags &= ~TILE_BLOCKED;
    }

    for (i = 16; i < 48; i++) {
        cells[i + (32 << map->shiftX)].flags &= ~TILE_BLOCKED;
        cells[i + (33 << map->shiftX)].flags &= ~TILE_BLOCKED;
    }

    clear_scripted_boundary_cells();
    NODE_MARK_REMOVE(body);
    player = primary_actor_record;
    for (i = 0; i < 2; i++) {
        familiar = player->tail.player.familiars[i];
        if (familiar != NULL) {
            familiar->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
    scripted_boundary_active = 0;
}

/* Set the new object's update callback to lift_scripted_map_boundary. */
void create_boundary_lift_updater(void) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);
    node->update_callback = lift_scripted_map_boundary;
}

/* Mark fixed dungeon cells and initialize global coordinates and flags. */
void mark_scripted_map_boundary(void) {
    MapGrid *dungeon;
    DungeonGenerationCell *cells;
    RuntimeDispatchState *dispatch;
    s32 coord;

    dungeon = &g_game_work.map;
    cells = dungeon->cells;

    for (coord = 16; coord < 29; coord++) {
        cells[coord + (17 << dungeon->shiftX)].flags |= TILE_BLOCKED;
    }

    for (coord = 35; coord < 48; coord++) {
        cells[coord + (17 << dungeon->shiftX)].flags |= TILE_BLOCKED;
    }

    for (coord = 18; coord < 32; coord++) {
        cells[(coord << dungeon->shiftX) + 16].flags |= TILE_BLOCKED;
        cells[(coord << dungeon->shiftX) + 47].flags |= TILE_BLOCKED;
    }

    for (coord = 16; coord < 48; coord++) {
        cells[coord + (32 << dungeon->shiftX)].flags |= TILE_BLOCKED;
        cells[coord + (33 << dungeon->shiftX)].flags |= TILE_BLOCKED;
    }

    cells[(35 << dungeon->shiftX) + 31].flags |= TILE_BLOCKED;
    cells[(35 << dungeon->shiftX) + 32].flags |= TILE_BLOCKED;

    mark_scripted_boundary_cells();

    dispatch = &runtime_dispatch_state;
    dispatch->spawn_x = 31;
    dispatch->spawn_y = 57;
    scripted_boundary_active = 1;
    dispatch->entry_flags |= 1;
    dungeon_floor_flags |= FLOOR_NO_SPAWNS;
}

/* Returns the direction from the given position toward the player, or 9 when they coincide. */
s32 get_direction_to_player(ObjectPosition *target) {
    if (view_reference_entity.x.w.i == target->x.w.i && view_reference_entity.y.w.i == target->y.w.i) {
        return MAP_DIR_COINCIDENT;
    }

    if (view_reference_entity.x.w.i < target->x.w.i) {
        if (view_reference_entity.y.w.i < target->y.w.i) {
            return MAP_DIR_NEG_X_NEG_Y;
        }
        if (target->y.w.i < view_reference_entity.y.w.i) {
            return MAP_DIR_NEG_X_POS_Y;
        }
        return MAP_DIR_NEG_X;
    }

    if (target->x.w.i < view_reference_entity.x.w.i) {
        if (view_reference_entity.y.w.i < target->y.w.i) {
            return MAP_DIR_POS_X_NEG_Y;
        }
        return target->y.w.i < view_reference_entity.y.w.i;
    }

    if (view_reference_entity.y.w.i >= target->y.w.i) {
        return (target->y.w.i < view_reference_entity.y.w.i) * MAP_DIR_POS_Y;
    }
    return MAP_DIR_NEG_Y;
}
/* Return the base of the next Pulunpa in the ring, or null if absent. */
ObjectNodeHeader *find_pulunpa_in_ring(ActorRecord *entity) {
    ObjectNodeHeader *entity_base;
    ActorRecord *first_entity;
    ObjectNodeHeader *next_base;
    next_base = entity->creature.next_actor_header;
    first_entity = entity;
    entity = NODE_BODY(next_base);
    if (entity != first_entity) {
        s32 target_type = MONSTER_PULUNPA;
        do {
            entity_base = NODE_HEADER(entity);
            if (entity->creature.species == target_type) {
                return entity_base;
            }
            entity = NODE_BODY(entity->creature.next_actor_header);
        } while (entity != first_entity);
    }
    return NULL;
}

/* Advances particle levels and queues colored quads in the dungeon ordering table. */
s32 draw_linked_particle_effect_primitives(LinkedParticleEffectBody *body, ObjectPosition *position,
                                           SpriteFrameState *unused_sprite) {
    GpuContext *draw_buffer = g_game_work.draw_buffer;
    void *packet_cursor = draw_buffer->packetCursor;
    POLY_G4 *quad;
    GameWork *game_work = &g_game_work;
    SpriteQuadScratch *scratch;
    s16 particle_index = 0;
    s32 *depth_cue = &PACKED_SHADED_QUAD_SCRATCH->depth_cue;
    s32 *projection_flags;

    body->drawn_count = 0;
    scratch = SPRITE_SCRATCH;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    projection_flags = &PACKED_SHADED_QUAD_SCRATCH->gte_flag;
    scratch->position.vz = position->z.w.i;
    for (; particle_index < LINKED_PARTICLE_COUNT; particle_index++) {
        s16 random;
        s16 intensity;
        s8 level;
        s32 particle_offset;

        body->levels[particle_index] += 4;
        if (body->levels[particle_index] >= 48) {
            if (body->hold_levels != LINKED_PARTICLES_RECYCLE_LEVELS) {
                body->levels[particle_index] = 48;
                continue;
            }
            body->levels[particle_index] = 0;
        }
        particle_offset = particle_index;
        quad = packet_cursor;
        /* BYTES: Clearing the channels one by one adds stores. */
        *(u32 *)&quad->red0 = 0;
        *(u32 *)&quad->red1 = 0;
        scratch->vertices[0].vx = scratch->position.vx +
                                  ((rcos((particle_offset + (body->cycle << 6)) << 7) << 4) >> 11);
        scratch->vertices[1].vx = scratch->vertices[0].vx;
        scratch->vertices[0].vy = scratch->position.vy +
                                  ((rsin((particle_offset + (body->cycle << 6)) << 7) << 4) >> 11);
        scratch->vertices[1].vy = scratch->vertices[0].vy;
        scratch->vertices[0].vz = scratch->position.vz -
                                  body->levels[particle_offset] * 2;
        scratch->vertices[1].vz = scratch->vertices[0].vz + 64;

        random = rand();
        level = body->levels[particle_offset];
        if (level >= 33) {
            intensity = random / (level - 32);
        } else if (level < 16) {
            intensity = random / (16 - level);
        } else {
            intensity = random;
        }
        quad = packet_cursor;
        quad->red2 = (body->owner->creature.property_flags & ACTOR_ELEMENT_FIRE) ? intensity : 0;
        quad->red3 = quad->red2;
        quad->green2 = (body->owner->creature.property_flags & ACTOR_ELEMENT_WIND) ? intensity : 0;
        quad->green3 = quad->green2;
        quad->blue2 = (body->owner->creature.property_flags & ACTOR_ELEMENT_WATER) ? intensity : 0;
        quad->blue3 = quad->blue2;

        scratch->sort_depth = RotTransPers(&scratch->vertices[0], (s32 *)&quad->x0,
                                           depth_cue, projection_flags);
        quad = packet_cursor;
        /* BYTES: Copying x and y separately changes the loads of the point. */
        *(u32 *)&quad->x1 = *(u32 *)&quad->x0;
        quad->x1 += 4;
        scratch->sort_depth += RotTransPers(&scratch->vertices[1], (s32 *)&quad->x2,
                                            depth_cue, projection_flags);
        quad = packet_cursor;
        /* BYTES: Copying x and y separately changes the loads of the point. */
        *(u32 *)&quad->x3 = *(u32 *)&quad->x2;
        quad->x3 += 2;
        scratch->sort_depth >>= 1;
        quad = packet_cursor;
        setlen(quad, GPU_POLY_G4_LENGTH);
        quad->code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;
        AddPrim(scratch->ordering_table + scratch->sort_depth,
                packet_cursor);
        packet_cursor += sizeof(POLY_G4);
        SetDrawMode(packet_cursor, 0, GPU_DITHER_OFF, BLEND_ADD_QUARTER, NULL);
        AddPrim(scratch->ordering_table + scratch->sort_depth,
                packet_cursor);
        packet_cursor += DR_MODE_BYTES;
        body->drawn_count++;
    }
    game_work->draw_buffer->packetCursor = packet_cursor;
    return 0;
}

/* LinkedParticleEffectBody.state controls the particle controller update. */
enum LinkedParticleState {
    LINKED_PARTICLES_INIT = 0, /* Seed random levels and register the draw callback before the first update */
    LINKED_PARTICLES_RUN = 1, /* Advance the cycle and progress counter until no particles are drawn */
};

/* Sets random levels on the first update, advances the cycle and level count, and removes itself once nothing
 * was drawn. */
void update_linked_particle_effect_state(LinkedParticleEffectBody *body) {
    s16 state;
    s16 buf_index;

    state = body->state;
    if (state != LINKED_PARTICLES_INIT) {
        if (state != LINKED_PARTICLES_RUN) {
            return;
        }
    } else {
        for (buf_index = 0; buf_index < 0x40; buf_index++) {
            body->levels[buf_index] = rand() & 0x1F;
        }
        body->cycle = 0;
        body->hold_levels = LINKED_PARTICLES_RECYCLE_LEVELS;
        body->levels[LINKED_PROGRESS_INDEX] = 0;
        body->drawn_count = 1;
        register_node(NODE_HEADER(body), draw_linked_particle_effect_primitives);
        body->state++;
    }
    body->cycle++;
    if (body->cycle >= 0x11) {
        body->cycle = 0;
    }

    body->levels[LINKED_PROGRESS_INDEX]++;
    if (body->levels[LINKED_PROGRESS_INDEX] >= 0x41) {
        body->levels[LINKED_PROGRESS_INDEX] = 0x40;
        body->hold_levels = LINKED_PARTICLES_HOLD_LEVELS;
    }

    if (body->drawn_count == 0) {
        NODE_MARK_REMOVE(body);
    }
}
/* Initializes a linked object from the source record and invokes play_sound_if_enabled on success. */
void create_linked_particle_controller(ActorRecord *source_actor) {
    ObjectNodeHeader *linkedObject;
    LinkedParticleEffectBody *body;

    linkedObject = alloc_list_node(NODE_SPRITE, &NODE_HEADER(source_actor)->next);
    if (linkedObject != NULL) {
        linkedObject->update_callback = update_linked_particle_effect_state;
        body = NODE_BODY(linkedObject);
        body->owner = source_actor;
        linkedObject->position = NODE_HEADER(source_actor)->position;
        body->owner_facing = source_actor->creature.facing;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
    }
}

/* Advances position and selected color channels toward their targets and flags completion. */
void converge_particle_position_and_color(ConvergingColorParticleBody *transition, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    s32 color_bits;
    u8 next_level;

    position->x.w.i +=
        (transition->target_position->x.w.i - position->x.w.i) / transition->steps_left;
    position->y.w.i +=
        (transition->target_position->y.w.i - position->y.w.i) / transition->steps_left;
    position->z.w.i +=
        (transition->target_position->z.w.i - position->z.w.i) / transition->steps_left;
    color_bits = sprite->color.c.b | (sprite->color.c.r | sprite->color.c.g);
    next_level = color_bits + ((0xC0 - color_bits) / transition->steps_left);
    if (transition->color_actor->creature.property_flags & ACTOR_ELEMENT_FIRE) {
        sprite->color.c.r = next_level;
    }
    if (transition->color_actor->creature.property_flags & ACTOR_ELEMENT_WATER) {
        sprite->color.c.b = next_level;
    }
    if (transition->color_actor->creature.property_flags & ACTOR_ELEMENT_WIND) {
        sprite->color.c.g = next_level;
    }
    transition->steps_left--;
    if (transition->steps_left <= 0) {
        NODE_MARK_REMOVE(transition);
    }
}

/* Spawns an effect near the origin with color channels selected by the source flags. */
void create_converging_color_particle(ObjectNodeHeader *list_head, ObjectPosition *origin, ActorRecord *actor) {
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    ConvergingColorParticleBody *effect_state;

    effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &list_head->next);
    if (effect != NULL) {
        effect->update_callback = converge_particle_position_and_color;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        position->x.w.i = (origin->x.w.i + (rand() & 0x3F)) - 0x20;
        position->y.w.i = (origin->y.w.i + (rand() & 0x3F)) - 0x20;
        position->z.w.i = (origin->z.w.i + (rand() & 0x3F)) - 0x20;
        sprite = effect->sprite;
        sprite->source = view_marker_sprite_data;
        if (actor->creature.property_flags & ACTOR_ELEMENT_FIRE) {
            sprite->color.c.r = 0x20;
        }
        if (actor->creature.property_flags & ACTOR_ELEMENT_WATER) {
            sprite->color.c.b = 0x20;
        }
        if (actor->creature.property_flags & ACTOR_ELEMENT_WIND) {
            sprite->color.c.g = 0x20;
        }
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->depth_bias = 8;
        effect_state = NODE_BODY(effect);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_state->steps_left = 0x10;
        effect_state->color_actor = actor;
        effect_state->target_position = origin;
    }
}

/* OwnerAttachedColorBody.phase controls the elemental glow on the owner. */
enum OwnerColorPhase {
    OWNER_COLOR_BRIGHTEN = 0, /* Raise the elemental channels toward 192 and emit converging particles */
    OWNER_COLOR_FADE = 1, /* Fade the glow over eight ticks and remove it */
};

/* Position the effect and fade its selected color channels in, then out. */
void update_owner_attached_color_effect(OwnerAttachedColorBody *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    ObjectNodeHeader *effect_base;
    Vec3s offset;
    ObjectPosition *source_pos;
    s32 intensity;

    offset.x = 0;
    offset.y = 0;
    offset.z = -entity_height_offsets[MONSTER_KEWNE] - 8;

    source_pos = NODE_HEADER(effect->owner)->position;
    position->x.w.i = source_pos->x.w.i;
    position->y.w.i = source_pos->y.w.i + offset.y;
    position->z.w.i = source_pos->z.w.i + offset.z;

    if (effect->phase == OWNER_COLOR_BRIGHTEN) {
        intensity = sprite->color.c.b | (sprite->color.c.r | sprite->color.c.g);
        intensity += (0xC0 - intensity) / effect->ticks_left;

        if (effect->owner->creature.property_flags & ACTOR_ELEMENT_FIRE) {
            sprite->color.c.r = intensity;
        }
        if (effect->owner->creature.property_flags & ACTOR_ELEMENT_WIND) {
            sprite->color.c.g = intensity;
        }
        if (effect->owner->creature.property_flags & ACTOR_ELEMENT_WATER) {
            sprite->color.c.b = intensity;
        }

        effect_base = NODE_HEADER(effect);

        if (effect->ticks_left >= 8) {
            create_converging_color_particle(effect_base, position, effect->owner);
            create_converging_color_particle(effect_base, position, effect->owner);
            create_converging_color_particle(effect_base, position, effect->owner);
        }

        if (--effect->ticks_left <= 0) {
            effect->ticks_left = 8;
            effect->phase++;
            return;
        }
    } else {
        intensity = sprite->color.c.b | (sprite->color.c.r | sprite->color.c.g);
        intensity += -intensity / effect->ticks_left;

        if (effect->owner->creature.property_flags & ACTOR_ELEMENT_FIRE) {
            sprite->color.c.r = intensity;
        }
        if (effect->owner->creature.property_flags & ACTOR_ELEMENT_WIND) {
            sprite->color.c.g = intensity;
        }
        if (effect->owner->creature.property_flags & ACTOR_ELEMENT_WATER) {
            sprite->color.c.b = intensity;
        }

        if (--effect->ticks_left <= 0) {
            NODE_MARK_REMOVE(effect);
        }
    }
}

/* Creates a child object, initializes its state, and loads its graphics. */
void create_owner_attached_color_effect(ActorRecord *owner) {
    GpuRectBuffer texture_rect;
    s32 rect_origin;
    GpuRectBuffer *rect_ptr;
    ObjectNodeHeader *child;
    SpriteFrameState *render_state;
    OwnerAttachedColorBody *child_data;

    child = alloc_list_node(NODE_SPRITE, &NODE_HEADER(owner)->next);
    if (child != NULL) {
        child->update_callback = update_owner_attached_color_effect;
        register_node(child, project_sprite_chain);
        rect_origin = 0x01000340;
        rect_ptr = &texture_rect;
        render_state = child->sprite;
        render_state->source = owner_attached_color_effect_sprite_source;
        render_state->scale_x = ONE;
        render_state->scale_y = ONE / 2;
        child_data = NODE_BODY(child);
        child_data->owner = owner;
        child_data->owner_facing = owner->creature.facing;
        child_data->ticks_left = 48;
        texture_rect.words[1] = RECT_WORD(32, 32);
        texture_rect.words[0] = rect_origin;
        draw_textured_ellipse(owner_attached_color_effect_ellipse_parameters, rect_ptr, ELLIPSE_CLEAR_RECT,
                              ELLIPSE_OPAQUE);
    }
}

/* Updates position using decaying speed and sets completion flags when speed expires. */
void update_reverse_direction_particle(ReverseDirectionParticleBody *motion, ObjectPosition *position) {
    if (position->z.w.i < sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i + 2)) {
        position->x.v -= (dir_step_x[motion->direction] * motion->speed) << 11;
        position->y.v -= (dir_step_y[motion->direction] * motion->speed) << 11;
        position->z.v += (0xC0 - motion->speed) << 10;
    }

    motion->speed -= 8;
    if (motion->speed <= 0) {
        NODE_MARK_REMOVE(motion);
    }
}

/* Creates an effect at a randomized offset from the source and initializes its state. */
void create_reverse_direction_particle(ObjectNodeHeader *source, s16 direction, s32 color) {
    ReverseDirectionParticleBody *effect_state;
    ObjectNodeHeader *effect;
    SpriteFrameState *render_data;

    effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &source->next);
    if (effect != NULL) {
        effect->update_callback = update_reverse_direction_particle;
        register_node(effect, project_sprite_chain);
        effect->position->x.w.i =
            source->position->x.w.i + (rand() & 0x3F) - 0x20;
        effect->position->y.w.i =
            source->position->y.w.i + (rand() & 0x3F) - 0x20;
        effect->position->z.w.i =
            source->position->z.w.i + (rand() & 0x3F) - 0x20;
        render_data = effect->sprite;
        effect_state = NODE_BODY(effect);
        render_data->source = view_marker_sprite_data;
        render_data->scale_x = render_data->scale_y = ONE;
        render_data->color.word = color;
        render_data->depth_bias = 8;
        effect_state->direction = direction;
        effect_state->speed = (rand() & 0xFF) | 0x80;
    }
}

/* Starts Kewne's scripted talk: counts a pending action, marks a scripted scene and makes the next spell load its
 * code again. */
void begin_kewne_scripted_event(void) {
    ActorRecord *actor = NODE_BODY(active_action_object);

    actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
    spell_effect_selector_cache = SPELL_CACHE_INVALID;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    GAME_STATE->log.head.flags |= LOG_SCRIPTED_SCENE;
}

void fade_cd_audio_fast(void) {
    play_sound_if_enabled(AUDIO_FADE_CD_FAST);
}

/* Set the current entity state to three, decrement the counter, and clear the global and entity flags. */
void finish_kewne_scripted_event(void) {
    ActorRecord *entity = NODE_BODY(active_action_object);

    entity->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_ENDS;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    system_update_flags &= ~LOG_SCRIPTED_SCENE;
    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
}

/* ActorRecord.action_phase of the walk to a tile beside the player. */
enum ActorJoinPlayerPhase {
    ACTOR_JOIN_PLAYER_FIND_TILE = 0, /* look for a free tile and set the ticks */
    ACTOR_JOIN_PLAYER_WALK = 1, /* walk there */
    ACTOR_JOIN_PLAYER_ARRIVE = 2, /* stand on the tile */
    ACTOR_JOIN_PLAYER_SKIP = 0x63, /* it is already near */
};

/* Walks the actor to a tile beside the player that no enemy holds and that can be stood on, unless it is within two
 * tiles already, and moves its tile occupancy. */
s32 move_actor_beside_player(void) {
    PackedDirectionOffsets offsets = dungeon_7ce800_directions;
    u16 collision_flags;
    ObjectNodeHeader *node = active_action_object;
    ActorRecord *actor = NODE_BODY(node);
    ActorRecord *entity = actor;
    ObjectPosition *position = node->position;
    SpriteFrameState *sprite = node->sprite;
    s32 direction;
    s32 x;
    s32 y;
    s16 ground_height;

    switch (actor->action_phase) {
    case ACTOR_JOIN_PLAYER_FIND_TILE:
        if (abs(reference_tile_object.tile_x - sprite->tile_x) < 3 &&
            abs(reference_tile_object.tile_y - sprite->tile_y) < 3) {
            actor->action_phase = ACTOR_JOIN_PLAYER_SKIP;
            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_FACES_PLAYER;
            return 1;
        }

        actor->action_phase++;
        direction = get_direction_to_player(position);
        direction += DIRECTION_COUNT / 2;
        if (direction >= DIRECTION_COUNT) {
            direction -= DIRECTION_COUNT;
        }
        while (1) {
            get_offset_map_cell_value_and_flags(reference_tile_object.tile_x, reference_tile_object.tile_y,
                                                direction, &collision_flags);
            if (!(collision_flags & (TILE_OTHER_SIDE_COUNT_MASK | TILE_BLOCKED | TILE_HOVER_ONLY))) {
                actor->tail.scratch.join_player.tile_x = reference_tile_object.tile_x + offsets.pair[direction].x;
                actor->tail.scratch.join_player.tile_y = reference_tile_object.tile_y + offsets.pair[direction].y;
                if (is_position_blocked_or_without_floor(tile_center(actor->tail.scratch.join_player.tile_x),
                                                         tile_center(actor->tail.scratch.join_player.tile_y),
                                                         view_reference_entity.z.w.i) == 0) {
                    break;
                }
            }
            direction++;
            if (direction >= DIRECTION_COUNT) {
                direction = MAP_DIR_POS_X;
            }
        }

        x = abs(actor->tail.scratch.join_player.tile_x - sprite->tile_x);
        y = abs(actor->tail.scratch.join_player.tile_y - sprite->tile_y);
        actor->action_timer = x < y ? y * 4 : x * 4;
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                              (entity->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                  ? TILE_PLAYER_SIDE_COUNT_MASK
                                                  : TILE_OTHER_SIDE_COUNT_MASK);
        /* fall through */
    case ACTOR_JOIN_PLAYER_WALK:
        x = tile_center(actor->tail.scratch.join_player.tile_x);
        y = tile_center(actor->tail.scratch.join_player.tile_y);
        ground_height = sample_terrain_surface_height(x, y, TERRAIN_FROM_TOP);
        position->velocity_x.v = ((tile_center(actor->tail.scratch.join_player.tile_x) << 16) - position->x.v) /
                                 actor->action_timer;
        position->velocity_y.v = ((tile_center(actor->tail.scratch.join_player.tile_y) << 16) - position->y.v) /
                                 actor->action_timer;
        position->velocity_z.v = ((ground_height - entity->creature.ground_height) << 16) / actor->action_timer;
        entity->creature.ground_height += position->velocity_z.w.i;
        position->velocity_z.v = 0;
        if (position->velocity_x.v == 0) {
            direction = position->velocity_y.v > 0 ? MAP_DIR_POS_Y : MAP_DIR_NEG_Y;
        } else if (position->velocity_y.v == 0) {
            direction = position->velocity_x.v > 0 ? MAP_DIR_POS_X : MAP_DIR_NEG_X;
        } else if (position->velocity_x.v > 0) {
            direction = position->velocity_y.v > 0 ? MAP_DIR_POS_X_POS_Y : MAP_DIR_POS_X_NEG_Y;
        } else {
            direction = position->velocity_y.v > 0 ? MAP_DIR_NEG_X_POS_Y : MAP_DIR_NEG_X_NEG_Y;
        }
        entity->creature.facing = direction << DIRECTION_SHIFT;
        actor->action_timer--;
        if (actor->action_timer > 0) {
            return 0;
        }
        actor->action_phase++;
        break;

    case ACTOR_JOIN_PLAYER_ARRIVE:
        sprite->tile_x = actor->tail.scratch.join_player.tile_x;
        sprite->tile_y = actor->tail.scratch.join_player.tile_y;
        position->x.v = tile_center(sprite->tile_x) << 16;
        position->y.v = tile_center(sprite->tile_y) << 16;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        actor->creature.ground_height =
            sample_terrain_surface_height(position->x.w.i, position->y.w.i, TERRAIN_FROM_TOP);
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                         (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                             ? TILE_PLAYER_SIDE_COUNT_MASK
                                             : TILE_OTHER_SIDE_COUNT_MASK);
        actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_FACES_PLAYER;
        return 1;
    }
    return 0;
}

/* Clears the action timer and action phase of the actor of active_action_object. */
void reset_active_object_action(void) {
    ActorRecord *actor;

    actor = NODE_BODY(active_action_object);
    actor->action_timer = 0;
    actor->action_phase = 0;
}

/* Allocate and initialize an object at the center of the specified tile. */
void create_terrain_particle_emitter(s16 tile_x, s16 tile_y, s16 facing) {
    TerrainParticleEmitterBody *body;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(NODE_SPRITE);
    if (object != NULL) {
        object->update_callback = emit_scattered_animated_particles;
        register_node(object, draw_particle_emitter_quads);
        body = NODE_BODY(object);
        body->origin_x = tile_center(tile_x);
        body->origin_y = tile_center(tile_y);
        body->height = sample_terrain_surface_height(body->origin_x, body->origin_y, TERRAIN_FROM_TOP);
        body->facing = facing;
        body->tick_count = 0;
    }
}

/* Shared tint of the terrain emitter's animated particles and flame vertices. */
#define TERRAIN_FLAME_RGB 0xA0A0A0 /* Use the same gray for the scattered sprites and the bright end of the flame */

/* Spawn a particle near the emitter with randomized motion every other update. */
void emit_scattered_animated_particles(TerrainParticleEmitterBody *emitter) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *particle;
    void *source;

    emitter->tick_count++;
    if (emitter->tick_count & 1) {
        particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (particle != NULL) {
            particle->update_callback = move_sprite_until_animation_finishes;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            particle->position->x.w.i = emitter->origin_x + rand() % 48 - 24;
            particle->position->y.w.i = emitter->origin_y + rand() % 48 - 24;
            particle->position->z.w.i = emitter->height - (rand() & 7);
            particle->position->velocity_x.v = ((rand() & 0xFF) - 0x7F) << 10;
            particle->position->velocity_y.v = ((rand() & 0xFF) - 0x7F) << 10;
            sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->frame_entry = &scattered_particle_sprite_source;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            source = scattered_particle_sprite_source.source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = TERRAIN_FLAME_RGB;
            sprite->source = source;
        }
    }
}

/* Where the frame of the flame stands in its texture, for draw_particle_emitter_quads. */
enum FlameFrameLayout {
    FLAME_ROW_SHIFT = 2, /* Discard the two column bits to select the top or bottom row of flame frames */
    FLAME_COLUMN_MASK = 3, /* The low two frame bits select one of four texture columns */
    FLAME_FRAME_MASK = 7, /* The flame cycles through eight texture frames as the tick counter advances */
    FLAME_FRAME_SIZE = 32, /* Each flame frame spans 32 texels horizontally and vertically */
    /* The flame's upper vertices use the last V coordinate of the selected texture row, 223 or 255 */
    FLAME_V_END_OFFSET = 33,
    /* The flame's lower vertices use the first V coordinate of the selected texture row, 192 or 224 */
    FLAME_V_START_OFFSET = 64,
};

/* Builds and queues textured and shaded quads for an effect and advances to the next object. */
s32 draw_particle_emitter_quads(TerrainParticleEmitterBody *body, ObjectPosition *unused_position,
                                SpriteFrameState *unused_sprite) {
    ParticleFlameScratch *scratch = (ParticleFlameScratch *)0x1F800000;
    SVECTOR *corners = scratch->corners;
    SpriteColor *colors = scratch->colors;
    s32 *screen_xy = scratch->screen;
    GameWork *game_work = &g_game_work;
    TerrainParticleEmitterBody *effect;
    ObjectNodeHeader *next_node;
    ShadedTexturedQuad *flame;
    ProjectedShadedQuad *glow;
    DR_MODE *draw_mode;
    s32 pair_index_or_unused_out;
    s32 depth;
    s32 i;
    s32 texture_coord;
    s32 corner_point_or_left_u;
    SVECTOR *pair;
    SVECTOR *vertex;
    s32 x;
    s32 pair_start_or_origin_y;
    u32 frame_v_or_glow_color;

    do {
        effect = body;
        if ((effect->facing >> ANGLE_QUADRANT_SHIFT) & 1) {
            for (i = 0; i < 2; i++) {
                s32 height;

                pair = &corners[i * 2];
                pair_start_or_origin_y = i * 2;
                pair[0].vx = pair[1].vx = effect->origin_x;
                pair_index_or_unused_out = pair_start_or_origin_y;
                vertex = &pair[1];
                pair_start_or_origin_y = effect->origin_y;
                if (i < 2) {
                    vertex->vy = pair_start_or_origin_y - 32;
                } else {
                    vertex->vy = pair_start_or_origin_y + 32;
                }
                pair[0].vy = vertex->vy;
                height = effect->height;
                corners[pair_index_or_unused_out + 1].vz = height;
                corners[pair_index_or_unused_out].vz = height + effect->tick_count % 5 - 54;
            }
        } else {
            for (i = 0; i < FLAME_CORNER_COUNT; i += 2) {
                s32 height;

                vertex = &corners[i] + 1;
                x = effect->origin_x;
                if (i < 2) {
                    vertex->vx = x - 32;
                } else {
                    vertex->vx = x + 32;
                }
                corners[i].vx = vertex->vx;
                corners[i].vy = corners[i + 1].vy = effect->origin_y;
                height = effect->height;
                corners[i + 1].vz = height;
                corners[i].vz = height + effect->tick_count % 5 - 54;
            }
        }

        depth = 0;
        for (i = 0; i < FLAME_CORNER_COUNT; i++) {
            depth += RotTransPers(&corners[i], &screen_xy[i], &pair_index_or_unused_out, &pair_index_or_unused_out) - 8;
        }
        depth /= FLAME_CORNER_COUNT;

        flame = game_work->draw_buffer->packetCursor;
        game_work->draw_buffer->packetCursor = flame + 1;
        flame->color0.word = flame->color2.word = 0;
        flame->color1.word = flame->color3.word = TERRAIN_FLAME_RGB;
        SetPolyGT4(flame);
        SetSemiTrans(flame, GPU_SEMITRANS_ON);
        flame->uv1.halves.attr = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 640, 256);
        flame->uv0.halves.attr = GetClut(144, DUNGEON_EFFECT_CLUT_Y);
        corner_point_or_left_u = screen_xy[0];
        flame->xy0.word = corner_point_or_left_u;
        flame->xy1.word = screen_xy[1];
        flame->xy2.word = screen_xy[2];
        flame->xy3.word = screen_xy[3];

        frame_v_or_glow_color = (u16)effect->tick_count;
        frame_v_or_glow_color &= FLAME_FRAME_MASK;
        texture_coord = (frame_v_or_glow_color & FLAME_COLUMN_MASK) * FLAME_FRAME_SIZE;
        corner_point_or_left_u = texture_coord - 128;
        texture_coord -= 97;
        frame_v_or_glow_color >>= FLAME_ROW_SHIFT;
        frame_v_or_glow_color *= FLAME_FRAME_SIZE;
        flame->uv2.bytes.u = flame->uv3.bytes.u = texture_coord;
        texture_coord = frame_v_or_glow_color - FLAME_V_START_OFFSET;
        frame_v_or_glow_color -= FLAME_V_END_OFFSET;
        flame->uv1.bytes.v = flame->uv3.bytes.v = texture_coord;
        flame->uv0.bytes.u = flame->uv1.bytes.u = corner_point_or_left_u;
        flame->uv0.bytes.v = flame->uv2.bytes.v = frame_v_or_glow_color;

        if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], flame);
        }

        for (i = 3; i >= 0; i--) {
            x = effect->origin_x;
            if (i < 2) {
                corners[i].vx = x - 32;
            } else {
                corners[i].vx = x + 32;
            }
            pair_start_or_origin_y = effect->origin_y;
            if (i & 1) {
                corners[i].vy = pair_start_or_origin_y + 32;
            } else {
                corners[i].vy = pair_start_or_origin_y - 32;
            }
            corners[i].vz = effect->height;
            colors[i].c.r = colors[i].c.g = colors[i].c.b = ((u8)effect->tick_count & 3) * 8;
        }

        switch (effect->facing) {
        case 0:
            colors[0].word = colors[2].word = COLOR_NEUTRAL;
            corners[0].vy = corners[2].vy = effect->origin_y;
            break;
        case ANGLE_QUARTER_TURN:
            corners[2].vx = corners[3].vx = effect->origin_x;
            colors[2].word = colors[3].word = COLOR_NEUTRAL;
            break;
        case ANGLE_HALF_TURN:
            colors[1].word = colors[3].word = COLOR_NEUTRAL;
            corners[1].vy = corners[3].vy = effect->origin_y;
            break;
        case 3 * ANGLE_QUARTER_TURN:
            corners[0].vx = corners[1].vx = effect->origin_x;
            colors[0].word = colors[1].word = COLOR_NEUTRAL;
            break;
        }
        for (i = 3; i >= 0; i--) {
            RotTransPers(&corners[i], &screen_xy[i], &pair_index_or_unused_out, &pair_index_or_unused_out);
        }

        if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
            glow = game_work->draw_buffer->packetCursor;
            frame_v_or_glow_color = colors[0].word;
            game_work->draw_buffer->packetCursor = glow + 1;
            glow->color0.word = frame_v_or_glow_color;
            glow->color1.word = colors[1].word;
            glow->color2.word = colors[2].word;
            glow->color3.word = colors[3].word;
            SetPolyG4((POLY_G4 *)glow);
            SetSemiTrans(glow, GPU_SEMITRANS_ON);
            glow->xy0.word = screen_xy[0];
            glow->xy1.word = screen_xy[1];
            glow->xy2.word = screen_xy[2];
            glow->xy3.word = screen_xy[3];
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], glow);

            draw_mode = game_work->draw_buffer->packetCursor;
            game_work->draw_buffer->packetCursor = draw_mode + 1;
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], draw_mode);
        }

        next_node = NODE_HEADER(body)->chain_next;
        if (next_node == NULL) {
            break;
        }
        body = NODE_BODY(next_node);
    } while (1);

    return 0;
}

/* Advance motion and propagate update flags to the object and global state. */
void move_sprite_until_animation_finishes(u16 *object_data, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_HEADER(object_data)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
