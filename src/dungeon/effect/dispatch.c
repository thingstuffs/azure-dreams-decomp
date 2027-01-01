/* Dungeon effects include teleport meshes, particle bursts, floor collapse, sprite grids and camera tracking. */
/* Dungeon effects include teleport meshes, particle bursts, floor collapse, sprite grids and camera tracking. */
#include "shared/item_ids.h"
#include "dungeon/effect.h"
#include "engine/entity.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/data.h"
#include "shared/scratchpad.h"
#include "shared/game_state.h"
#include "dungeon/globals.h"
#include "dungeon/system.h"
#include "engine/resource.h"
#include "engine/node/allocation.h"
#include "dungeon/item/message.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"

struct ObjectPosition;
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "dungeon/effect/dispatch.h"
#include "dungeon/effect/special_floor_callbacks.h"
#include "dungeon/effect/screen/timed_tile_effect.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/runtime_dispatch.h"
#include "slus/data.h"
#include "dungeon/system/random.h"
#include "shared/game_work.h"
#include "dungeon/item.h"
#include "dungeon/player/item.h"
#include "engine/texture.h"
#include "dungeon/item/effect.h"
#include "slus.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "shared/sprite_part_command.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player/object.h"
#include "dungeon/player/camera_pitch_presets_data.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/entity_objects.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "shared/monster_ids.h"
#include "dungeon/item/category.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/level/generation_cell.h"

   /* The mesh renderer gets its draw buffer from g_game_work. */

/* A draw mode and the place of the next triangle behind it. */
typedef struct DrawModeAndTriangle {
    DR_MODE mode;
    ProjectedShadedTriangle triangle;
} DrawModeAndTriangle;

/* The teleport mesh clamps each vertex shade before using it as HSV saturation. */
enum TeleportSaturation {
    TELEPORT_SATURATION_MIN = 0x20, /* Keep some saturation even at the lowest vertex shade */
    TELEPORT_SATURATION_MAX = 0xFF, /* Cap the saturation argument at full saturation */
    /* Start each vertex at this shade before subtracting the offset and depth correction */
    TELEPORT_SATURATION_BASE = 0x100,
    TELEPORT_SATURATION_LIMIT = 0x100, /* Clamp saturation when it reaches the first value outside a byte */
};

/* Transform mesh triangles, shade visible vertices, and append draw packets to the ordering table. */
void transform_mesh_and_append_draw_packets(OrbitingTeleportEffectBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite, s32 depth_offset) {
    MATRIX saved_matrix;
    s16 depth_bias = depth_offset;
    MeshTransformScratch *scratch;
    s32 shade_base;
    s32 *depth_cue_out;
    s32 *flags_out;
    TeleportMesh *descriptor;
    PackedQuadVertex *vertices;
    TeleportMeshFace *face;
    ProjectedShadedTriangle *prim;
    DrawModeAndTriangle *draw_pair;
    s32 origin_depth;
    s32 saturation_or_shade_offset;
    GameWork *game_work;

    game_work = &g_game_work;
    depth_cue_out = &PACKED_SHADED_QUAD_SCRATCH->depth_cue;

    flags_out = &PACKED_SHADED_QUAD_SCRATCH->gte_flag;
    descriptor = sprite->source;
    vertices = descriptor->vertices;
    face = descriptor->faces;

    PushMatrix();

    scratch = (MeshTransformScratch *)0x1F800000;

    scratch->scale.vx = sprite->scale_x;

    scratch->scale.vy = sprite->scale_y;
    scratch->scale.vz = sprite->offset_x;

    scratch->origin.vx = scratch->local_matrix.t[0] = position->x.w.i;
    scratch->origin.vy = scratch->local_matrix.t[1] = position->y.w.i;
    scratch->origin.vz = scratch->local_matrix.t[2] = position->z.w.i;

    origin_depth = RotTransPers(&scratch->origin, &scratch->origin_screen,
                                &PACKED_SHADED_QUAD_SCRATCH->depth_cue, &PACKED_SHADED_QUAD_SCRATCH->gte_flag);
    scratch->origin_depth = origin_depth - depth_bias;
    ReadRotMatrix(&saved_matrix);
    RotMatrix((SVECTOR *)&sprite->angle_x, &scratch->local_matrix);
    ScaleMatrix(&scratch->local_matrix, &scratch->scale);
    CompMatrix(&saved_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    scratch->ordering_table = &game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    prim = game_work->draw_buffer->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;

    for (;;) {
        scratch->vertices[0].packed.xy = vertices[face->v0].xy;
        scratch->vertices[1].packed.xy = vertices[face->v1].xy;
        scratch->vertices[2].packed.xy = vertices[face->v2].xy;
        scratch->vertices[0].packed.z = vertices[face->v0].z;
        scratch->vertices[1].packed.z = vertices[face->v1].z;
        scratch->vertices[2].packed.z = vertices[face->v2].z;

        scratch->vertex_depth[0] =
            RotTransPers(&scratch->vertices[0].vector, &prim->xy0.word, depth_cue_out, flags_out);
        scratch->vertex_depth[1] =
            RotTransPers(&scratch->vertices[1].vector, &prim->xy1.word, depth_cue_out, flags_out);
        scratch->vertex_depth[2] =
            RotTransPers(&scratch->vertices[2].vector, &prim->xy2.word, depth_cue_out, flags_out);
        scratch->normal_clip = NormalClip(prim->xy0.word, prim->xy1.word, prim->xy2.word);

        if (scratch->normal_clip > 0) {
            scratch->vertex_depth[0] -= depth_bias;
            scratch->vertex_depth[1] -= depth_bias;
            scratch->vertex_depth[2] -= depth_bias;
            if ((u32)scratch->vertex_depth[0] < GPU_ORDER_DEPTH_COUNT) {
                s32 second_delta;
                s32 third_delta;
                s32 depth_or_saturation;

                depth_or_saturation = TELEPORT_SATURATION_BASE;
                shade_base = body->shade_offset;
                depth_or_saturation -= shade_base;
                depth_or_saturation -= (scratch->origin_depth - scratch->vertex_depth[0]) << 5;
                if (depth_or_saturation < TELEPORT_SATURATION_MIN) {
                    depth_or_saturation = TELEPORT_SATURATION_MIN;
                } else if (depth_or_saturation >= TELEPORT_SATURATION_LIMIT) {
                    depth_or_saturation = TELEPORT_SATURATION_MAX;
                }
                saturation_or_shade_offset = depth_or_saturation << 16;
                saturation_or_shade_offset >>= 16;
                convert_hsv_to_rgb(body->hue, saturation_or_shade_offset, HSV_VALUE_MAX, &prim->color0);

                shade_base = TELEPORT_SATURATION_BASE;
                saturation_or_shade_offset = body->shade_offset;
                second_delta = scratch->origin_depth;
                depth_or_saturation = scratch->vertex_depth[1];
                shade_base -= saturation_or_shade_offset;
                second_delta -= depth_or_saturation;
                second_delta <<= 5;
                depth_or_saturation = shade_base - second_delta;
                if (depth_or_saturation < TELEPORT_SATURATION_MIN) {
                    depth_or_saturation = TELEPORT_SATURATION_MIN;
                } else if (depth_or_saturation >= TELEPORT_SATURATION_LIMIT) {
                    depth_or_saturation = TELEPORT_SATURATION_MAX;
                }
                saturation_or_shade_offset = (s16)depth_or_saturation;
                convert_hsv_to_rgb(body->hue, saturation_or_shade_offset, HSV_VALUE_MAX, &prim->color1);

                shade_base = TELEPORT_SATURATION_BASE;
                saturation_or_shade_offset = body->shade_offset;
                third_delta = scratch->origin_depth;
                depth_or_saturation = scratch->vertex_depth[2];
                shade_base -= saturation_or_shade_offset;
                third_delta -= depth_or_saturation;
                third_delta <<= 5;
                depth_or_saturation = shade_base - third_delta;
                if (depth_or_saturation < TELEPORT_SATURATION_MIN) {
                    depth_or_saturation = TELEPORT_SATURATION_MIN;
                } else if (depth_or_saturation >= TELEPORT_SATURATION_LIMIT) {
                    depth_or_saturation = TELEPORT_SATURATION_MAX;
                }
                saturation_or_shade_offset = (s16)depth_or_saturation;
                convert_hsv_to_rgb(body->hue, saturation_or_shade_offset, HSV_VALUE_MAX, &prim->color2);

                SetPolyG3(prim);
                prim->color0.c.cd |= GPU_CODE_SEMI_TRANS;
                AddPrim(scratch->ordering_table + scratch->vertex_depth[0], prim);
                prim++;
                sprite->flags &= ~SPRITE_OFFSCREEN;
                draw_pair = (DrawModeAndTriangle *)prim;
                SetDrawMode(&draw_pair->mode, 0, GPU_DITHER_OFF, 0, NULL);
                AddPrim(scratch->ordering_table + scratch->vertex_depth[0], &draw_pair->mode);
                prim = &draw_pair->triangle;
            }
        }

        if (face->flags >= 0) {
            face++;
            continue;
        }
        break;
    }
    PopMatrix();
    game_work->draw_buffer->packetCursor = prim;
}

/* Advance and damp effect motion, fade its primitive, and mark it expired when its lifetime ends. */
void damp_effect_motion_and_fade(DampedParticleBurstBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_x.v -= position->velocity_x.v >> 3;
    position->velocity_y.v -= position->velocity_y.v >> 3;

    advance_sprite_animation_and_textures(sprite);

    sprite->color.c.r -= sprite->color.c.r / body->remaining_ticks;
    sprite->color.c.g -= sprite->color.c.g / body->remaining_ticks;
    sprite->color.c.b -= sprite->color.c.b / body->remaining_ticks;

    body->remaining_ticks--;
    if (body->remaining_ticks <= 0) {
        if ((body->effect_index == 0) &&
            (body->skip_action_release == 0)) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        NODE_MARK_REMOVE(body);
    }
}

/* Spawn a burst of randomized particles and return the first particle. */
ObjectNodeHeader *spawn_randomized_particle_burst(s16 x, s16 y, s16 z, s32 color, u16 blend_mode,
                                                  s16 play_sound) {
    s32 alloc_flags;
    s32 particle_index;
    s32 remaining;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *particle;
    DampedParticleBurstBody *particle_state;
    ObjectNodeHeader *first_particle;

    first_particle = NULL;
    if (play_sound != BURST_SOUND_OFF) {
        play_sound_if_enabled(AUDIO_POISON);
    }
    particle_index = 0;
    remaining = (rand() & 0xF) | 0x10;
    if (remaining >= 0) {
        do {
            alloc_flags = NODE_WITH_SPRITE;
            if (particle_index != 0) {
                alloc_flags = NODE_WITH_SPRITE | NODE_EVICTABLE;
            }
            particle = alloc_flagged_object_node(alloc_flags);
            if (particle != NULL) {
                particle->update_callback = damp_effect_motion_and_fade;
                register_node(particle, project_sprite_chain);
                position = particle->position;
                position->x.w.i = x;
                position->y.w.i = y;
                position->z.w.i = z;
                position->velocity_x.v += ((rand() & 0x1F) - 0x10) << 14;
                position->velocity_y.v += ((rand() & 0x1F) - 0x10) << 14;
                position->velocity_z.v = ((0 - ((rand() & 0xF) + 0x18)) << 13);
                sprite = particle->sprite;
                select_sprite_source_entry(sprite, &secondary_sprite, 0);
                sprite->color.word = color;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->tpage_abr = blend_mode;
                sprite->clut = 3;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_state = NODE_BODY(particle);
                particle_state->remaining_ticks = (rand() & 0xF) | 0x10;
                particle_state->effect_index = particle_index;
                if (particle_index == 0) {
                    first_particle = particle;
                    g_dungeon_status.activity_counts.parts.pending_action_count++;
                }
            }
            remaining -= 1;
            particle_index += 1;
        } while (remaining >= 0);
    }
    return first_particle;
}

/* VerticalParticleBurstBody.effect_index identifies the particle responsible for the action count. */
#define VERTICAL_BURST_ANCHOR 0 /* Keep this particle until its fade ends and then release the pending action */

/* Advance effect motion, fade its color, and mark it finished when its timer expires. */
void update_falling_fading_effect(VerticalParticleBurstBody *effect_data, ObjectPosition *position,
                                  SpriteFrameState *sprite) {
    u8 brightness;

    position->z.v += position->velocity_z.v;
    position->velocity_z.v += 0x2000;
    advance_sprite_animation_and_textures(sprite);
    brightness = sprite->color.c.r -
                 (sprite->color.c.r / effect_data->remaining_ticks);
    sprite->color.c.r = brightness;
    sprite->color.c.g = brightness;
    sprite->color.c.b = brightness;
    effect_data->remaining_ticks--;
    if (effect_data->remaining_ticks <= 0) {
        if (effect_data->effect_index == VERTICAL_BURST_ANCHOR) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        (NODE_HEADER(effect_data)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Spawn twelve effects at the given position, optionally playing a sound. */
void spawn_vertical_particle_burst(s16 x, s16 y, s16 z, struct SpriteSourceEntry *sprite_source, s16 play_sound) {
    s32 alloc_flags;
    s32 effect_index;
    s32 initial_velocity_z;
    s32 blend_and_ticks;
    SpriteFrameState *sprite;
    DungeonGlobalStatus *dungeon_status;
    ObjectNodeHeader *effect;
    ObjectPosition *transform;
    VerticalParticleBurstBody *effect_state;
    u16 sprite_flags;

    if (play_sound != 0) {
        play_sound_if_enabled(AUDIO_HOLY_BEAM);
    }
    effect_index = 0xB;
    blend_and_ticks = BLEND_ADD;
    dungeon_status = &g_dungeon_status;
    initial_velocity_z = -0x60000;
    while (effect_index >= 0) {
        alloc_flags = NODE_WITH_SPRITE;
        if (effect_index != VERTICAL_BURST_ANCHOR) {
            alloc_flags = NODE_WITH_SPRITE | NODE_EVICTABLE;
            effect = alloc_flagged_object_node(alloc_flags);
        } else {
            effect = alloc_flagged_object_node(alloc_flags);
        }
        if (effect != NULL) {
            s32 color;
            s32 scale;

            effect->update_callback = update_falling_fading_effect;
            register_node(effect, draw_linked_sprites_clipped);
            transform = effect->position;
            transform->x.w.i = x;
            transform->y.w.i = y;
            transform->z.w.i = z;
            transform->velocity_z.v = initial_velocity_z;
            sprite = effect->sprite;
            select_sprite_source_entry(sprite, sprite_source, 0);
            sprite_flags = sprite->flags;
            color = COLOR_NEUTRAL;
            sprite->color.word = color;
            scale = ONE;
            sprite->scale_x = sprite->scale_y = scale;
            effect_state = NODE_BODY(effect);
            sprite->tpage_abr = blend_and_ticks;
            sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->flags = sprite_flags;
            effect_state->remaining_ticks = blend_and_ticks;
            effect_state->effect_index = effect_index;
            if (effect_index == VERTICAL_BURST_ANCHOR) {
                dungeon_status->activity_counts.parts.pending_action_count++;
            }
        }
        initial_velocity_z += 0x8000;
        effect_index -= 1;
    }
}

enum {
    COLLAPSE_WARN = 0,
    COLLAPSE_LOWER = 1,
    COLLAPSE_LEAVE = 2
};

enum {
    COLLAPSE_SHAKE_TICKS = 32,
    COLLAPSE_SHAKE_AMPLITUDE = 8,
    COLLAPSE_FIRST_WARNING = 1,
    COLLAPSE_SECOND_WARNING = 2,
    COLLAPSE_FIRST_DELAY = 128,
    COLLAPSE_SECOND_DELAY = 64,
    COLLAPSE_WHOLE_FLOOR = -1,
    COLLAPSE_INTERIOR_START = 1,
    COLLAPSE_INTERIOR_END = DUNGEON_INTERIOR_END,
    COLLAPSE_EXTRA_PASSES = 16
};

/* The warning that starts a collapse leaves no delay for the next room. */
static __inline__ void display_collapse_warning(GameState *state, u8 *message, const u8 *text,
                                                FloorCollapseWork *collapse, s32 starts_collapse) {
    u8 *cursor = expand_text_control_codes(text, message);

    if (starts_collapse) {
        collapse->message_delay = 0;
    }
    if (!(state->log.head.flags & LOG_PLAYBACK)) {
        cursor = write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, cursor);
        cursor = write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE, cursor);
        cursor = append_native_call_address(clear_counted_action_address, cursor);
    }
    clear_byte_and_advance(cursor);
    display_text_with_fullwidth_adjustment(message);
}

static __inline__ void clear_collapse_tile(DungeonGenerationCell *cells, MapGrid *map, s32 x, s32 y) {
    /* BYTES: With a pointer to the cell the code differs. */
    cells[x + (y << map->shiftX)].flags |= TILE_BLOCKED;
    cells[x + (y << map->shiftX)].flags &= ~TILE_FADE_MASK;
    remove_floor_objects_at_tile(x, y);
    remove_floor_items_at_tile(x, y);
}

/* Multiply a fresh draw of 1 to 8 by the number of earlier passes over this column. */
static __inline__ void lower_collapse_tile(DungeonGenerationCell *cells, MapGrid *map, s32 x, s32 y,
                                           FloorCollapseWork *collapse, s32 column) {
    s32 drop = 8 - (generate_random_value() & 7);
    s32 pass_index = collapse->lower_passes - 1;

    /* BYTES: With a pointer to the cell the code differs. */
    cells[x + (y << map->shiftX)].height -= drop * (pass_index - column);
    cells[x + (y << map->shiftX)].flags &= ~TILE_FADE_MASK;
    cells[x + (y << map->shiftX)].flags |= TILE_BLOCKED;
}

/* slot is that of a familiar, 0 for the player; the start angle depends on it. */
static __inline__ void start_collapse_teleport(ActorRecord *actor, s16 slot) {
    create_orbiting_teleport_effect(actor, teleport_hue_by_class[get_entity_class(actor)], slot, TELEPORT_HOLD_ORBIT);
}

static __inline__ ActorRecord *collapse_familiar(s32 slot) {
    return dungeon_player_actor->actor.tail.player.familiars[slot];
}

static __inline__ void start_familiar_teleport(ActorRecord *familiar, s16 slot) {
    if (familiar != NULL) {
        start_collapse_teleport(familiar, slot);
    }
}

/* After the turn or log limit, warn the player and collapse one room at a time.
 * When no active room remains, the next collapse covers the floor interior. */
void update_floor_collapse(FloorCollapseWork *collapse) {
    GameWork *game;
    DungeonGenerationCell *cells;
    MapGrid *map;
    s32 x, y;
    s32 x1, y1;
    s32 i; /* BYTES: Separate room and column counters compile to other code. */

    game = &g_game_work;
    cells = game->map.cells;
    map = &game->map;

    /* Remember the player action until the turn is quiet enough to count it. */
    if (collapse->phase == COLLAPSE_WARN) {
        DungeonGlobalStatus *status;
        GameState *state;
        ActorRecord *actor;
        s32 room_index;
        u8 *message;
        s32 roll;

        status = &g_dungeon_status;
        if (status->flags & TURN_PLAYER_ACTED) {
            status->flags |= TURN_TIMED_EFFECT_DUE;
        }
        if (!(status->flags & TURN_TIMED_EFFECT_DUE)) {
            return;
        }
        if ((game->controller.held & PAD_START) && !(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
            return;
        }
        if (status->active_actor != NULL ||
            status->pending_display_owner != NULL ||
            (status->flags & TURN_PLAYER_STEP) ||
            status->activity_counts.parts.pending_movement_count != 0 ||
            status->trap_counts.pending_trap_count != 0 ||
            (dungeon_floor_flags & FLOOR_LEVEL_UP_PENDING) ||
            (s16)status->activity_counts.parts.pending_action_count != 0 ||
            (status->flags & (TURN_ACTORS_CHOOSE | TURN_ACTORS_DUE | TURN_PLAYER_ATTACK | TURN_PASS_BUSY))) {
            return;
        }
        status->flags &= ~TURN_TIMED_EFFECT_DUE;
        if (collapse->message_delay != 0) {
            collapse->message_delay--;
            return;
        }

        /* Outside playback the warning holds one action until the button script calls clear_counted_action. */
        play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        start_camera_shake(COLLAPSE_SHAKE_TICKS, COLLAPSE_SHAKE_AMPLITUDE);
        collapse->message_step++;
        state = GAME_STATE;
        if (!(state->log.head.flags & LOG_PLAYBACK)) {
            dungeon_event_pending_flag = 1;
            status->activity_counts.parts.pending_action_count++;
        }

        message = get_unused_text_buffer();
        if (collapse->message_step == COLLAPSE_FIRST_WARNING) {
            display_collapse_warning(state, message, floor_collapse_first_warning_text, collapse, 0);
            collapse->message_delay = COLLAPSE_FIRST_DELAY;
            return;
        }
        if (collapse->message_step == COLLAPSE_SECOND_WARNING) {
            display_collapse_warning(state, message, floor_collapse_second_warning_text, collapse, 0);
            collapse->message_delay = COLLAPSE_SECOND_DELAY;
            return;
        }
        display_collapse_warning(state, message, floor_collapse_third_warning_text, collapse, 1);

        /* The collapse holds a separate action even during playback. */
        collapse->phase = COLLAPSE_LOWER;
        status->activity_counts.parts.pending_action_count++;

        /* BYTES: Removing the increment changes the code even though pass 1 replaces it below. */
        collapse->lower_passes++;

        /* Start at a random slot and wrap once. Include a one-tile border on all four sides. */
        roll = generate_random_value() & 0xFFFF;
        room_index = roll % floor_generation_state.room_count;
        for (i = floor_generation_state.room_count; i > 0; i--) {
            if (dungeon_rooms[room_index].active != ROOM_INACTIVE) {
                DungeonRoom *room = &dungeon_rooms[room_index];

                collapse->room_index = room_index;
                collapse->x0 = room->x - 1;
                collapse->x1 = collapse->x0 + room->w + 2;
                collapse->y0 = room->y - 1;
                collapse->y1 = collapse->y0 + room->h + 2;
                break;
            }
            room_index = (room_index + 1) % floor_generation_state.room_count;
        }
        if (i == 0) {
            collapse->room_index = COLLAPSE_WHOLE_FLOOR;
        }

        collapse->unk_02 = 0x20; /* Purpose unknown. No reader found. */
        collapse->lower_delay = 1;
        collapse->lower_passes = 1;

        /* Block the padded room, or the floor interior if no active room remains. */
        if (collapse->room_index >= 0) {
            x = collapse->x0;
            x1 = collapse->x1;
            y1 = collapse->y1;
            for (; x < x1; x++) {
                for (y = collapse->y0; y < y1; y++) {
                    clear_collapse_tile(cells, map, x, y);
                }
            }
        } else {
            x = COLLAPSE_INTERIOR_START;
            y1 = x1 = COLLAPSE_INTERIOR_END;
            for (; x < x1; x++) {
                for (y = COLLAPSE_INTERIOR_START; y < y1; y++) {
                    clear_collapse_tile(cells, map, x, y);
                }
            }
        }

        /* Check the player first. Only try to move a familiar near the player if the player is safe.
         * Keep the room active for find_padded_rectangle. It returns -1 outside all active padded rooms. */
        room_index = collapse->room_index;
        actor = &dungeon_player_actor->actor;
        collapse->player_in_room = 0;
        do {
            SpriteFrameState *sprite = NODE_HEADER(actor)->sprite;

            if (room_index == find_padded_rectangle(sprite->tile_x, sprite->tile_y)) {
                ActorRecord *target; /* BYTES: Separate familiar and removal locals compile to other code. */

                if (actor->creature.species == MONSTER_PLAYER) {
                    dungeon_floor_flags |= FLOOR_MAP_VIEW_HIDDEN;
                    start_collapse_teleport(actor, 0);
                    target = collapse_familiar(COLLAR_SLOT_RED);
                    start_familiar_teleport(target, COLLAR_SLOT_RED);
                    target = collapse_familiar(COLLAR_SLOT_BLUE);
                    start_familiar_teleport(target, COLLAR_SLOT_BLUE);
                    collapse->player_in_room = 1;
                } else if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
                    if (collapse->player_in_room == 0) {
                        teleport_familiar_near_player(actor, collapse_familiar(COLLAR_SLOT_RED) != actor);
                    }
                } else {
                    if (collapse->player_in_room != 0) {
                        /* BYTES: Clearing turn_fraction and pending_turn_updates separately gives two byte stores. */
                        *(s16 *)&actor->creature.turn_fraction = 0;
                    }

                    /* Resume at the predecessor because unlink_entity_node clears both links. */
                    target = actor;
                    actor = NODE_BODY(actor->creature.previous_actor_header);
                    release_path_tile(target, sprite->tile_x, sprite->tile_y);
                    if ((target->creature.property_flags & ACTOR_STAND_IN) &&
                        target->creature.species == MONSTER_MANOEVA) {
                        g_dungeon_status.activity_counts.parts.pending_action_count++;
                    }
                    detach_record_and_update_slot_state(target);
                    unlink_entity_node(target);
                    NODE_MARK_REMOVE(target);
                }
            }
            actor = NODE_BODY(actor->creature.next_actor_header);
        } while (actor != &dungeon_player_actor->actor);
        if (room_index < 0) {
            return;
        }
        dungeon_rooms[room_index].active = ROOM_INACTIVE;
        return;
    }

    /* Widen the sweep from the left. Each newly reached column draws random steps but drops by zero. */
    if (collapse->phase == COLLAPSE_LOWER) {
        if (collapse->room_index >= 0) {
            x = collapse->x0;
            x1 = collapse->x1;
            y1 = collapse->y1;
            for (i = 0; i < collapse->lower_passes; i++) {
                for (y = collapse->y0; y < y1; y++) {
                    lower_collapse_tile(cells, map, x, y, collapse, i);
                }
                if (++x >= x1) {
                    break;
                }
            }
        } else {
            x = COLLAPSE_INTERIOR_START;
            y1 = x1 = COLLAPSE_INTERIOR_END;
            for (i = 0; i < collapse->lower_passes; i++) {
                for (y = COLLAPSE_INTERIOR_START; y < y1; y++) {
                    lower_collapse_tile(cells, map, x, y, collapse, i);
                }
                if (++x >= x1) {
                    break;
                }
            }
        }

        collapse->lower_delay--;
        if (collapse->lower_delay > 0) {
            return;
        }
        collapse->lower_delay = 1;
        collapse->lower_passes++;
        refresh_packed_grid_nibbles();

        /* The cutoff uses the absolute right edge, even for a narrow room. */
        if (collapse->lower_passes <= x1 + COLLAPSE_EXTRA_PASSES) {
            return;
        }

        /* Keep message_step so the next eligible turn repeats the final warning. */
        if (collapse->player_in_room == 0) {
            collapse->phase = COLLAPSE_WARN;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            return;
        }

        /* Stop the active position and rotation callbacks before leaving. */
        game->view.slot[VIEW_SLOT_POSITION].callback = NULL;
        game->view.slot[VIEW_SLOT_ROTATION].callback = NULL;
        collapse->phase++; /* COLLAPSE_LEAVE */
        return;
    }

    /* Leave the floor. Demos request the title instead of carrying the party forward. */
    if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
        request_scene_dispatch_state(SCENE_TITLE);
        return;
    }
    snapshot_inventory_and_familiars(dungeon_player_actor);
    snapshot_inventory_familiar_records();
    set_music_hold_for_floor_change();

    GAME_STATE->dungeon_floor++;
    current_dungeon_floor = GAME_STATE->dungeon_floor;
    request_scene_dispatch_state(current_scene);
    mark_sprite_resources_for_purge();
    NODE_MARK_REMOVE(collapse);
}

/* The floor collapse task uses a fixed block of node storage. */
#define COLLAPSE_NODE_WORDS 0x10 /* Clear the entire 64-byte collapse node in four-byte words */

/* Create the floor collapse node, whose update routine runs the collapse. */
void start_floor_collapse(void) {
    ObjectNodeHeader *node =
        init_runtime_node_storage(0, &floor_collapse_node.header, COLLAPSE_NODE_WORDS, &scene_object_list_anchor.next);

    node->update_callback = update_floor_collapse;
}

/* Follow chain_next and draw each sprite's parts as a quad grid with zero depth bias. */
s32 draw_linked_sprites_with_zero_depth_adjustment(ActorRecord *actor, ObjectPosition *position,
                                                   SpriteFrameState *sprite) {
    ActorRecord *chain_body = actor;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_sprite_parts_as_quad_grid(chain_body, position, sprite, 0);
        next_node = NODE_HEADER(chain_body)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        chain_body = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

enum {
    GRID_SIDE = 4,
    GRID_FRACTION_BITS = 16,
    GRID_DEPTH_BIAS = 8,
    GRID_UV_MAX = 255
};

static __inline__ void set_grid_transform(SpriteQuadScratch *scratch, const SpriteFrameState *sprite,
                                          const GameWork *work) {
    /* Corner projection adds the geometry offset again. */
    scratch->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
    scratch->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;

    scratch->input.vx = work->view.camera_rotation.parts.camera_rotation_x;
    scratch->input.vy = work->view.camera_rotation.parts.camera_rotation_y;
    scratch->input.vz = work->view.camera_rotation.parts.viewAngle;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z - scratch->input.vy;

    /* Add the deviation of the view angle from the nearest of eight directions. */
    scratch->angles.vy = ((scratch->input.vz + ANGLE_STEP / 2) & (ANGLE_STEP - 1)) - ANGLE_STEP / 2 + sprite->angle_y;

    /* Translate back by the pivot subtracted from each part. */
    scratch->extent_x = scratch->matrix_D0.t[0] = sprite->offset_x;
    scratch->extent_y = scratch->matrix_D0.t[1] = sprite->offset_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);

    /* Reuse the camera slots for the sprite scale. */
    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = 0;
    ScaleMatrix(&scratch->matrix_D0, &scratch->input);
    CompMatrix(&sprite_projection_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
}

static __inline__ void set_grid_columns(SpriteQuadScratch *scratch, s16 first, s16 second) {
    scratch->vertices[0].vx = scratch->vertices[2].vx = first;
    scratch->vertices[1].vx = scratch->vertices[3].vx = second;
}

static __inline__ void set_grid_rows(SpriteQuadScratch *scratch, s16 first, s16 second) {
    scratch->vertices[0].vy = scratch->vertices[1].vy = first;
    scratch->vertices[2].vy = scratch->vertices[3].vy = second;
}

static __inline__ void project_grid_part(SpriteQuadScratch *scratch, const SpritePartCommand *part) {
    s16 first_x;
    s16 first_y;

    scratch->uv_u_start = part->data.texture.u0;
    scratch->uv_v_start = part->data.texture.v0;
    scratch->uv_u_extent = part->data.texture.width;
    scratch->uv_v_extent = part->data.texture.height;

    /* Part and sprite flips on the same axis cancel. */
    if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
        first_x = -part->offset_x - scratch->extent_x;
        set_grid_columns(scratch, first_x, first_x - scratch->uv_u_extent);
    } else {
        first_x = part->offset_x - scratch->extent_x;
        set_grid_columns(scratch, first_x, first_x + scratch->uv_u_extent);
    }

    if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
        first_y = -part->offset_y - scratch->extent_y;
        set_grid_rows(scratch, first_y, first_y - scratch->uv_v_extent);
    } else {
        first_y = part->offset_y - scratch->extent_y;
        set_grid_rows(scratch, first_y, first_y + scratch->uv_v_extent);
    }

    RotTransPers4(&scratch->vertices[0], &scratch->vertices[1],
                  &scratch->vertices[2], &scratch->vertices[3],
                  &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                  &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                  &scratch->depth_cue, &scratch->gte_flag);
}

static __inline__ s32 grid_edge_start(s32 origin, s32 offset) {
    return (origin + offset) << GRID_FRACTION_BITS;
}

/* Screen edges retain 16 fractional bits between cells. */
static __inline__ s32 grid_edge_step(s32 span) {
    return (span << GRID_FRACTION_BITS) / GRID_SIDE;
}

/* Only corners count. A cell can cover the screen and still fail all four tests. */
static __inline__ s32 grid_cell_has_visible_corner(const POLY_FT4 *packet) {
    return SPRITE_ON_SCREEN(packet->x0, packet->y0) |
           SPRITE_ON_SCREEN(packet->x1, packet->y1) |
           SPRITE_ON_SCREEN(packet->x2, packet->y2) |
           SPRITE_ON_SCREEN(packet->x3, packet->y3);
}

static __inline__ s32 ensure_one_texel(s32 start, s32 end) {
    if (start >= end) {
        return start + 1;
    }
    return end;
}

static __inline__ s32 cap_grid_uv(s32 end) {
    if (end > GRID_UV_MAX) {
        return GRID_UV_MAX;
    }
    return end;
}

static __inline__ void fill_grid_packet(POLY_FT4 *packet, const SpriteQuadScratch *scratch,
                                        SpriteFrameState *sprite, const SpritePartCommand *part,
                                        s32 texture_u, s32 texture_v, s32 u_step, s32 v_step) {
    u8 uv_inset;
    s32 u_end;
    s32 v_end;

    /* Actor fades use the code byte as an inset on both far edges.
     * Allow at least one texel before capping the endpoints at the page boundary. */
    uv_inset = sprite->color.c.cd;
    u_end = texture_u + u_step - uv_inset;
    u_end = ensure_one_texel(texture_u, u_end);
    v_end = texture_v + v_step - uv_inset;
    v_end = ensure_one_texel(texture_v, v_end);
    u_end = cap_grid_uv(u_end);
    v_end = cap_grid_uv(v_end);

    packet->u0 = texture_u;
    packet->v0 = texture_v;
    packet->u1 = u_end;
    packet->v1 = texture_v;
    packet->u2 = texture_u;
    packet->v2 = v_end;
    packet->u3 = u_end;
    packet->v3 = v_end;

    setlen(packet, GPU_POLY_FT4_LENGTH);
    sprite->flags &= ~SPRITE_OFFSCREEN;
    packet->clut = sprite->clut + part->clut;
    if (sprite->tpage_abr != 0) {
        packet->tpage = sprite->tpage_abr + (part->tpage & ~BLEND_MASK);
    } else {
        packet->tpage = part->tpage;
    }

    /* Keep the sprite RGB. Only the two flags together enable semi-transparency. */
    packet->color.word = sprite->color.word;
    packet->color.c.cd = GPU_POLY_FT4;
    if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
        if (scratch->sprite_flags & SPRITE_SEMI_TRANS) {
            packet->color.c.cd |= GPU_CODE_SEMI_TRANS;
        } else {
            packet->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
        }
    }
}

/* Project the sprite once and split each textured part into a 4 by 4 grid.
 * Attachment commands can pass the free packet slot to a callback instead. */
void draw_sprite_parts_as_quad_grid(ActorRecord *actor, ObjectPosition *position,
                                    SpriteFrameState *sprite, s16 depth_bias) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GameWork *work = &g_game_work;
    GpuContext *draw_buffer = work->draw_buffer;
    POLY_FT4 *packet;

    /* Start all four texture corners in the local Z = 0 plane. */
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[0].vz = scratch->vertices[1].vz =
        scratch->vertices[2].vz = scratch->vertices[3].vz = 0;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];

    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    packet = draw_buffer->packetCursor;
    scratch->sort_depth = RotTransPers(&scratch->position, &scratch->screen_origin.word,
                                       &scratch->depth_cue, &scratch->gte_flag);

    /* A visible cell clears this flag. Apply the bias only to the ordering bucket. */
    sprite->flags |= SPRITE_OFFSCREEN;
    sprite_projection_matrix.t[2] = scratch->sort_depth * SPRITE_Z_PER_OTZ;
    scratch->sort_depth -= GRID_DEPTH_BIAS + depth_bias;

    /* The unsigned limit rejects negative buckets too. */
    if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
        SpritePartCommand *part;

        PushMatrix();
        set_grid_transform(scratch, sprite, work);

        part = sprite->source;
        scratch->sprite_flags = sprite->flags;
        for (;; part++) {
            if (!(part->flags & SPRITE_PART_CALLBACK)) {
                s32 u_step;
                s32 v_step;
                s32 top_x_step;
                s32 bottom_x_step;
                s32 left_y_step;
                s32 right_y_step;
                s32 left_y;
                s32 right_y;
                s32 next_right_y;
                s32 texture_v;
                s32 row;

                project_grid_part(scratch, part);

                /* UV steps are whole texels. Screen steps are 16.16.
                 * Across columns, X follows edges 0-1 and 2-3. Down rows, Y follows 0-2 and 1-3. */
                u_step = scratch->uv_u_extent / GRID_SIDE;
                v_step = scratch->uv_v_extent / GRID_SIDE;
                top_x_step = grid_edge_step((s16)scratch->projected_vertices[1].point.x -
                                            (s16)scratch->projected_vertices[0].point.x);
                left_y_step = grid_edge_step((s16)scratch->projected_vertices[2].point.y -
                                             (s16)scratch->projected_vertices[0].point.y);
                bottom_x_step = grid_edge_step((s16)scratch->projected_vertices[3].point.x -
                                               (s16)scratch->projected_vertices[2].point.x);
                right_y_step = grid_edge_step((s16)scratch->projected_vertices[3].point.y -
                                              (s16)scratch->projected_vertices[1].point.y);

                /* The bottom of one row becomes the top of the next on each side. */
                texture_v = scratch->uv_v_start;
                left_y = grid_edge_start((s16)scratch->screen_origin.point.y,
                                         (s16)scratch->projected_vertices[0].point.y);
                right_y = grid_edge_start((s16)scratch->screen_origin.point.y,
                                          (s16)scratch->projected_vertices[1].point.y);
                next_right_y = right_y + right_y_step;

                for (row = 0; row < GRID_SIDE;) {
                    s32 column;
                    s32 texture_u;
                    s32 top_x;
                    s32 bottom_x;
                    s32 shared_right_y;

                    /* Restart both X edges and U at the first column. */
                    texture_u = scratch->uv_u_start;
                    top_x = grid_edge_start((s16)scratch->screen_origin.point.x,
                                            (s16)scratch->projected_vertices[0].point.x);
                    bottom_x = grid_edge_start((s16)scratch->screen_origin.point.x,
                                               (s16)scratch->projected_vertices[2].point.x);

                    for (column = 0; column < GRID_SIDE;) {
                        packet->x0 = top_x >> GRID_FRACTION_BITS;
                        packet->x1 = (top_x + top_x_step) >> GRID_FRACTION_BITS;
                        packet->x2 = bottom_x >> GRID_FRACTION_BITS;
                        packet->x3 = (bottom_x + bottom_x_step) >> GRID_FRACTION_BITS;
                        packet->y0 = left_y >> GRID_FRACTION_BITS;
                        packet->y1 = right_y >> GRID_FRACTION_BITS;
                        packet->y2 = (left_y + left_y_step) >> GRID_FRACTION_BITS;
                        packet->y3 = next_right_y >> GRID_FRACTION_BITS;

                        /* A rejected cell leaves the packet slot free for the next one. */
                        if (grid_cell_has_visible_corner(packet)) {
                            fill_grid_packet(packet, scratch, sprite, part,
                                             texture_u, texture_v, u_step, v_step);
                            AddPrim(scratch->ordering_table + scratch->sort_depth, packet);
                            packet++;
                        }

                        column++;
                        texture_u += u_step;
                        top_x += top_x_step;
                        bottom_x += bottom_x_step;
                    }

                    row++;
                    texture_v += v_step;
                    left_y += left_y_step;

                    /* BYTES: Advancing directly gives the same Y but compiles to other code. */
                    shared_right_y = next_right_y;
                    next_right_y += right_y_step;
                    right_y = shared_right_y;
                }
            } else {
                SpritePartCallback draw_callback = part->data.callback;

                if (draw_callback != NULL) {
                    POLY_FT4 *part_or_packet = draw_callback(actor, position, sprite, part, packet);

                    /* The target of a jump is tested for SPRITE_PART_LAST before the advance. */
                    if (SPRITE_PART_IS_JUMP(part_or_packet)) {
                        part = SPRITE_PART_JUMP_TARGET(part_or_packet);
                    } else {
                        packet = part_or_packet;
                    }
                }
            }

            /* SPRITE_PART_LAST is the sign bit, including on a redirected command. */
            if ((s8)part->flags < 0) {
                break;
            }
        }
        PopMatrix();
    }

    work->draw_buffer->packetCursor = packet;
}

/* The word count passed to copy_words_forward covers the entire sprite texture command. */
/* Copy all twelve bytes of the texture command before changing the child sprite coordinates */
#define SPRITE_PART_TEXTURE_WORDS 3

/* Creates a dungeon effect with a central object and up to eleven surrounding children. */
ObjectNodeHeader *create_central_and_child_effects(s16 tile_x, s16 tile_y, s16 z, s16 channels, s16 tile_flag_mode) {
    void *image_data;
    s32 color;
    ObjectNodeHeader *parent;
    ObjectNodeHeader *child;
    CentralChildEffectState *body;
    ObjectPosition *center;
    ObjectPosition *child_coord;
    SpriteFrameState *render;
    s16 child_angle_y;
    s32 remaining;
    s32 angle;

    parent = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (parent != NULL) {
        s16 frame;
        parent->update_callback = update_timed_tile_effect;
        register_node(parent, draw_linked_sprites_clipped);
        color = 0x404040;
        body = NODE_BODY(parent);
        remaining = 0xB;
        child_angle_y = -0xAA7;
        center = parent->position;
        center->x.w.i = tile_center(tile_x);
        angle = 0xEA7;
        center->y.w.i = tile_center(tile_y);
        center->z.w.i = z;
        render = parent->sprite;
        render->source = central_effect_image;
        render->scale_x = render->scale_y = ONE * 3 / 2;
        render->tpage_abr = BLEND_ADD;
        render->offset_y = -5;
        render->color.word = color;
        render->offset_x = -1;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        frame = 0x37;
        body->tile_x = tile_x;
        body->tile_y = tile_y;
        body->channels = channels;
        body->ticks_left = 20;
        body->tile_flag_mode = tile_flag_mode;
        for (; remaining > 0; remaining--) {
            child = alloc_list_node(NODE_WITH_SPRITE, &parent->next);
            if (child != NULL) {
                child->update_callback = update_pulsing_color_fade;
                register_node(child, draw_linked_sprite_parts_as_quads);
                child_coord = child->position;
                child_coord->x.w.i = center->x.w.i + (rcos(angle) >> 7);
                child_coord->y.w.i = center->y.w.i + (rsin(angle) >> 7);
                child_coord->z.w.i = center->z.w.i;
                render = child->sprite;
                render->angle_x = 0xFC00;
                render->angle_y = child_angle_y;
                render->scale_x = 0x410;
                if (body->channels < 0) {
                    render->tpage_abr = BLEND_SUBTRACT;
                }
                body = NODE_BODY(child);
                body->channels = channels;
                image_data = &body->part;
                render->source = image_data;
                copy_words_forward(image_data, central_effect_child_image_template, SPRITE_PART_TEXTURE_WORDS);
                body->part.rect.v0 = frame & TILE_CHILD_V_MASK;
                body->phase = frame;
                body->parent = parent;
            }
            child_angle_y += 0x155;
            angle -= 0x155;
            frame -= 5;
        }
    }
    return parent;
}

/* Update target tracking and smoothly approach its position and transition value. */
void update_target_tracking_and_transition(ViewSlotWork *tracker) {
    GameView *view = &g_game_work.view;
    s16 frames_left;
    s16 target_height;
    ObjectPosition *target_pos;
    ObjectNodeHeader *tracked_object;

    tracked_object = tracker->tracked_node;
    if ((tracked_object != NULL) && (tracked_object->flags & NODE_REMOVE)) {
        ObjectPosition *saved_pos = &effect_saved_position;
        tracker->tracked_node = NULL;
        saved_pos->x.w.i = tracker->target->x.w.i;
        saved_pos->y.w.i = tracker->target->y.w.i;
        saved_pos->z.w.i = tracker->target->z.w.i;
        tracker->target = saved_pos;
    }
    frames_left = tracker->transition_frames_left;
    if (frames_left > 0) {
        view->view_offset.parts.vz +=
            (tracker->target_view_offset_z - view->view_offset.parts.vz) / frames_left;
    } else {
        camera_transition_timer = 0;
    }
    tracker->transition_frames_left--;
    if (tracker->transition_frames_left < -128) {
        tracker->transition_frames_left = -128;
    }
    tracker->target_point.x = tracker->target->x.w.i;
    tracker->target_point.y = tracker->target->y.w.i;
    target_pos = tracker->target;
    target_height =
        sample_terrain_surface_height(target_pos->x.w.i, target_pos->y.w.i, target_pos->z.w.i - HEIGHT_STEP);
    tracker->target_point.z = target_height;
    if (target_height > TERRAIN_NO_FLOOR) {
        tracker->target_point.z = tracker->target->z.w.i;
    }
    view->camera_position.vx +=
        (tracker->target_point.x - view->camera_position.vx) >> 2;
    view->camera_position.vy +=
        (tracker->target_point.y - view->camera_position.vy) >> 2;
    if (camera_height_tracking[0] != 0) {
        view->camera_position.vz +=
            (tracker->target_point.z - view->camera_position.vz) >> 2;
    }
    camera_height_tracking[0] = view->camera_position.vz != tracker->target_point.z;
    view->view_offset.parts.vx >>= 2;
    view->view_offset.parts.vy >>= 2;
}

/* If the target is within 192 units of the player on x and y, makes the camera track it and returns change flags;
 * else returns 0. */
s16 start_camera_tracking_if_near(ObjectNodeHeader *tracked_object, ObjectPosition *target, s32 transition_frames,
                                  s32 view_offset_z) {
    s32 distance;
    s32 target_coord;
    s32 change_flags;
    ObjectPosition *previous_target;
    GameView *view;
    ViewSlotWork *tracker;
    s16 timer_frames;

    distance = view_reference_entity.x.w.i;
    target_coord = target->x.w.i;
    distance -= target_coord;
    if (distance < 0)
        distance = -distance;
    timer_frames = transition_frames;
    if (distance >= 193) {
        return 0;
    }
    distance = view_reference_entity.y.w.i;
    target_coord = target->y.w.i;
    distance -= target_coord;
    if (distance < 0)
        distance = -distance;
    if (distance >= 193) {
        return 0;
    }

    view = &g_game_work.view;
    tracker = &view->slot[VIEW_SLOT_POSITION].work.tracking;
    previous_target = tracker->target;
    tracker->tracked_node = tracked_object;
    tracker->target = target;
    tracker->unk_28 = 0;
    tracker->vector = &tracker->target_point;
    change_flags = previous_target != target;
    if (tracker->mode != VIEW_FOLLOW_TARGET)
        change_flags |= VIEW_WAS_NOT_FOLLOW_TARGET;
    tracker->mode = VIEW_FOLLOW_TARGET;
    tracker->phase = 0;
    tracker->target_view_offset_z = view_offset_z;
    view->slot[VIEW_SLOT_POSITION].callback = update_target_tracking_and_transition;
    if (change_flags & VIEW_TARGET_CHANGED)
        camera_transition_timer = timer_frames;
    tracker->transition_frames_left = transition_frames;
    return change_flags;
}

/* If the point is within 192 units on each horizontal axis, save its coordinates and start camera tracking there. */
void start_camera_tracking_of_point_if_near(ObjectNodeHeader *object, s32 x, s32 y, s32 height, s32 frames_or_distance,
                                            s32 view_offset_z) {
    s32 saved_frames;

    saved_frames = frames_or_distance;
    frames_or_distance = view_reference_entity.x.w.i - x;
    if (frames_or_distance < 0) {
        frames_or_distance = -frames_or_distance;
    }
    if (frames_or_distance < 193) {
        frames_or_distance = view_reference_entity.y.w.i - y;
        if (frames_or_distance < 0) {
            frames_or_distance = -frames_or_distance;
        }
        if (frames_or_distance < 193) {
            ObjectPosition *position = &effect_saved_position;

            position->x.w.i = x;
            position->y.w.i = y;
            position->z.w.i = height;
            start_camera_tracking_if_near(object, position, (s16)saved_frames, view_offset_z);
        }
    }
}

/* For an object near the player, point the camera half a direction offset ahead of source_pos along its facing.
 * Return 0. */
s32 apply_camera_offset_and_select_target(ObjectNodeHeader *object, struct ObjectPosition *source_pos,
                                          s32 transition_frames, s32 view_offset_z) {
    s32 delta;
    s32 source_coord;
    s32 x_offset_index;
    s32 y_offset_index;
    s32 x_offset;
    u16 source_x;
    ActorRecord *actor;
    ObjectPosition *reference_position;
    ObjectPosition *destination;

    reference_position = &view_reference_entity;

    delta = reference_position->x.w.i;
    source_coord = source_pos->x.w.i;
    source_x = source_pos->x.w.i;
    delta -= source_coord;
    if (delta < 0) {
        delta = -delta;
    }
    if (delta < 0xC1) {
        delta = reference_position->y.w.i;
        source_coord = source_pos->y.w.i;
        delta -= source_coord;
        if (delta < 0) {
            delta = -delta;
        }
        if (delta < 0xC1) {
            actor = NODE_BODY(object);
            destination = &effect_saved_position;
            x_offset_index = FACING_DIRECTION(actor->creature.facing);
            x_offset = (s16)direction_x_offsets[x_offset_index] / 2;
            destination->x.w.i = source_x + x_offset;
            y_offset_index = FACING_DIRECTION(actor->creature.facing);
            destination->y.w.i = source_pos->y.w.i + (s16)direction_y_offsets[y_offset_index] / 2;
            destination->z.w.i = source_pos->z.w.i;
            start_camera_tracking_if_near(object, destination, (s16)transition_frames, view_offset_z);
        }
    }
    return 0;
}

/* Process the midpoint of two objects when it is near the reference position. */
void start_camera_tracking_of_midpoint_if_near(SpriteFrameState *start_sprite, SpriteFrameState *end_sprite,
                                               s16 start_height, s16 end_height, s16 transition_frames,
                                               s32 view_offset_z) {
    s32 frame_pad[2];
    s32 coord;
    s32 mid_coord;
    s32 x_distance;
    s32 sign_bit;
    s32 y_distance;
    ObjectPosition *midpoint;

    coord = tile_center(start_sprite->tile_x);
    mid_coord = tile_center(end_sprite->tile_x);
    mid_coord -= coord;
    mid_coord >>= 1;
    coord += mid_coord;
    mid_coord = coord;
    x_distance = view_reference_entity.x.w.i - mid_coord;
    if (x_distance < 0) {
        x_distance = -x_distance;
    }
    if (x_distance < 193) {
        midpoint = &effect_saved_position;
        midpoint->x.w.i = mid_coord;
        coord = tile_center(start_sprite->tile_y);
        mid_coord = tile_center(end_sprite->tile_y);
        mid_coord -= coord;
        sign_bit = (u32)mid_coord >> 31;
        mid_coord += sign_bit;
        mid_coord >>= 1;
        coord += mid_coord;
        mid_coord = coord;
        y_distance = view_reference_entity.y.w.i - mid_coord;
        if (y_distance < 0) {
            y_distance = -y_distance;
        }
        if (y_distance < 193) {
            midpoint->y.w.i = mid_coord;
            midpoint->z.w.i = start_height + ((end_height - start_height) / 2);
            start_camera_tracking_if_near(NULL, midpoint, transition_frames, view_offset_z);
        }
    }
}

/* Eases the camera to its target, the preset pitch and zero yaw, then lets it follow the player and releases one
 * pending action. */
void ease_camera_to_target_then_follow_player(ViewSlotWork *camera) {
    GameView *view = &g_game_work.view;
    s32 state = camera->phase;
    s16 *pitch_presets;

    switch (state) {
    case VIEW_MOVE_IN:
        if (camera->transition_frames_left > 0) {
            s16 half_ticks;
            s16 *pitch_table = camera_pitch_presets;
            camera->depth_offset -= camera->depth_offset >> 2;
            view->view_offset.parts.vz = camera->target_view_offset_z + camera->depth_offset;
            view->camera_rotation.parts.camera_rotation_x +=
                (pitch_table[GAME_STATE->camera_pitch_index] - view->camera_rotation.parts.camera_rotation_x) /
                camera->transition_frames_left;
            view->camera_rotation.parts.viewAngle +=
                (0 - view->camera_rotation.parts.viewAngle) / camera->transition_frames_left;
            view->camera_position.vx +=
                (camera->target->x.w.i - view->camera_position.vx) /
                camera->transition_frames_left;
            view->camera_position.vy +=
                (camera->target->y.w.i - view->camera_position.vy) /
                camera->transition_frames_left;
            half_ticks = camera->transition_frames_left / 2;
            if (half_ticks != 0) {
                view->camera_position.vz +=
                    (camera->target->z.w.i - view->camera_position.vz) / half_ticks;
            }
            camera->transition_frames_left--;
            if (camera->transition_frames_left > 0) {
                return;
            }
        }
        pitch_presets = camera_pitch_presets;
        view->camera_rotation.parts.camera_rotation_x = pitch_presets[GAME_STATE->camera_pitch_index];
        view->camera_rotation.parts.viewAngle = 0;
        view->view_offset.parts.vz = camera->target_view_offset_z;
        camera->phase += 1;
        return;
    case VIEW_START_FOLLOWING:
        start_camera_tracking_if_near(NODE_HEADER(dungeon_player_actor), &view_reference_entity, CAMERA_FOLLOW_FRAMES,
                                      camera_depth_target[0]);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}

/* Runs the selected callback list (after submitting its CD entry) with each entry's stored arguments. */
void run_indexed_callback_list(s16 list_index) {
    IndexedEffectCallbackEntry *entry;

    load_floor_callback_module(special_floor_callback_modules[list_index]);
    entry = special_floor_callback_lists[list_index];
    while (entry->callback != NULL) {
        entry->callback(entry->stored_arg0, entry->stored_arg1, entry->stored_arg2, entry->stored_arg3);
        entry++;
    }
}

/* Electric Shock: queue a quarter of the struck actor's damage on the attacker (less with some shields), unless it
 * would kill or the attacker's gear blocks it. */
s32 prepare_quarter_damage_return(ActorRecord *target, ActorRecord *source) {
    DungeonItemEntry *target_item;
    s16 pending_hp;
    u8 shield_subtype;
    s16 adjustment;

    if (source->creature.talent_flags & TALENT_ELECTRIC_SHOCK) {
        target_item = target->creature.weapon;
        if (target_item != NULL) {
            u8 category_index = target_item->kind;
            u8 item_index = target_item->subtype;
            ItemRecord *records = item_category_groups[category_index].records.full;

            if (!((s16)records[item_index].flags & ITEM_METAL)) {
                return 0;
            }
        }
        pending_hp = target->creature.hp + target->creature.hp_delta;
        if (pending_hp <= 0) {
            return 0;
        }
        adjustment = source->creature.hp_delta >> 2;
        if (adjustment == 0) {
            adjustment = -1;
        }
        if (-pending_hp >= adjustment) {
            return 0;
        }
        if (target->creature.shield != NULL) {
            shield_subtype = target->creature.shield->subtype;
            if (shield_subtype >= ITEM_WOOD_SHIELD && shield_subtype <= ITEM_LEATHER_SHIELD) {
                adjustment = (adjustment - 1) / 2;
            } else if (shield_subtype == ITEM_EARTH_SHIELD) {
                return 0;
            }
        }
        target->creature.hp_delta = adjustment;
        g_dungeon_status.pending_display_owner = NODE_HEADER(target);
        target->creature.target = NULL;
        create_textured_ellipse_effect(NODE_HEADER(target)->position, target);
        play_sound_if_enabled(AUDIO_DAMAGE_RETURN);
        target->creature.state_flags |= ACTOR_HURT_BY_EFFECT;
        if (target->creature.species == MONSTER_PLAYER) {
            pending_player_damage_kind = 2;
        }
        return 1;
    }
    return 0;
}
