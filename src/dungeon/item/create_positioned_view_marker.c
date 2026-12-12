#include "dungeon/effect/shaded_quad_scratch.h"
#include "slus/stream_cue.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/audio_commands.h"
#include "shared/game_state.h"
#include "shared/sound_state.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "sdk/abs.h"
#include "sdk/rand.h"
/* Dungeon tile actions, map boundary updates, actor transitions, and linked particle effects. */
#include "shared/sprite_frame_state.h"
#include "modules/dungeon_ovl_7ce800.h"
#include "shared/monster_ids.h"
#include "common.h"
#include "dungeon/item.h"
#include "dungeon/item/slot_view_marker.h"
#include "dungeon/player.h"
#include "engine/cd.h"
#include "modules/control_cd.h"
#include "dungeon/level.h"
#include "dungeon/system.h"
#include "dungeon/player/object.h"
#include "engine/entity.h"
#include "slus/data.h"

/* Advances sprite animation and textures for the third argument, leaving the first two unused. */
void animate_view_marker_sprite(ObjectNodeHeader *unused_first, ObjectPosition *unused_second, SpriteFrameState *value) {
    advance_sprite_animation_and_textures(value);
}
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"


/* Creates and initializes an object at the given coordinates with adjusted height. */
void create_positioned_view_marker(s16 x, s16 y) {
    SpriteFrameState *render_state;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    u32 render_config;

    object = allocate_flagged_object_node(0x16);
    if (object != NULL) {
        object->update_callback = animate_view_marker_sprite;
        register_node(object, project_sprite_chain);
        render_state = object->sprite;
        render_config = (u32) g_game_work.view.tint.word;
        render_state->scale_y = 0x1000;
        render_state->scale_x = 0x1000;
        render_state->color.word = render_config;
        select_record_entry_and_value(render_state, ribbon_sprite_entries, 0);
        render_state->tpage_abr = 0x20;
        render_state->flags = 0xC;
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = (s16) (sample_terrain_surface_height(x & 0xFFFF, y & 0xFFFF, -0x400) - 8);
    }
}
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"



void sound_set_cd_cue_parameters(int value_0, int value_1, int value_2, int value_3);
s32 read_sound_mode_blocking_status(s32 mode);

typedef struct S_807AE960_6 {
    u8 pad_00[0x4];
    u16 unk_04;
} S_807AE960_6;

/* Step the marker's turn state machine with its CD cues and shake its height; when it rests off its rest angle, restart the turn and flag a map cell. */
void update_view_marker_rotation(SlotViewMarkerBody *state, ObjectPosition *position, LitMeshSprite *target) {
    s16 steps;
    s32 dispatch_index;
    s16 remaining;
    s32 countdown;
    u16 countdown_u;
    s32 actor_pos;
    GameState *global;
    u32 cd_mode;
    s32 table_base;
    MapGrid *map_grid;
    GameWork *dungeon_data;
    S_807AE960_6 *entry;

    dungeon_data = &g_game_work;
    map_grid = &dungeon_data->map;
    table_base = ((s32)dungeon_data->map.cells);
    dispatch_index = (s16)(state->state - 1);
    switch (dispatch_index + 1) {
    case 1:
    case 2:
        if (get_cd_command_queue_depth() != 0) {
            return;
        }
        if (state->slot == 0) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        }
        state->state = 3;
        break;
    case 17:
        state->target_angle = 0x400;
        target->rotation[2] = (s16) (u16) state->target_angle;
        state->state = 0;
        break;
    case 3:
        steps = state->turn_steps;
        if (steps > 0) {
            target->rotation[2] = (s16) ((u16) target->rotation[2]
                + ((s32) (state->target_angle - (s16)target->rotation[2]) / steps));
        }
        remaining = (u16) state->turn_steps - 1;
        state->turn_steps = remaining;
        global = GAME_STATE;
        if (global->log.head.cursor < 4U) {
            if (remaining < 0) {
                state->turn_steps = 0;
            }
            break;
        }
        if (global->dungeon_mode_state == 1) {
            g_dungeon_status.activity_counts.parts.pending_action_count = 1;
        }
        if (state->turn_steps > 0) {
            break;
        }
        cd_mode = global->dungeon_mode_state;
        if (cd_mode == 1) {
            if (read_sound_mode_blocking_status(4) != 0) {
                state->turn_steps = 0;
                break;
            }
            if (global->dungeon_mode_state == cd_mode) {
                g_dungeon_status.activity_counts.parts.pending_action_count = 0;
            }
        }
        target->rotation[2] = (s16) (u16) state->target_angle;
        state->state = 0;
        break;
    case 4:
        if (state->slot == 0) {
            sound_set_cd_cue_parameters(0, cd_cue_base, 0x0600065E, 0x030008B6);
            Control_CD(0x15, read_stream_cue_start_offset(), 0);
        }
        state->turn_steps = 0x60;
        state->shake_timer = 0x60;
    case 20:
        state->state = 2U;
        state->target_angle = (s16) state->rest_angle;
        break;
    default:
        break;
    }
    countdown = state->shake_timer;
    countdown_u = (u16)state->shake_timer;
    if (countdown != 0) {
        countdown = countdown_u - 1;
        state->shake_timer = countdown;
        actor_pos = position->z.w.i;
        if (countdown & 1) {
            countdown = actor_pos + 1;
        } else {
            countdown = actor_pos - 1;
        }
        position->z.w.i = countdown;
        if (state->shake_timer == 0) {
            position->z.w.i = state->base_z;
        }
    }
    if ((s16)state->state != 0) {
        return;
    }
    if ((u8) reference_tile_object.tile_y >= 0x3DU) {
        return;
    }
    if (state->target_angle == (s16) state->rest_angle) {
        return;
    }
    state->state = 4U;
    entry = ((0x3E << map_grid->shiftX) * 6) + table_base + 0xBA;
    entry->unk_04 = (u16) (entry->unk_04 | 0x8000);
    return;
}

const DirectionOffsets dungeon_7ce800_directions = {1,0,1,1,0,1,-1,1,-1,0,-1,-1,0,-1,1,-1};

struct ObjectPosition;
s32 draw_linked_lit_meshes(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Creates a dungeon object at the given position and records it in its slot. */
void create_slot_positioned_effect(s16 x, s16 y, s32 slot) {
    s16 height;
    s32 render_config;
    SlotViewMarkerBody *object_data;
    ObjectPosition *position;
    LitMeshSprite *model;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0x16);
    if (object != NULL) {
        object->update_callback = update_view_marker_rotation;
        register_node(object, draw_linked_lit_meshes);
        render_config = default_textured_quad_color[0];
        model = (LitMeshSprite *)object->sprite;
        model->scale[2] = 0x1000;
        model->scale[1] = 0x1000;
        model->scale[0] = 0x1000;
        model->depth_bias = 4;
        model->color.word = render_config;
        model->mesh_index = 0x70;
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        height = sample_terrain_surface_height(x & 0xFFFF, y & 0xFFFF, -0x400) - 0xC0;
        object_data = NODE_BODY(object);
        position->z.w.i = height;
        object_data->base_z = height;
        /* BYTES: local/global alloc priority: the loop note adds loop-weighted refs (REG_N_REFS) to a value; unwrap swaps callee-saved registers (ledger/onetrip_loadbearing.jsonl: dungeon/func_807AEC3C). */
        do {
            object_data->unk_08 = slot;
        } while (0);
        if (slot != 0) {
            object_data->rest_angle = 0x800;
            model->rotation[2] = 0x800;
        }
        view_marker_slots[slot] = object_data;
        object_data->slot = slot;
    }
}

/* MECHANISM: The 0x30/no-local frame follows from six natural held values; s32 slot plus symbolic
   D_800F8A44[index] removes the sign-extension and scale-by-16 length cascade. */
#include "shared/object_flags.h"

/* Update both state targets and set flags when the mode is 3. */
void trigger_view_marker_rotation(void *data)
{
    SlotViewMarkerBody **state_slot;
    SlotViewMarkerBody **state_table;
    SlotViewMarkerBody *state_ptr;
    s16 state;
    s32 slot_index;
    DungeonGlobalStatus *flags;

    if (*(s32 *)&GAME_STATE->log.head.repeat == 3) {
        slot_index = 1;
        flags = &g_dungeon_status;
        state_table = view_marker_slots;
        state_slot = state_table + 1;
        do {
            state_ptr = *state_slot;
            if (state_ptr != 0) {
                state = 4;
                if (flags->flags & 0x80) {
                    state = 0x14;
                }
                state_ptr->state = state;
            }
            slot_index -= 1;
            state_slot -= 1;
        } while (slot_index >= 0);
        NODE_HEADER(data)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* The scalar count is read directly.
 * The flags address is formed in
 * steps around count setup while
 * both pointers advance through their entries. */
#include "shared/runtime_dispatch.h"
#include "shared/sys_flags.h"
extern u8 view_marker_transition_log_script[];

typedef struct S_800F65CC_2 {
    u8 pad_00[0x4];
    u16 unk_04;
} S_800F65CC_2;

/* Initializes effect state and sets the high flag bit on three adjacent entries. */
void start_view_marker_transition(void) {
    SlotViewMarkerBody **state_slot;
    SlotViewMarkerBody *state_value;
    s32 entries_base;
    s32 index;
    GameWork *world_state;
    MapGrid *map_grid;
    RuntimeDispatchState *effect_state;
    SlotViewMarkerBody **state_table;
    s32 state_code;
    u16 entry_flags;
    ObjectNodeHeader *effect;
    S_800F65CC_2 *entry;

    world_state = &g_game_work;
    map_grid = &world_state->map;
    entries_base = ((s32 *)world_state->map.cells);
    index = 1;
    state_code = 0x11;
    state_table = view_marker_slots;
    state_slot = state_table + 1;
    effect_state = &runtime_dispatch_state;
    effect_state->spawn_x = 0x1F;
    effect_state->spawn_y = 0x3E;
    effect_state->flags16 = (u16)(((s16)effect_state->flags16) | 1);
    do {
        state_value = *state_slot;
        if (state_value != 0) {
            state_value->state = state_code;
        }
        index -= 1;
        state_slot -= 1;
    } while (index >= 0);
    effect = allocate_flagged_object_node(0x12);
    if (effect != 0) {
        GameState *status;
        MarkerTransitionBody *transition = NODE_BODY(effect);

        effect->update_callback = trigger_view_marker_rotation;
        transition->unk_04 = 0x38;
        status = GAME_STATE;
        if (!(status->log.head.flags & 1)) {
            __builtin_memcpy(status->log_data, view_marker_transition_log_script, 10);
            status->log.head.cursor = 0;
            status->log.head.repeat = 0;
            status->log.head.length = 4;
            status->log.head.flags |= 1;
        }
    }
    index = 0x1E;
    do {
        entry = ((index + (0x3E << map_grid->shiftX)) * 6) + entries_base;
        entry_flags = entry->unk_04;
        index += 1;
        entry->unk_04 = entry_flags | 0x8000;
    } while (index < 0x21);
}
#include "shared/record_ptrs.h"


/* Set flag 0x800000 on type 0x32 entities in the ring and set the global state to 0x1F. */
void mark_selfi_actors(void) {
    void *first_entity;
    ActorRecord *entity;

    entity = dungeon_actor_ring_anchor;
    first_entity = entity;
    do {
        if (entity->species == MONSTER_SELFI) {
            entity->flags14 = (s32) (entity->flags14 | 0x800000);
        }
        entity = NODE_BODY(entity->next_actor_header);
    } while (entity != first_entity);
    reference_tile_object.tile_x = 0x1F;
}

typedef struct {
    s32 base;
    u8 pad_04[0x10];
    s16 shift;
} DungeonState;

typedef struct {
    u8 bytes[8];
} __attribute__((packed)) Packed8;

extern DungeonState scene_geometry;
extern Packed8 map_boundary_lift_timed_sequence;

/* Lift the scripted boundary: pick the mode from the reference tile position, clear the hidden bit on every listed tile and finish the owner. */
void lift_scripted_map_boundary(void *owner) {
    DungeonState *state;
    s32 base;
    TerrainMapCell *tile;
    TerrainMapCell *row_tile;
    TerrainMapCell *row_tile_b;
    TerrainMapCell *col_tile;
    TerrainMapCell *col_tile_b;
    TerrainMapCell *edge_tile;
    TerrainMapCell *edge_tile_b;
    GameState *state_page;
    ActorRecord *player;
    ActorRecord *object;
    u16 flags;
    s16 mode;
    s32 i;
    s32 i3;

    base = scene_geometry.base;
    mode = 0;
    state = &scene_geometry;
    if (!(g_dungeon_status.flags & 2)) {
        return;
    }
    if (dungeon_actor_ring_anchor->flags14 & 0x100000) {
        return;
    }
    if (reference_tile_object.tile_y != 0x24) {
        return;
    }
    if (reference_tile_object.tile_x == 0x1F) {
        mode = 2;
    } else if (reference_tile_object.tile_x == 0x20) {
        mode = 1;
    }
    if (mode == 0) {
        return;
    }

    clear_player_linked_action_flags();
    *(Packed8 *)GAME_STATE->log_data = map_boundary_lift_timed_sequence;
    state_page = GAME_STATE;
    flags = state_page->log.head.flags;
    state_page->log.head.cursor = mode - 1;
    state_page->log.head.repeat = 0;
    state_page->log.head.length = 0;
    state_page->log.head.flags = flags | 1;

    tile = (TerrainMapCell *)(((0x23 << state->shift) * 6) + base + 0xBA);
    tile->flags &= 0x7FFF;
    ((TerrainMapCell *)(((0x23 << state->shift) * 6) + base + 0xC0))->flags &= 0x7FFF;

    i = 0x10;
    do {
        row_tile = (TerrainMapCell *)(((i + (0x11 << state->shift)) * 6) + base);
        row_tile->flags &= 0x7FFF;
        i++;
    } while (i < 0x1D);

    i = 0x23;
    do {
        row_tile_b = (TerrainMapCell *)(((i + (0x11 << state->shift)) * 6) + base);
        row_tile_b->flags &= 0x7FFF;
        i++;
    } while (i < 0x30);

    i3 = 0x12;
    do {
        col_tile = (TerrainMapCell *)(((i3 << state->shift) * 6) + base + 0x60);
        col_tile->flags &= 0x7FFF;
        col_tile_b = (TerrainMapCell *)(((i3 << state->shift) * 6) + base + 0x11A);
        col_tile_b->flags &= 0x7FFF;
        i3++;
    } while (i3 < 0x20);

    i = 0x10;
    do {
        edge_tile = (TerrainMapCell *)(((i + (0x20 << state->shift)) * 6) + base);
        edge_tile->flags &= 0x7FFF;
        edge_tile_b = (TerrainMapCell *)(((i + (0x21 << state->shift)) * 6) + base);
        edge_tile_b->flags &= 0x7FFF;
        i++;
    } while (i < 0x30);

    clear_scripted_boundary_cells();
    i = 0;
    NODE_HEADER(owner)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    player = primary_actor_record;
    do {
        object = ((ActorRecord **)&player->unk_AC.address)[i];
        if (object != 0) {
            object->action_flags &= 0x7FFF;
        }
        i++;
    } while (i < 2);
    scripted_boundary_active = 0;
}

/* Set the new object's update callback to lift_scripted_map_boundary. */
void create_boundary_lift_updater(void) {
    ObjectNodeHeader *node = allocate_flagged_object_node(0);
    node->update_callback = lift_scripted_map_boundary;
}
#include "shared/dungeon_floor.h"

/* Mark fixed dungeon cells and initialize global coordinates and flags. */
void mark_scripted_map_boundary(void)
{
    MapGrid *dungeon;
    TerrainMapCell *cells;
    RuntimeDispatchState *global_state;
    s32 coord;

    dungeon = &g_game_work.map;
    cells = (TerrainMapCell *)dungeon->cells;

    coord = 0x10;
    do {
        cells[coord + (0x11 << dungeon->shiftX)].flags |= 0x8000;
        coord++;
    } while (coord < 0x1D);

    coord = 0x23;
    do {
        cells[coord + (0x11 << dungeon->shiftX)].flags |= 0x8000;
        coord++;
    } while (coord < 0x30);

    coord = 0x12;
    do {
        cells[(coord << dungeon->shiftX) + 0x10].flags |= 0x8000;
        cells[(coord << dungeon->shiftX) + 0x2F].flags |= 0x8000;
        coord++;
    } while (coord < 0x20);

    coord = 0x10;
    do {
        cells[coord + (0x20 << dungeon->shiftX)].flags |= 0x8000;
        cells[coord + (0x21 << dungeon->shiftX)].flags |= 0x8000;
        coord++;
    } while (coord < 0x30);

    cells[(0x23 << dungeon->shiftX) + 0x1F].flags |= 0x8000;
    cells[(0x23 << dungeon->shiftX) + 0x20].flags |= 0x8000;

    mark_scripted_boundary_cells();

    global_state = &runtime_dispatch_state;
    global_state->spawn_x = 0x1F;
    global_state->spawn_y = 0x39;
    scripted_boundary_active = 1;
    global_state->flags16 |= 1;
    dungeon_floor_flags |= 0x10000000;
}
#include "shared/entity_objects.h"

/* Returns the direction to the target position, or 9 for a coincident position. */
s32 get_direction_toward_target_position(s16 *target_pos)
{
    if (view_reference_entity.x.w.i == target_pos[1] && view_reference_entity.y.w.i == target_pos[3]) {
        return 9;
    }

    if (view_reference_entity.x.w.i < target_pos[1]) {
        if (view_reference_entity.y.w.i < target_pos[3]) {
            return 5;
        }
        if (target_pos[3] < view_reference_entity.y.w.i) {
            return 3;
        }
        return 4;
    }

    if (target_pos[1] < view_reference_entity.x.w.i) {
        if (view_reference_entity.y.w.i < target_pos[3]) {
            return 7;
        }
        return target_pos[3] < view_reference_entity.y.w.i;
    }

    if (view_reference_entity.y.w.i >= target_pos[3]) {
        return (target_pos[3] < view_reference_entity.y.w.i) * 2;
    }
    return 6;
}
/* Return the base of the next type 0x15 entity in the ring, or null if absent. */
void *find_pulunpa_in_ring(ActorRecord *entity)
{
    ObjectNodeHeader *entity_base;
    ActorRecord *first_entity;
    ObjectNodeHeader *next_base;
    next_base = entity->next_actor_header;
    first_entity = entity;
    entity = NODE_BODY(next_base);
    if (entity != first_entity) {
        s32 target_type = 0x15;
        do {
            entity_base = NODE_HEADER(entity);
            if (entity->species == target_type) {
                return entity_base;
            }
            entity = NODE_BODY(entity->next_actor_header);
        } while (entity != first_entity);
    }
    return 0;
}
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

#include "dungeon/item.h"

typedef struct Scratch Scratch;

struct Scratch {
    u16 values[3];
    u8 pad06[0x1A];
    u32 *ordering_table;
    u8 pad24[0x4C];
    u16 x70;
    u16 y72;
    u16 z74;
    u8 pad76[2];
    u16 x78;
    u16 y7A;
    u16 z7C;
    u8 pad7E[0x42];
    s32 length;
};

extern s16 func_80069EF8(void);


/* Advances particle levels and queues colored quads in the dungeon ordering table. */
s32 draw_linked_particle_effect_primitives(LinkedParticleEffectBody *object, u16 *origin) {
    GpuContext *dungeon = g_game_work.draw_buffer;
    void *packet_cursor = dungeon->packetCursor;
    POLY_G4 *quad;
    GameWork *root_slot = &g_game_work;
    Scratch *scratch;
    s16 particle_index = 0;
    s32 *projection_param = &PACKED_SHADED_QUAD_SCRATCH->depth_cue;
    s32 *projection_flags;

    object->drawn_count = 0;
    scratch = (Scratch *)0x1F800000;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->values[0] = origin[1];
    scratch->values[1] = origin[3];
    projection_flags = &PACKED_SHADED_QUAD_SCRATCH->gte_flag;
    scratch->values[2] = origin[5];
    for (; particle_index < 32; particle_index++) {
        {
            object->levels[(s16)particle_index] += 4;
            if (object->levels[(s16)particle_index] >= 48) {
                if (object->hold_levels != 0) {
                    object->levels[(s16)particle_index] = 48;
                    continue;
                }
                object->levels[(s16)particle_index] = 0;
            }
        }
        {
            s32 particle_offset = particle_index;
            {
                quad = packet_cursor;
                *(u32 *)&quad->red0 = 0;
                *(u32 *)&quad->red1 = 0;
            }
            scratch->x70 = scratch->values[0] +
                ((rcos((particle_offset + (object->cycle << 6)) << 7) << 4) >> 11);
            scratch->x78 = scratch->x70;
            scratch->y72 = scratch->values[1] +
                ((rsin((particle_offset + (object->cycle << 6)) << 7) << 4) >> 11);
            scratch->y7A = scratch->y72;
            scratch->z74 = scratch->values[2] -
                object->levels[particle_offset] * 2;
            scratch->z7C = scratch->z74 + 64;

            {
                s16 intensity = func_80069EF8();
                s8 level = object->levels[particle_offset];
                if (level >= 33) {
                    intensity = intensity / (level - 32);
                } else if (level < 16) {
                    intensity = intensity / (16 - level);
                }
                {
                    quad = packet_cursor;
                    quad->red2 = (*(s32 *)((u8 *)object->owner + 0x14) & 1) ? intensity : 0;
                    quad->red3 = quad->red2;
                    quad->green2 = (*(s32 *)((u8 *)object->owner + 0x14) & 4) ? intensity : 0;
                    quad->green3 = quad->green2;
                    quad->blue2 = (*(s32 *)((u8 *)object->owner + 0x14) & 2) ? intensity : 0;
                    quad->blue3 = quad->blue2;
                }
            }

            scratch->length = RotTransPers(&scratch->x70, (s32 *)&quad->x0,
                projection_param, projection_flags);
            {
                quad = packet_cursor;
                *(u32 *)&quad->x1 = *(u32 *)&quad->x0;
                quad->x1 += 4;
            }
            scratch->length += RotTransPers(&scratch->x78, (s32 *)&quad->x2,
                projection_param, projection_flags);
            {
                quad = packet_cursor;
                *(u32 *)&quad->x3 = *(u32 *)&quad->x2;
                quad->x3 += 2;
            }
            scratch->length >>= 1;
            {
                quad = packet_cursor;
                ((GpuLinkTag *)&quad->tag)->len = 8;
                quad->code = 58;
            }
            {
                AddPrim(scratch->ordering_table + scratch->length,
                    packet_cursor);
                packet_cursor += sizeof(POLY_G4);
            }
            SetDrawMode(packet_cursor, 0, 0, 96, 0);
            AddPrim(scratch->ordering_table + scratch->length,
                packet_cursor);
            {
                u8 particle_count = object->drawn_count;
                packet_cursor += 12;
                object->drawn_count = particle_count + 1;
            }
        }
    }
    root_slot->draw_buffer->packetCursor = packet_cursor;
    return 0;
}
#include "shared/object_flags.h"
#include "dungeon/item.h"


/* Initializes random buffer data and advances the cycle and completion counters. */
void advance_linked_particle_effect_state(LinkedParticleEffectBody *data)
{
    s16 state;
    s16 buf_index;
    u16 cycle_count;
    u8 progress_count;

    state = data->state;
    if (state != 0) {
        if (state != 1) {
            return;
        }
    } else {
        buf_index = 0;
        do {
            data->levels[buf_index] = rand() & 0x1F;
            buf_index = buf_index + 1;
        } while (buf_index < 0x40);
        data->cycle = 0;
        data->hold_levels = 0;
        data->levels[0x20] = 0;
        data->drawn_count = 1;
        register_node(NODE_HEADER(data), (void *)draw_linked_particle_effect_primitives);
        data->state = (u16) data->state + 1;
    }
    cycle_count = data->cycle + 1;
    data->cycle = cycle_count;
    if ((s16) cycle_count >= 0x11) {
        data->cycle = 0;
    }

    progress_count = data->levels[0x20] + 1;
    data->levels[0x20] = progress_count;
    if ((s8) progress_count >= 0x41) {
        data->levels[0x20] = 0x40;
        data->hold_levels = 1;
    }

    if (data->drawn_count == 0) {
        NODE_HEADER(data)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
/* Initializes a linked object from the source record and invokes play_sound_if_enabled on success. */
void create_linked_particle_controller(void *sourceData) {
    ObjectNodeHeader *linkedObject;
    LinkedParticleEffectBody *body;

    linkedObject = allocate_list_node(2, &NODE_HEADER(sourceData)->next);
    if (linkedObject != 0) {
        linkedObject->update_callback = advance_linked_particle_effect_state;
        body = NODE_BODY(linkedObject);
        body->owner = sourceData;
        linkedObject->position = NODE_HEADER(sourceData)->position;
        body->owner_halfword = *(u16 *)((u8 *)sourceData + 0x2A);
        play_sound_if_enabled(0x703);
    }
}
#include "dungeon/item/converging_color_particle.h"
#include "shared/object_flags.h"



/* Advances position and selected color channels toward their targets and flags completion. */
void converge_particle_position_and_color(ConvergingColorParticleBody *transition, ObjectPosition *position, SpriteFrameState *color) {
    s16 steps_left;
    s32 color_bits;
    u8 next_level;

    position->x.w.i = (s16) ((u16) position->x.w.i
        + ((s32) (transition->target_position->x.w.i
        - position->x.w.i) / transition->steps_left));
    position->y.w.i = (s16) ((u16) position->y.w.i
        + ((s32) (transition->target_position->y.w.i
        - position->y.w.i) / transition->steps_left));
    position->z.w.i = (s16) ((u16) position->z.w.i
        + ((s32) (transition->target_position->z.w.i
        - position->z.w.i) / transition->steps_left));
    color_bits = color->color.c.b | (color->color.c.r | color->color.c.g);
    next_level = color_bits + ((s32) (0xC0 - color_bits) / transition->steps_left);
    if (transition->channel_source->channel_flags & 1) {
        color->color.c.r = next_level;
    }
    if (transition->channel_source->channel_flags & 2) {
        color->color.c.b = next_level;
    }
    if (transition->channel_source->channel_flags & 4) {
        color->color.c.g = next_level;
    }
    steps_left = (u16) transition->steps_left - 1;
    transition->steps_left = steps_left;
    if ((steps_left << 0x10) <= 0) {
        NODE_HEADER(transition)->flags = (u16) (NODE_HEADER(transition)->flags
            | 0x8000);
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
#include "dungeon/item/converging_color_particle.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"

extern M2C_UNK view_marker_sprite_data;




/* Spawns an effect near the origin with color channels selected by the source flags. */
void create_converging_color_particle(ObjectNodeHeader *spawn_arg, ObjectPosition *origin, ParticleColorSource *source) {
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    ConvergingColorParticleBody *effect_state;

    effect = allocate_list_node(0x212, spawn_arg);
    if (effect != NULL) {
        effect->update_callback = converge_particle_position_and_color;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        position->x.w.i = (s16) ((origin->x.w.i + (rand() & 0x3F)) - 0x20);
        position->y.w.i = (s16) ((origin->y.w.i + (rand() & 0x3F)) - 0x20);
        position->z.w.i = (s16) ((origin->z.w.i + (rand() & 0x3F)) - 0x20);
        sprite = effect->sprite;
        sprite->source = &view_marker_sprite_data;
        if (source->channel_flags & 1) {
            sprite->color.c.r = 0x20;
        }
        if (source->channel_flags & 2) {
            sprite->color.c.b = 0x20;
        }
        if (source->channel_flags & 4) {
            sprite->color.c.g = 0x20;
        }
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->depth_bias = 8;
        effect_state = NODE_BODY(effect);
        sprite->flags = (u16) (sprite->flags | 0xC);
        effect_state->steps_left = 0x10;
        effect_state->channel_source = source;
        effect_state->target_position = origin;
    }
}
#include "dungeon/item/owner_attached_color_effect.h"
#include "dungeon/item/converging_color_particle.h"
#include "shared/object_flags.h"

typedef struct {
    s16 x;
    s16 y;
    s16 z;
} Offset3;




/* Position the effect and fade its selected color channels in, then out. */
void update_owner_attached_color_effect(OwnerAttachedColorBody *effect, ObjectPosition *position, SpriteFrameState *tint)
{
    ObjectNodeHeader *effect_base;
    Offset3 offset;
    ObjectPosition *source_pos;
    s32 intensity;
    u16 source_x;
    s16 ticks_left;

    offset.x = 0;
    offset.y = 0;
    offset.z = -D_800DDC42 - 8;

    source_pos = NODE_HEADER(effect->owner)->position;
    source_x = source_pos->x.w.i;
    position->x.w.i = source_x;
    position->y.w.i = source_pos->y.w.i + offset.y;
    position->z.w.i = source_pos->z.w.i + offset.z;

    if ((s16)effect->phase == 0) {
        intensity = tint->color.c.b | (tint->color.c.r | tint->color.c.g);
        intensity += (0xC0 - intensity) / (s16)effect->ticks_left;

        if (((ParticleColorSource *)effect->owner)->channel_flags & 1) {
            tint->color.c.r = intensity;
        }
        if (((ParticleColorSource *)effect->owner)->channel_flags & 4) {
            tint->color.c.g = intensity;
        }
        if (((ParticleColorSource *)effect->owner)->channel_flags & 2) {
            tint->color.c.b = intensity;
        }

        {
            effect_base = NODE_HEADER(effect);

            if ((s16)effect->ticks_left >= 8) {
                create_converging_color_particle(effect_base, position, effect->owner);
                create_converging_color_particle(effect_base, position, effect->owner);
                create_converging_color_particle(effect_base, position, effect->owner);
            }

            ticks_left = effect->ticks_left - 1;
            effect->ticks_left = ticks_left;
            if ((ticks_left << 16) <= 0) {
                effect->ticks_left = 8;
                effect->phase++;
                return;
            }
        }
    } else {
        intensity = tint->color.c.b | (tint->color.c.r | tint->color.c.g);
        intensity += -intensity / (s16)effect->ticks_left;

        if (((ParticleColorSource *)effect->owner)->channel_flags & 1) {
            tint->color.c.r = intensity;
        }
        if (((ParticleColorSource *)effect->owner)->channel_flags & 4) {
            tint->color.c.g = intensity;
        }
        if (((ParticleColorSource *)effect->owner)->channel_flags & 2) {
            tint->color.c.b = intensity;
        }

        ticks_left = effect->ticks_left - 1;
        effect->ticks_left = ticks_left;
        if ((ticks_left << 16) <= 0) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}

#include "dungeon/effect/screen.h"



/* Creates a child object, initializes its state, and loads its graphics. */
void create_owner_attached_color_effect(void *parent_data) {
    GpuRectBuffer texture_rect;
    s32 rect_origin;
    s32 rect_size;
    GpuRect *rect_ptr;
    ObjectNodeHeader *child;
    SpriteFrameState *render_state;
    OwnerAttachedColorBody *child_data;
    ParticleColorSource *source = parent_data;

    child = allocate_list_node(2, &NODE_HEADER(parent_data)->next);
    if (child != 0) {
        child->update_callback = update_owner_attached_color_effect;
        register_node(child, project_sprite_chain);
        rect_origin = 0x01000340;
        rect_size = 0x200020;
        rect_ptr = &texture_rect.rect;
        render_state = child->sprite;
        render_state->source = owner_attached_color_effect_sprite_source;
        render_state->scale_x = 0x1000;
        render_state->scale_y = 0x800;
        child_data = NODE_BODY(child);
        child_data->owner = parent_data;
        child_data->unk_0A = source->owner_halfword;
        child_data->ticks_left = 0x30;
        texture_rect.words[1] = rect_size;
        texture_rect.words[0] = rect_origin;
        draw_textured_ellipse(owner_attached_color_effect_ellipse_parameters, rect_ptr, 1, 0);
    }
}
#include "shared/dir_step.h"

/* Updates position using decaying speed and sets completion flags when speed expires. */
void advance_reverse_direction_particle(ReverseDirectionParticleBody *motion, ObjectPosition *position) {
    s16 next_speed;

    if (position->z.w.i < (s16)sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i, position->z.w.i + 2)) {
        position->x.v -= (dir_step_x[motion->direction] * motion->speed) << 11;
        position->y.v -= (dir_step_y[motion->direction] * motion->speed) << 11;
        position->z.v += (0xC0 - motion->speed) << 10;
    }

    next_speed = (u16) motion->speed - 8;
    motion->speed = next_speed;
    if ((next_speed << 16) <= 0) {
        NODE_HEADER(motion)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
#include "shared/entity.h"



extern M2C_UNK view_marker_sprite_data;

/* Creates an effect at a randomized offset from the source and initializes its state. */
void create_reverse_direction_particle(EntityRec *source, s16 state_value, s32 render_value) {
    ReverseDirectionParticleBody *effect_state;
    ObjectNodeHeader *effect;
    SpriteFrameState *render_data;

    effect = allocate_list_node(0x212, source);
    if (effect != NULL) {
        effect->update_callback = advance_reverse_direction_particle;
        register_node(effect, project_sprite_chain);
        (effect->position)->x.w.i =
            (s16) ((((MovingPosition *)((*(void **)&source->z)))->x + (rand() & 0x3F)) - 0x20);
        (effect->position)->y.w.i =
            (s16) ((((MovingPosition *)((*(void **)&source->z)))->y + (rand() & 0x3F)) - 0x20);
        (effect->position)->z.w.i =
            (s16) ((((MovingPosition *)((*(void **)&source->z)))->z + (rand() & 0x3F)) - 0x20);
        render_data = effect->sprite;
        effect_state = NODE_BODY(effect);
        render_data->source = &view_marker_sprite_data;
        render_data->scale_y = 0x1000;
        render_data->scale_x = 0x1000;
        render_data->color.word = render_value;
        render_data->depth_bias = 8;
        effect_state->direction = state_value;
        effect_state->speed = (s16) ((rand() & 0xFF) | 0x80);
    }
}

extern s8 spell_effect_selector_cache;

/* Set the current entity state to one, reset the global status, increment the counter, and set flag 8. */
void begin_active_object_action(void) {
    ActorRecord *actor = NODE_BODY(active_action_object);

    actor->unk_B8 = 1;
    spell_effect_selector_cache = -1;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    GAME_STATE->log.head.flags |= 8;
}

/* Calls play_sound_if_enabled with the fixed argument 0xB4. */
void fade_cd_audio_fast(void) {
    play_sound_if_enabled(AUDIO_FADE_CD_FAST);
}

/* Set the current entity state to three, decrement the counter, and clear the global and entity flags. */
void finish_active_object_action(void) {
    ActorRecord *entity = NODE_BODY(active_action_object);

    entity->unk_B8 = 3;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    system_update_flags &= 0xFFF7;
    entity->movement_queue_state &= 0x7F;
}


#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"


/* Move the entity to a passable tile near the room and update tile occupancy. */
s32 move_actor_beside_player(void) {
    DirectionOffsets offsets = dungeon_7ce800_directions;
    u16 collision_flags;
    ObjectNodeHeader *root = active_action_object;
    ActorRecord *entity = NODE_BODY(root);
    ObjectPosition *motion = root->position;
    s32 entity_flags;
    s32 state = entity->action_phase;
    SpriteFrameState *target = root->sprite;
    ActorRecord *entity_aux = entity;
    s32 direction;
    s32 dx;
    s32 dy;
    s32 distance_x;
    s32 world_x;
    s32 target_y;
    s32 delta_y;
    s32 move_ticks;
    s16 ground_height;
    s32 tile_flags;
    u8 tile_x;
    u8 tile_y;
    s16 *direction_offset;
    SpriteFrameState *room;
    ObjectPosition *collision;
    s32 distance_y;

    switch (state) {
    case 0:
        {
            SpriteFrameState *nearby_room;
            s32 target_coord;
            s32 room_distance_y;

            nearby_room = &reference_tile_object;
            dx = nearby_room->tile_x;
            target_coord = target->tile_x;
            dx -= target_coord;
            dx = abs(dx);
            if (dx < 3) {
                room_distance_y = nearby_room->tile_y;
                target_coord = target->tile_y;
                room_distance_y -= target_coord;
                room_distance_y = abs(room_distance_y);
                if (room_distance_y < 3) {
                    s32 result;
                    s16 next_state;

                    result = 1;
                    entity->action_phase = ((s16)(0x63));
                    next_state = 2;
                    entity->unk_B8 = next_state;
                    return result;
                }
            }
        }

        entity->action_phase++;
        direction = get_direction_toward_target_position((s16 *)motion);
        direction += 4;
        if (direction >= 8) {
            direction -= 8;
        }
        room = &reference_tile_object;
        collision = &view_reference_entity;

        while (1) {
            get_offset_map_cell_value_and_flags(room->tile_x, room->tile_y,
                          (s16)direction, &collision_flags);
            if (!(collision_flags & 0xB400)) {
                direction_offset = (s16 *)&offsets + direction * 2;
                entity->unk_AA = room->tile_x + (u16)direction_offset[0];
                entity->unk_AC.halves.high = room->tile_y + (u16)direction_offset[1];
                if ((s16)check_left_tile_and_center_height(
                        ((entity->unk_AA << 6) + 0x20) & 0xFFE0,
                        ((entity->unk_AC.halves.high << 6) + 0x20) & 0xFFE0,
                        collision->z.w.i) == 0) {
                    break;
                }
            }
            direction++;
            if (direction >= 8) {
                direction = 0;
            }
        }

        {
            s32 y_is_farther;

            distance_x = entity->unk_AA;
            delta_y = target->tile_x;
            target_y = target->tile_y;
            distance_x -= delta_y;
            delta_y = entity->unk_AC.halves.high;
            if (distance_x < 0) {
                distance_x = -distance_x;
            }
            delta_y -= target_y;
            move_ticks = delta_y;
            distance_y = abs(move_ticks);
            y_is_farther = distance_x < distance_y;
            if (y_is_farther) {
                move_ticks = distance_y * 4;
            } else {
                move_ticks = distance_x * 4;
            }
            entity->action_timer = move_ticks;

            entity_flags = entity_aux->flags1C;
            tile_x = target->tile_x;
            tile_y = target->tile_y;
            tile_flags = 0x3000;
            if (entity_flags & 0x2000) {
                tile_flags = 0x300;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_flags);
        }
        /* fall through */
    case 1:
    move_entity:
        {
            s32 aligned_x;

            world_x = entity->unk_AA;
            world_x <<= 6;
            world_x += 0x20;
            move_ticks = entity->unk_AC.halves.high << 6;
            distance_y = move_ticks + 0x20;
            aligned_x = world_x & 0xFFE0;
            ground_height = (s16)sample_terrain_surface_height(aligned_x, distance_y & 0xFFE0, -0x400);
        }
        world_x = entity->unk_AA;
        world_x <<= 6;
        world_x += 0x20;
        motion->velocity_x.v = ((world_x << 16) - motion->x.v) /
                    entity->action_timer;
        motion->velocity_y.v = ((((entity->unk_AC.halves.high << 6) + 0x20) << 16) -
                     motion->y.v) /
                    entity->action_timer;
        motion->velocity_z.v = (((s16)ground_height - entity_aux->ground_height) << 16) /
                    entity->action_timer;
        entity_aux->ground_height =
            entity_aux->ground_height + (u16)motion->velocity_z.w.i;

        dx = motion->velocity_x.v;
        motion->velocity_z.v = 0;
        if (dx == 0) {
            direction = 6;
            if (motion->velocity_y.v > 0) {
                direction = 2;
            }
        } else {
            dy = motion->velocity_y.v;
            if (dy == 0) {
                direction = (dx < 1) << 2;
            } else {
                if (dx > 0) {
                    direction = 7;
                    if (dy > 0) {
                        direction = 1;
                    }
                } else {
                    direction = 5;
                    if (dy > 0) {
                        direction = 3;
                    }
                }
            }
        }
        entity_aux->facing = direction << 9;
        entity->action_timer--;
        if ((s16)((u16)entity->action_timer) > 0) {
            return 0;
        }
        entity->action_phase++;
        break;

    case 2:
        target->tile_x = entity->unk_AA;
        target->tile_y = entity->unk_AC.halves.high;
        motion->x.v = ((target->tile_x << 6) + 0x20) << 16;
        motion->y.v = ((target->tile_y << 6) + 0x20) << 16;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        entity->ground_height = (s16)sample_terrain_surface_height((u16)motion->x.w.i,
                                                 (u16)motion->y.w.i, -0x400);
        set_record_integer_tile_center(motion, target->tile_x, target->tile_y);
        {

            entity_flags = entity->flags1C;
            tile_x = target->tile_x;
            tile_y = target->tile_y;
            tile_flags = 0x3000;
            if (entity_flags & 0x2000) {
                tile_flags = 0x300;
            }
        }
        cycle_map_cell_flags(tile_x, tile_y, tile_flags);
        entity->unk_B8 = state;
        return 1;
    default:
        break;
    }
    return 0;
}


/* Clears the state block's fields at offsets 0x96 and 0x9B. */
void reset_active_object_action(void) {
    ActorRecord *state;

    state = NODE_BODY(active_action_object);
    state->action_timer = 0;
    state->action_phase = 0;
}

/* Allocate and initialize an object at the center of the specified tile. */
void create_terrain_particle_emitter(s16 tile_x, s16 tile_y, s16 initial_value) {
    TerrainParticleEmitterBody *state;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(2);
    if (object != NULL) {
        object->update_callback = (void *)emit_scattered_animated_particles;
        register_node(object, (void *)render_particle_effect_object);
        state = NODE_BODY(object);
        state->origin_x = tile_x * 0x40 + 0x20;
        state->origin_y = tile_y * 0x40 + 0x20;
        state->height = (s16)sample_terrain_surface_height(state->origin_x, state->origin_y, -0x400);
        state->facing = initial_value;
        state->tick_count.u16 = 0;
    }
}
#include "shared/object_node.h"

#ifndef NULL
#define NULL 0
#endif

#include "shared/sprite_source.h"

   /* &scattered_particle_sprite_source in func_800F81A0 */

/* Spawn a particle near the emitter with randomized motion every other update. */
void emit_scattered_animated_particles(TerrainParticleEmitterBody *emitter) {
    s32 spawn_x;
    s32 spawn_y;
    void *sprite_config;
    u16 tick_count;
    SpriteFrameState *sprite;
    ObjectNodeHeader *particle;

    tick_count = emitter->tick_count.u16 + 1;
    emitter->tick_count.u16 = tick_count;
    if (tick_count & 1) {
        particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
        if (particle != NULL) {
            particle->update_callback = (void *)move_sprite_until_animation_finishes;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            spawn_x = (emitter->origin_x + (rand() % 48)) - 0x18;
            particle->position->x.w.i = spawn_x;
            spawn_y = (emitter->origin_y + (rand() % 48)) - 0x18;
            particle->position->y.w.i = spawn_y;
            particle->position->z.w.i = (u16) (emitter->height - (rand() & 7));
            particle->position->velocity_x.v = (((rand() & 0xFF) - 0x7F) << 0xA);
            particle->position->velocity_y.v = (((rand() & 0xFF) - 0x7F) << 0xA);
            sprite->scale_y = 0xC00;
            sprite->scale_x = 0xC00;
            sprite->tpage_abr = 0x60;
            sprite->frame_entry = &scattered_particle_sprite_source;
            sprite->flags = (u16) (sprite->flags | 0xC);
            sprite_config = scattered_particle_sprite_source.source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = 0xA0A0A0;
            sprite->source = sprite_config;
        }
    }
}


/* Builds and queues textured and shaded quads for an effect and advances to the next object. */
s32 render_particle_effect_object(TerrainParticleEmitterBody *object, s32 caller_a1, SpriteFrameState *caller_a2) {
    SVECTOR *scratch;
    SpriteColor *colors;
    s32 *verts;
    TerrainParticleEmitterBody *effect;
    ParticleProjectionWork stack;
    u32 draw_value;
    s32 vertex_index;
    s32 frame_remainder;
    s32 pair_addr;
    SVECTOR *pair;
    s32 depth;
    s32 bucket_offset;
    s32 gray;
    void *prim_arg;
    s32 tex_coord;
    s32 tex_left;
    POLY_GT4 *prim;
    POLY_G4 *shaded_prim;
    DR_MODE *draw_prim;
    u16 component;
    u16 component_2;
    u16 component_3;
    u16 component_4;
    u16 component_5;
    s32 coord;
    GameWork *global_slot;
    u32 *bucket_base;
    s32 coordinate;
    void *work;

    scratch = (SVECTOR *)0x1F800000;
    /* Four vertices at the scratchpad base, packed colors at +0x40 and screen words at +0x80. */
    colors = (SpriteColor *)(scratch + 8);
    verts = (s32 *)(scratch + 16);
    do {
        /* D_80083150 + 0x10 is g_game_work. Keep the original relocation. */
        global_slot = (GameWork *)(D_80083150 + 0x10);
        effect = object;
        if ((object->facing >> 10) & 1) {
            SVECTOR *vertex_pair;
            SVECTOR *vertex_ptr;
            s32 coord_half;

            for (vertex_index = 0; vertex_index < 2; vertex_index++) {
                vertex_pair = &scratch[vertex_index * 2];
                coordinate = vertex_index * 2;
                coord_half = effect->origin_x;
                stack.projection_flag = coordinate;
                vertex_pair[1].vx = coord_half;
                vertex_pair->vx = coord_half;
                vertex_ptr = vertex_pair + 1;
                coordinate = (s16)effect->origin_y;
                if (vertex_index < 2) {
                    coord_half = coordinate - 0x20;
                    vertex_ptr->vy = coord_half;
                } else {
                    coord_half = coordinate + 0x20;
                    vertex_ptr->vy = coord_half;
                }
                pair_addr = stack.projection_flag;
                coord_half = (u16)vertex_ptr->vy;
                pair_addr <<= 3;
                vertex_pair->vy = coord_half;
                draw_value = (u32)(effect->height);
                pair_addr += (u32)scratch;
                pair = (SVECTOR *)pair_addr;
                pair[1].vz = (s32)draw_value;
                coord_half = effect->tick_count.u16;
                frame_remainder = (s16)coord_half;
                frame_remainder %= 5;
                draw_value += frame_remainder;
                draw_value -= 0x36;
                pair[0].vz = (s32)draw_value;
            }
        } else {
            SVECTOR *vertex_ptr;
            s32 second_pair;
            s32 pairs_end;

            pair_addr = (s32)scratch;
            second_pair = (s32)scratch + 0x10;
            pairs_end = (s32)scratch + 0x20;
    build_x_pairs:
            coordinate = (s16)effect->origin_x;
            vertex_ptr = (SVECTOR *)pair_addr + 1;
            if (pair_addr < second_pair) {
                caller_a1 = coordinate - 0x20;
                vertex_ptr->vx = caller_a1;
            } else {
                caller_a1 = coordinate + 0x20;
                vertex_ptr->vx = caller_a1;
            }
            caller_a1 = (u16)vertex_ptr->vx;
            ((SVECTOR *)pair_addr)->vx = caller_a1;
            caller_a1 = effect->origin_y;
            work = (u8 *)((s32)((u32)8 + (u32)pair_addr));
            ((SVECTOR *)work)->vy = caller_a1;
            ((SVECTOR *)pair_addr)->vy = caller_a1;
            draw_value = (u32)(effect->height);
            ((SVECTOR *)work)->vz = (s32)draw_value;
            caller_a1 = effect->tick_count.u16;
            frame_remainder = (s16)caller_a1;
            frame_remainder %= 5;
            draw_value += frame_remainder;
            draw_value -= 0x36;
            ((SVECTOR *)pair_addr)->vz = draw_value;
            pair_addr += 0x10;
            if (pair_addr < pairs_end) goto build_x_pairs;
        }

        depth = 0;

        for (vertex_index = 0; vertex_index < 4; vertex_index++) {
            s32 vertex_depth = RotTransPers(&scratch[vertex_index], &verts[vertex_index], &stack.projection_flag, &stack.projection_flag);
            work = (u8 *)(depth - 8);
            depth = (s32)work + vertex_depth;
        }

        {
            s32 rounded_depth;

            rounded_depth = depth;
            depth = (rounded_depth / 4);
        }

        {
            GpuContext *render_state;

            render_state = global_slot->draw_buffer;
            prim = render_state->packetCursor;
            prim_arg = prim;
            render_state->packetCursor = prim + 1;
        }
        gray = 0xA0A0A0;
        *(u32 *)&prim->r2 = 0;
        *(u32 *)&prim->r0 = 0;
        *(u32 *)&prim->r3 = gray;
        *(u32 *)&prim->r1 = gray;
        SetPolyGT4(prim_arg);
        SetSemiTrans(prim, 1);
        prim->tpage = GetTPage(0, 1, 0x280, 0x100);
        {
            u16 clut;

            clut = GetClut(0x90, 0x1F7);
            tex_left = verts[0];
            prim->clut = clut;
            *(u32 *)&prim->x0 = tex_left;
        }
        *(u32 *)&prim->x1 = verts[1];
        *(u32 *)&prim->x2 = verts[2];
        *(u32 *)&prim->x3 = verts[3];

        draw_value = effect->tick_count.u16;
        draw_value &= 7;
        tex_coord = (draw_value & 3) << 5;
        tex_left = tex_coord - 0x80;
        tex_coord -= 0x61;
        draw_value >>= 2;
        draw_value <<= 5;
        prim->u3 = tex_coord;
        prim->u2 = tex_coord;
        tex_coord = draw_value - 0x40;
        draw_value -= 0x21;
        prim->v3 = tex_coord;
        prim->v1 = tex_coord;
        prim->u1 = tex_left;
        prim->u0 = tex_left;
        prim->v2 = draw_value;
        prim->v0 = draw_value;

        if ((u32)depth < 0x1E0U) {
            /* The first bucket here is orderTag[16], at byte offset 0xB0. */
            s32 textured_offset;

            {
                u32 prim_tag;
                u32 bucket_tag;

                textured_offset = depth * 4;
                prim_tag = prim->tag;
                bucket_base = (u32 *)((u32)textured_offset + (u32)global_slot->draw_buffer);
                prim_tag &= 0xFF000000U;

                bucket_tag = bucket_base[0xB0 / sizeof(u32)];

                prim->tag = prim_tag | (bucket_tag & 0xFFFFFFU);
            }
            {
                GpuContext *render_state;
                u32 *bucket_ptr;

                render_state = global_slot->draw_buffer;

                bucket_ptr = (u32 *)((u32)textured_offset + (u32)render_state);
                bucket_ptr[0xB0 / sizeof(u32)] =
                    (bucket_ptr[0xB0 / sizeof(u32)] & 0xFF000000U) |
                    ((u32)prim & 0xFFFFFFU);
            }
        }

        {
            SVECTOR *vertex_ptr;
            SpriteColor *color_ptr;

            for (vertex_index = 3; vertex_index >= 0; vertex_index--) {
                vertex_ptr = &scratch[vertex_index];
                color_ptr = &colors[vertex_index];
                coord = (s16)effect->origin_x;
                if (vertex_index < 2) {
                    vertex_ptr->vx = coord - 0x20;
                } else {
                    vertex_ptr->vx = coord + 0x20;
                }
                coord = (s16)effect->origin_y;
                if (vertex_index & 1) {
                    vertex_ptr->vy = coord + 0x20;
                } else {
                    vertex_ptr->vy = coord - 0x20;
                }
                vertex_ptr->vz = effect->height;
                tex_coord = (effect->tick_count.u8 & 3) * 8;
                color_ptr->c.b = tex_coord;
                color_ptr->c.g = tex_coord;
                color_ptr->c.r = tex_coord;
            }
        }

        coord = effect->facing;
        switch (coord) {
        case 0:
            colors[2].word = 0x808080;
            colors[0].word = 0x808080;
            component = effect->origin_y;
            {
                SVECTOR *vertex_ptr;

                vertex_ptr = scratch + 2;
                vertex_ptr->vy = component;
            }
            scratch[0].vy = component;
            break;
        case 0x400:
            component_2 = effect->origin_x;
            colors[3].word = 0x808080;
            colors[2].word = 0x808080;
            scratch[3].vx = component_2;
            scratch[2].vx = component_2;
            break;
        case 0x800:
            colors[3].word = 0x808080;
            colors[1].word = 0x808080;
            component_3 = effect->origin_y;
            {
                SVECTOR *vertex_ptr;

                vertex_ptr = scratch + 3;
                vertex_ptr->vy = component_3;
            }
            scratch[1].vy = component_3;
            break;
        case 0xC00:
            component_4 = effect->origin_x;
            colors[1].word = 0x808080;
            colors[0].word = 0x808080;
            scratch[1].vx = component_4;
            scratch[0].vx = component_4;
            break;
        }
        for (vertex_index = 3; vertex_index >= 0; vertex_index--) {
            RotTransPers(&scratch[vertex_index], &verts[vertex_index], &stack.projection_flag, &stack.projection_flag);
        }

        if ((u32)depth < 0x1E0U) {
            s32 blend_mode;
            s32 page_x;
            s32 page_y;

            {
                GpuContext *render_state;

                render_state = global_slot->draw_buffer;
                shaded_prim = render_state->packetCursor;
                {
                    s32 first_color;

                    first_color = colors[0].word;
                    render_state->packetCursor = shaded_prim + 1;
                    *(u32 *)&shaded_prim->red0 = first_color;
                }
            }
            *(u32 *)&shaded_prim->red1 = colors[1].word;
            *(u32 *)&shaded_prim->red2 = colors[2].word;
            *(u32 *)&shaded_prim->red3 = colors[3].word;
            SetPolyG4(shaded_prim);
            SetSemiTrans(shaded_prim, 1);
            {
                s32 vertex;
                u32 prim_tag;
                u32 bucket_tag;

                vertex = verts[0];
                prim_tag = shaded_prim->tag;

                *(u32 *)&shaded_prim->x0 = vertex;
                vertex = verts[1];
                bucket_offset = depth * 4;
                *(u32 *)&shaded_prim->x1 = vertex;
                vertex = verts[2];
                draw_value = 0;
                *(u32 *)&shaded_prim->x2 = vertex;
                vertex = verts[3];
                blend_mode = 1;
                *(u32 *)&shaded_prim->x3 = vertex;
                prim_tag &= 0xFF000000U;

                bucket_base = (u32 *)((u32)bucket_offset + (u32)global_slot->draw_buffer);
                bucket_tag = bucket_base[0xB0 / sizeof(u32)];

                shaded_prim->tag = prim_tag | (bucket_tag & 0xFFFFFFU);
            }
            {
                u32 bucket_tag;
                u32 *bucket;

                bucket = (u32 *)((u32)bucket_offset + (u32)global_slot->draw_buffer);
                bucket_tag = bucket[0xB0 / sizeof(u32)] & 0xFF000000U;
                bucket_tag |= (u32)shaded_prim & 0xFFFFFFU;

                (bucket[0xB0 / sizeof(u32)]) = bucket_tag;
                work = global_slot->draw_buffer;
                page_x = draw_value;
                draw_prim = ((GpuContext *)work)->packetCursor;
                page_y = draw_value;
                ((GpuContext *)work)->packetCursor = draw_prim + 1;
            }
            component_5 = GetTPage(draw_value, blend_mode, page_x, page_y);
            {
                s32 zero;
                void *draw_mode_arg;

                draw_mode_arg = draw_prim;
                zero = 0;
                SetDrawMode(draw_mode_arg, zero, zero, component_5, 0);
            }

            {
                u32 prim_tag;
                u32 bucket_tag;

                prim_tag = draw_prim->tag;
                bucket_base = (u32 *)((u32)bucket_offset + (u32)global_slot->draw_buffer);
                prim_tag &= 0xFF000000U;

                bucket_tag = bucket_base[0xB0 / sizeof(u32)];

                draw_prim->tag = prim_tag | (bucket_tag & 0xFFFFFFU);
            }
            {
                GpuContext *render_state;

                render_state = global_slot->draw_buffer;

                bucket_offset += (s32)render_state;
                ((u32 *)bucket_offset)[0xB0 / sizeof(u32)] =
                    (((u32 *)bucket_offset)[0xB0 / sizeof(u32)] & 0xFF000000U) |
                    ((u32)draw_prim & 0xFFFFFFU);
            }
        }

        {
            ObjectNodeHeader *next_node = NODE_HEADER(object)->chain_next;

            if (next_node == NULL) break;
            object = NODE_BODY(next_node);
        }
    } while (1);
    {
        s32 zero_result = 0;

        return zero_result;
    }
}

extern struct { s32 v; s32 pad[2]; } D_800814A0;


/* Advance motion and propagate update flags to the object and global state. */
void move_sprite_until_animation_finishes(u16 *object_data, ObjectPosition *motion, SpriteFrameState *update_state) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    advance_sprite_animation_and_textures(update_state);
    if (update_state->flags & 0x6000) {
        NODE_HEADER(object_data)->flags |= NODE_REMOVE;
        D_800814A0.v = D_800814A0.v | OBJECT_REMOVE_PENDING;
    }
}
