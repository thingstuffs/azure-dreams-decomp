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


   /* The mesh renderer gets its draw buffer from g_game_work. */

/* A draw mode and the place of the next triangle behind it. */
typedef struct DrawModeAndTriangle {
    DR_MODE mode;
    ProjectedShadedTriangle triangle;
} DrawModeAndTriangle;

/* Transform mesh triangles, shade visible vertices, and append draw packets to the ordering table. */
void transform_mesh_and_append_draw_packets(OrbitingTeleportEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite, s32 depth_offset)
{
    MATRIX saved_matrix;
    s16 depth_bias = depth_offset;
    MeshTransformScratch *scratch;
    s32 shade_base;
    void *perspective_out;
    void *flags_out;
    TeleportMesh *descriptor;
    PackedQuadVertex *vertices;
    TeleportMeshFace *face;
    ProjectedShadedTriangle *prim;
    DrawModeAndTriangle *step;
    s32 result;
    s32 shade_arg;
    GameWork *global_base;

    global_base = &g_game_work;
    perspective_out = &PACKED_SHADED_QUAD_SCRATCH->depth_cue;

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

    result = RotTransPers(&scratch->origin, &scratch->origin_screen,
                           &PACKED_SHADED_QUAD_SCRATCH->depth_cue, &PACKED_SHADED_QUAD_SCRATCH->gte_flag);
    scratch->origin_depth = result - depth_bias;
    ReadRotMatrix(&saved_matrix);
    RotMatrix((SVECTOR *)&sprite->angle_x, &scratch->local_matrix);
    ScaleMatrix(&scratch->local_matrix, &scratch->scale);
    CompMatrix(&saved_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    scratch->ordering_table = &global_base->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    prim = global_base->draw_buffer->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;

    for (;;) {
        scratch->vertices[0].packed.xy = vertices[face->v0].xy;
        scratch->vertices[1].packed.xy = vertices[face->v1].xy;
        scratch->vertices[2].packed.xy = vertices[face->v2].xy;
        scratch->vertices[0].packed.z = vertices[face->v0].z;
        scratch->vertices[1].packed.z = vertices[face->v1].z;
        scratch->vertices[2].packed.z = vertices[face->v2].z;

        scratch->vertex0_depth = RotTransPers(&scratch->vertices[0].vector, &prim->xy0.word, perspective_out, flags_out);
        scratch->vertex1_depth = RotTransPers(&scratch->vertices[1].vector, &prim->xy1.word, perspective_out, flags_out);
        scratch->vertex2_depth = RotTransPers(&scratch->vertices[2].vector, &prim->xy2.word, perspective_out, flags_out);
        scratch->normal_clip = NormalClip(prim->xy0.word, prim->xy1.word, prim->xy2.word);

        if (scratch->normal_clip > 0) {
            scratch->vertex0_depth -= depth_bias;
            scratch->vertex1_depth -= depth_bias;
            scratch->vertex2_depth -= depth_bias;
            if ((u32)scratch->vertex0_depth < GPU_ORDER_DEPTH_COUNT) {
                s32 second_delta;
                s32 third_delta;
                s32 shade;

                shade = 0x100;
                shade_base = body->shade_offset;
                shade -= shade_base;
                shade -= (scratch->origin_depth - scratch->vertex0_depth) << 5;
                if (shade < 0x20) {
                    shade = 0x20;
                } else if (shade >= 0x100) {
                    shade = 0xFF;
                }
                shade_arg = shade << 16;
                shade_arg >>= 16;
                convert_hsv_to_rgb(body->hue, shade_arg, 0xFF, &prim->color0);

                shade_base = 0x100;
                shade_arg = body->shade_offset;
                second_delta = scratch->origin_depth;
                shade = scratch->vertex1_depth;
                shade_base -= shade_arg;
                second_delta -= shade;
                second_delta <<= 5;
                shade = shade_base - second_delta;
                if (shade < 0x20) {
                    shade = 0x20;
                } else if (shade >= 0x100) {
                    shade = 0xFF;
                }
                shade_arg = (s16)shade;
                convert_hsv_to_rgb(body->hue, shade_arg, 0xFF, &prim->color1);

                shade_base = 0x100;
                shade_arg = body->shade_offset;
                third_delta = scratch->origin_depth;
                shade = scratch->vertex2_depth;
                shade_base -= shade_arg;
                third_delta -= shade;
                third_delta <<= 5;
                shade = shade_base - third_delta;
                if (shade < 0x20) {
                    shade = 0x20;
                } else if (shade >= 0x100) {
                    shade = 0xFF;
                }
                shade_arg = (s16)shade;
                convert_hsv_to_rgb(body->hue, shade_arg, 0xFF, &prim->color2);

                SetPolyG3(prim);
                prim->color0.c.code |= GPU_CODE_SEMI_TRANS;
                AddPrim(scratch->ordering_table + scratch->vertex0_depth, prim);
                prim++;
                sprite->flags &= ~SPRITE_OFFSCREEN;
                step = (DrawModeAndTriangle *)prim;
                SetDrawMode(&step->mode, 0, 0, 0, 0);
                AddPrim(scratch->ordering_table + scratch->vertex0_depth, &step->mode);
                prim = &step->triangle;
            }
        }

        if (face->flags >= 0) {
            face++;
            continue;
        }
        break;
    }
    PopMatrix();
    global_base->draw_buffer->packetCursor = prim;
}


/* Advance and damp effect motion, fade its primitive, and mark it expired when its lifetime ends. */
void damp_effect_motion_and_fade(DampedParticleBurstBody *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v -= motion->velocity_x.v >> 3;
    motion->velocity_y.v -= motion->velocity_y.v >> 3;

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

struct Dst;
struct Elem;


/* Spawn a burst of randomized particles and return the first particle. */
void *spawn_randomized_particle_burst(s16 x, s16 y, s16 z, s32 color, u16 blend_mode, s16 play_sound) {
    s32 alloc_flags;
    s32 particle_index;
    s32 remaining;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *particle;
    DampedParticleBurstBody *particle_state;
    void *first_particle;

    first_particle = 0;
    if (play_sound != 0) {
        play_sound_if_enabled(0x608);
    }
    particle_index = 0;
    remaining = (rand() & 0xF) | 0x10;
    if (remaining >= 0) {
        do {
            alloc_flags = NODE_WITH_SPRITE;
            if (particle_index != 0) {
                alloc_flags = NODE_WITH_SPRITE | NODE_EVICTABLE;
            }
            particle = allocate_flagged_object_node(alloc_flags);
            if (particle != 0) {
                particle->update_callback = damp_effect_motion_and_fade;
                register_node(particle, project_sprite_chain);
                position = particle->position;
                position->x.w.i = x;
                position->y.w.i = y;
                position->z.w.i = z;
                position->velocity_x.v = (position->velocity_x.v + (((rand() & 0x1F) - 0x10) << 0xE));
                position->velocity_y.v = (position->velocity_y.v + (((rand() & 0x1F) - 0x10) << 0xE));
                position->velocity_z.v = ((0 - ((rand() & 0xF) + 0x18)) << 0xD);
                sprite = particle->sprite;
                select_record_entry_and_value(sprite, &secondary_sprite, 0);
                sprite->color.word = color;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->tpage_abr = blend_mode;
                sprite->clut = 3;
                sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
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


/* Advance effect motion, fade its color, and mark it finished when its timer expires. */
void advance_effect_motion_and_fade(VerticalParticleBurstBody *effect_data, ObjectPosition *motion,
                                    SpriteFrameState *sprite) {
    u8 brightness;

    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += 0x2000;
    advance_sprite_animation_and_textures(sprite);
    brightness = sprite->color.c.r
        - (sprite->color.c.r / effect_data->remaining_ticks);
    sprite->color.c.r = brightness;
    sprite->color.c.g = brightness;
    sprite->color.c.b = brightness;
    effect_data->remaining_ticks--;
    if (effect_data->remaining_ticks <= 0) {
        if (effect_data->effect_index == 0) {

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
    s32 effect_offset;
    s32 size;
    SpriteFrameState *sprite;
    DungeonGlobalStatus *counter;
    ObjectNodeHeader *effect;
    ObjectPosition *transform;
    VerticalParticleBurstBody *effect_state;
    u16 sprite_flags;

    if (play_sound != 0) {
        play_sound_if_enabled(0x816);
    }
    effect_index = 0xB;
    size = 0x20;
    counter = &g_dungeon_status;
    effect_offset = -0x60000;
    while (effect_index >= 0) {
        alloc_flags = NODE_WITH_SPRITE;
        if (effect_index != 0) {
            alloc_flags = NODE_WITH_SPRITE | NODE_EVICTABLE;
            effect = allocate_flagged_object_node(alloc_flags);
        } else {
            effect = allocate_flagged_object_node(alloc_flags);
        }
        if (effect != 0) {
            s32 color;
            s32 scale;

            effect->update_callback = advance_effect_motion_and_fade;
            register_node(effect, draw_linked_sprites_clipped);
            transform = effect->position;
            transform->x.w.i = x;
            transform->y.w.i = y;
            transform->z.w.i = z;
            transform->velocity_z.v = effect_offset;
            sprite = effect->sprite;
            select_record_entry_and_value(sprite, sprite_source, 0);
            sprite_flags = sprite->flags;
            color = COLOR_NEUTRAL;
            sprite->color.word = color;
            scale = ONE;
            sprite->scale_x = sprite->scale_y = scale;
            effect_state = NODE_BODY(effect);
            sprite->tpage_abr = size;
            sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->flags = sprite_flags;
            effect_state->remaining_ticks = size;
            effect_state->effect_index = effect_index;
            if (effect_index == 0) {
                counter->activity_counts.parts.pending_action_count++;
            }
        }
        effect_offset += 0x8000;
        effect_index -= 1;
    }
}




#define CELL(xx, yy) (cells[(xx) + ((yy) << fld->shiftX)])

/* Displays timed messages, clears and lowers a selected room, and handles the player's floor transition. */
void update_floor_collapse(FloorCollapseWork *w) {
    u8 code;
    GameWork *ctx;
    TerrainMapCell *cells;
    MapGrid *fld;
    DungeonGlobalStatus *status;
    GameState *sys;
    DungeonRoom *room;
    DungeonFloorGenerationState *floor_state;
    DungeonFloorGenerationState *cnt2;
    DungeonRoom *rooms;
    DungeonRoom *rbase;
    DungeonRoom *rm;
    ActorRecord *e;
    SpriteFrameState *ep;
    ActorRecord *q;
    ActorRecord *p;
    s16 *tbl;
    s32 phase0;
    s32 phase;
    void *hnd;
    void *r;
    s32 v;
    s32 x, y, x1, y1, loop_count;
    s32 mode;
    s16 t;
    s32 rv;
    s32 cc;
    s32 ea;
    s32 eb;
    s32 ch;
    u16 f;
    u16 a;

    ctx = &g_game_work;
    phase0 = w->phase;
    cells = ctx->map.cells;
    fld = &ctx->map;
    if (phase0 == 0) {
        status = &g_dungeon_status;
        f = status->flags;
        if (f & TURN_PLAYER_ACTED) {
            status->flags = f | TURN_TIMED_EFFECT_DUE;
        }
        a = status->flags;
        if (!(a & TURN_TIMED_EFFECT_DUE)) {
            return;
        }
        if ((ctx->buttons & PAD_START) && !(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
            return;
        }
        if (status->active_actor != 0) {
            return;
        }
        if (status->pending_display_owner != 0) {
            return;
        }
        if (a & TURN_PLAYER_STEP) {
            return;
        }
        if (status->activity_counts.parts.pending_movement_count != 0) {
            return;
        }
        if (status->trap_counts.pending_trap_count != 0) {
            return;
        }
        if (dungeon_floor_flags & FLOOR_LEVEL_UP_PENDING) {
            return;
        }
        if ((s16)status->activity_counts.parts.pending_action_count != 0) {
            return;
        }
        if (a & (TURN_ACTORS_CHOOSE | TURN_ACTORS_DUE | TURN_PLAYER_ATTACK | TURN_PASS_BUSY)) {
            return;
        }
        status->flags = a & ~TURN_TIMED_EFFECT_DUE;
        if (w->message_delay != 0) {
            w->message_delay--;
            return;
        }
        play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        start_camera_shake(0x20, 8);
        w->message_step++;
        sys = GAME_STATE;
        if (!(sys->log.head.flags & LOG_PLAYBACK)) {
            dungeon_event_pending_flag = 1; status->activity_counts.parts.pending_action_count++;
        }
        phase = 1;
        hnd = get_unused_text_buffer();
        v = w->message_step;
        if (v == phase) {
            r = expand_text_control_codes(floor_collapse_first_warning_text, hnd);
            if (!(sys->log.head.flags & LOG_PLAYBACK)) {
                r = write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, r);
                r = write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE, r);
                r = copy_four_text_bytes(clear_counted_action_address, r);
            }
            clear_byte_and_advance(r);
            display_text_with_fullwidth_adjustment(hnd);
            w->message_delay = 0x80;
            return;
        }
        if (v != 2) {
            goto L_third;
        }
        r = expand_text_control_codes(floor_collapse_second_warning_text, hnd);
        if (!(sys->log.head.flags & LOG_PLAYBACK)) {
            r = write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, r);
            r = write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE, r);
            r = copy_four_text_bytes(clear_counted_action_address, r);
        }
        clear_byte_and_advance(r);
        display_text_with_fullwidth_adjustment(hnd);
        w->message_delay = 0x40;
        return;
L_found:
        w->room_index = phase;
        t = room->x;
        t--;
        w->x0 = t;
        w->x1 = t + room->w + 2;
        t = room->y;
        t--;
        w->y0 = t;
        w->y1 = t + room->h + 2;
        goto L_zero;
L_third:
        r = expand_text_control_codes(floor_collapse_third_warning_text, hnd);
        w->message_delay = 0;
        if (!(sys->log.head.flags & LOG_PLAYBACK)) {
            r = write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, r);
            r = write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE, r);
            r = copy_four_text_bytes(clear_counted_action_address, r);
        }
        clear_byte_and_advance(r);
        display_text_with_fullwidth_adjustment(hnd);
        w->phase = phase;
        status->activity_counts.parts.pending_action_count++;
        w->lower_passes++;
        rv = generate_random_value() & 0xFFFF;
        floor_state = &floor_generation_state;
        cc = floor_state->room_count;
        phase = rv % cc;
        loop_count = cc;
        if (loop_count > 0) {
            rbase = dungeon_rooms;
            cnt2 = floor_state;
            do {
                if (rbase[phase].active != 0) {
                    room = &rbase[phase];
                    goto L_found;
                }
                loop_count--;
                phase = (phase + 1) % cnt2->room_count;
            } while (loop_count > 0);
        }
L_zero:
        if (loop_count == 0) {
            w->room_index = -1;
        }
        v = w->room_index;
        w->unk_02 = 0x20;
        w->lower_delay = 1;
        w->lower_passes = 1;
        if (v >= 0) {
            x = w->x0;
            x1 = w->x1;
            y1 = w->y1;
            if (x < x1) {
                do {
                    y = w->y0;
                    if (y < y1) {
                        do {
                            CELL(x, y).flags |= TILE_BLOCKED;
                            CELL(x, y).flags &= ~TILE_FADE_MASK;
                            remove_floor_objects_at_tile(x, y);
                            remove_floor_items_at_tile(x, y);
                            y++;
                        } while (y < y1);
                    }
                    x++;
                } while (x < x1);
            }
        } else {
            x = 1;
            y1 = x1 = 63;
            while (x < x1) {
                y = 1;
                if (y < y1) {
                    do {
                        CELL(x, y).flags |= TILE_BLOCKED;
                        CELL(x, y).flags &= ~TILE_FADE_MASK;
                        remove_floor_objects_at_tile(x, y);
                        remove_floor_items_at_tile(x, y);
                        y++;
                    } while (y < y1);
                }
                x++;
            }
        }
        tbl = teleport_hue_by_class;
        phase = w->room_index;
        e = dungeon_player_actor;
        w->player_in_room = 0;
        do {
            ep = NODE_HEADER(e)->sprite;
            if (phase == find_padded_rectangle(ep->tile_x, ep->tile_y)) {
                if (e->creature.species == 0) {
                    ActorRecord *p2;

                    dungeon_floor_flags |= FLOOR_MAP_VIEW_HIDDEN;
                    create_orbiting_teleport_effect(e, tbl[get_entity_class(e)], 0, 0);
                    p = dungeon_player_actor;
                    q = p->tail.player.familiars[0];
                    if (q != 0) {
                        create_orbiting_teleport_effect(q, tbl[get_entity_class(q)], 0, 0);
                    }
                    p2 = dungeon_player_actor;
                    q = p2->tail.player.familiars[1];
                    if (q != 0) {
                        create_orbiting_teleport_effect(q, tbl[get_entity_class(q)], 1, 0);
                    }
                    w->player_in_room = 1;
                } else if (e->creature.property_flags & ACTOR_PARTY_MEMBER) {
                    if (w->player_in_room == 0) {
                        teleport_familiar_near_player(e, dungeon_player_actor->tail.player.familiars[0] != e);
                    }
                } else {
                    if (w->player_in_room != 0) {
                        /* BYTES: Both adjacent action bytes are cleared with one halfword store. Separate members produce two byte stores. */
                        *(s16 *)&e->creature.turn_fraction = 0;
                    }
                    q = e;
                    ea = ep->tile_x;
                    eb = ep->tile_y;
                    mode = TILE_OTHER_SIDE_COUNT_MASK;
                    e = NODE_BODY(e->creature.previous_actor_header);
                    if (q->creature.state_flags & ACTOR_PLAYER_SIDE) {
                        mode = TILE_PLAYER_SIDE_COUNT_MASK;
                    }
                    update_map_cell_flags_with_item_limit(ea, eb, mode);
                    if ((q->creature.property_flags & ACTOR_STAND_IN) && q->creature.species == MONSTER_MANOEVA) {
                        g_dungeon_status.activity_counts.parts.pending_action_count++;
                    }
                    detach_record_and_update_slot_state(q);
                    unlink_entity_node(q);
                    NODE_MARK_REMOVE(q);
                }
            }
            e = NODE_BODY(e->creature.next_actor_header);
        } while (e != dungeon_player_actor);
        if (phase < 0) {
            return;
        }
        rooms = dungeon_rooms;
        rm = &rooms[phase];
        rm->active = 0;
        return;
    }
    if (phase0 == 1) {
        if (w->room_index >= 0) {
            x = w->x0;
            x1 = w->x1;
            y1 = w->y1;
            loop_count = 0;
            if (w->lower_passes > 0) {
                do {
                    y = w->y0;
                    if (y < y1) {
                        do {
                            s32 mul8 = 8 - (generate_random_value() & 7);
                            s32 dec = w->lower_passes - 1;
                            CELL(x, y).height_offset -= mul8 * (dec - loop_count);
                            CELL(x, y).flags &= ~TILE_FADE_MASK;
                            CELL(x, y).flags |= TILE_BLOCKED;
                            y++;
                        } while (y < y1);
                    }
                    x++;
                    if (x >= x1) {
                        break;
                    }
                    loop_count++;
                } while (loop_count < w->lower_passes);
            }
        } else {
            x = 1;
            y1 = x1 = 63;
            loop_count = 0;
            if (w->lower_passes > 0) {
                do {
                    y = 1;
                    if (y < y1) {
                        do {
                            s32 mul8 = 8 - (generate_random_value() & 7);
                            s32 dec = w->lower_passes - 1;
                            CELL(x, y).height_offset -= mul8 * (dec - loop_count);
                            CELL(x, y).flags &= ~TILE_FADE_MASK;
                            CELL(x, y).flags |= TILE_BLOCKED;
                            y++;
                        } while (y < y1);
                    }
                    x++;
                    if (x >= x1) {
                        break;
                    }
                    loop_count++;
                } while (loop_count < w->lower_passes);
            }
        }
        w->lower_delay--;
        if (w->lower_delay > 0) {
            return;
        }
        w->lower_delay = 1;
        w->lower_passes++;
        refresh_packed_grid_nibbles();
        if (!((x1 + 16) < w->lower_passes)) {
            return;
        }
        if (w->player_in_room == 0) {
            w->phase = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            return;
        }
        ctx->view.slot[0].callback = 0;
        ctx->view.slot[2].callback = 0;
        w->phase++;
        return;
    }
    if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
        request_scene_dispatch_state(SCENE_TITLE);
        return;
    }
    snapshot_inventory_and_familiars((dungeon_player_actor));
    snapshot_inventory_familiar_records();
    set_music_hold_for_floor_change();

    ch = GAME_STATE->dungeon_floor;
    code = current_scene;
    ch++;
    GAME_STATE->dungeon_floor = ch;
    ch = code;
    current_dungeon_floor = GAME_STATE->dungeon_floor;
    request_scene_dispatch_state(ch);
    mark_sprite_resources_for_purge();
    NODE_MARK_REMOVE(w);
}


/* Install the effect opcode dispatcher on a node in caller-owned storage. */
void create_record_with_effect_callback(void) {
    ObjectNodeHeader *node = initialize_runtime_node_storage(0, &floor_collapse_node.header, 0x10, &scene_object_list_anchor.next);

    node->update_callback = update_floor_collapse;
}

/* Process each linked state with draw_sprite_parts_as_quad_grid in mode zero. */
s32 draw_linked_sprites_with_zero_depth_adjustment(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *state = actor;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_sprite_parts_as_quad_grid(state, position, sprite, 0);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            return 0;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}


/* Draws sprite parts as a 4-by-4 grid of textured quads, invoking custom part callbacks. */
void draw_sprite_parts_as_quad_grid(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GpuContext *state;
    GameWork *render_globals;
    POLY_FT4 *packet_next;
    s16 local_y;
    s16 local_x;
    SpritePartCallback draw_callback;
    s32 top_visible;
    s32 three_visible;
    s32 top_dx;
    s32 left_dy;
    s32 bottom_dx;
    s32 right_dy;
    s32 height;
    s32 left_dy_fixed;
    s32 right_dy_fixed;
    s32 bottom_left_visible;
    s32 top_dx_fixed;
    s32 bottom_dx_fixed;
    s32 top_left_visible;
    s32 next_right_y;
    s32 right_y;
    s32 column;
    s32 texture_u;
    s32 texture_v;
    s32 bottom_x;
    s32 top_x;
    s32 left_y;
    s32 bottom_y;
    s32 row;
    s32 bottom_x_step;
    s32 top_x_step;
    s32 left_y_step;
    s32 u_step;
    s32 v_step;
    s32 right_y_step;
    s32 width;
    s32 top_right_visible;
    POLY_FT4 *result;
    s32 saved_right_y;
    s32 part_flags;
    s32 bottom_right_visible;
    s32 u_end;
    s32 v_end;
    u16 center_x;
    u16 projected_left_x;
    u16 center_y;
    u16 tpage;
    u32 clut;
    u32 flipped_width;
    u32 normal_width;
    u32 clip_y;
    u32 flipped_height;
    u32 normal_height;
    u32 sprite_flags;
    s32 angle_offset;
    u32 origin_x;
    u32 origin_y;
    u16 projected_left_y;
    u16 projected_right_y;
    u16 draw_flags;
    s8 command;
    u32 depth;
    u32 sort_depth;
    u32 bottom_clip_y;
    u8 uv_inset;
    SpritePartCommand *part;

    render_globals = &g_game_work;
    state = g_game_work.draw_buffer;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    packet_next = state->packetCursor;
    scratch->sort_depth = RotTransPers(&scratch->position, &scratch->screen_origin.word, &scratch->depth_cue, &scratch->gte_flag);
    sprite->flags |= SPRITE_OFFSCREEN;
    sprite_projection_matrix.t[2] = scratch->sort_depth * 4;
    depth = scratch->sort_depth - 8;
    sort_depth = depth - depth_bias;
    scratch->sort_depth = sort_depth;
    if (sort_depth < GPU_ORDER_DEPTH_LIMIT) {
        PushMatrix();
        scratch->screen_origin.point.x -= 0xA0;
        scratch->screen_origin.point.y -= 0x78;
        scratch->input.vx = render_globals->view.camera_rotation.parts.camera_rotation_x;
        scratch->input.vy = render_globals->view.camera_rotation.parts.camera_rotation_y;
        scratch->input.vz = render_globals->view.camera_rotation.parts.viewAngle;
        scratch->angles.vx = sprite->angle_x;
        scratch->angles.vz = sprite->angle_z - scratch->input.vy;
        scratch->angles.vy = ((scratch->input.vz + 0x100) & 0x1FF)
            + (angle_offset = sprite->angle_y - 0x100);
        origin_x = sprite->offset_x;
        scratch->matrix_D0.t[0] = origin_x;
        scratch->extent_x = origin_x;
    /* Written this way to match the original; the simpler form does not. */
        origin_y = sprite->offset_y;
        scratch->matrix_D0.t[1] = origin_y;
        scratch->extent_y = origin_y;
        RotMatrix(&scratch->angles, &scratch->matrix_D0);
    /* Written this way to match the original; the simpler form does not. */
        scratch->input.vx = sprite->scale_x;
        scratch->input.vy = sprite->scale_y;
        scratch->input.vz = 0;
        ScaleMatrix(&scratch->matrix_D0, &scratch->input);
        CompMatrix(&sprite_projection_matrix, &scratch->matrix_D0, &scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);
        sprite_flags = sprite->flags;
        part = sprite->source;
        scratch->sprite_flags = sprite_flags;
        do {
            if (!(part->flags & SPRITE_PART_CALLBACK)) {
                scratch->uv_u_start = part->data.texture.u0;
                scratch->uv_v_start = part->data.texture.v0;
                scratch->uv_u_extent = part->data.texture.width;
                scratch->uv_v_extent = part->data.texture.height;
                if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                    local_x = (0 - part->offset_x) - scratch->extent_x;
                    flipped_width = (u16)scratch->uv_u_extent;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = local_x;
                    local_x -= flipped_width;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = local_x;
                } else {
                    local_x = part->offset_x - scratch->extent_x;
                    normal_width = (u16)scratch->uv_u_extent;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = local_x;
                    local_x += normal_width;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = local_x;
                }
                if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                    local_y = (0 - part->offset_y) - scratch->extent_y;
                    flipped_height = (u16)scratch->uv_v_extent;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = local_y;
                    local_y -= flipped_height;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = local_y;
                } else {
                    local_y = part->offset_y - scratch->extent_y;
                    normal_height = (u16)scratch->uv_v_extent;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = local_y;
                    local_y += normal_height;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = local_y;
                }
                RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                    &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                    &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                    &scratch->depth_cue, &scratch->gte_flag);
                width = scratch->uv_u_extent;
                if (width < 0) {
                    width += 3;
                }
                height = scratch->uv_v_extent;
                u_step = width >> 2;
                if (height < 0) {
                    height += 3;
                }
                top_dx = (s16)scratch->projected_vertices[1].point.x - (s16)scratch->projected_vertices[0].point.x;
                top_dx_fixed = top_dx << 0x10;
                v_step = height >> 2;
                if (top_dx_fixed < 0) {
                    top_dx_fixed += 3;
                }
                projected_left_y = scratch->projected_vertices[0].point.y;
                left_dy = (s16)scratch->projected_vertices[2].point.y - (s16)projected_left_y;
                left_dy_fixed = left_dy << 0x10;
                top_x_step = top_dx_fixed >> 2;
                if (left_dy_fixed < 0) {
                    left_dy_fixed += 3;
                }
                bottom_dx = (s16)scratch->projected_vertices[3].point.x - (s16)scratch->projected_vertices[2].point.x;
                bottom_dx_fixed = bottom_dx << 0x10;
                left_y_step = left_dy_fixed >> 2;
                if (bottom_dx_fixed < 0) {
                    bottom_dx_fixed += 3;
                }
                projected_right_y = scratch->projected_vertices[1].point.y;
                right_dy = (s16)scratch->projected_vertices[3].point.y - (s16)projected_right_y;
                right_dy_fixed = right_dy << 0x10;
                bottom_x_step = bottom_dx_fixed >> 2;
                if (right_dy_fixed < 0) {
                    right_dy_fixed += 3;
                }
                row = 0;
                right_y_step = right_dy_fixed >> 2;
                center_y = scratch->screen_origin.point.y;
                texture_v = scratch->uv_v_start;
                left_y = ((s16)center_y + (s16)projected_left_y) << 0x10;
                right_y = ((s16)center_y + (s16)projected_right_y) << 0x10;
                next_right_y = right_y + right_y_step;
                do {
                    column = 0;
                    bottom_y = next_right_y >> 0x10;
                    bottom_clip_y = (bottom_y + 0x20) & 0xFFFF;
                    center_x = scratch->screen_origin.point.x;
                    texture_u = scratch->uv_u_start;
                    projected_left_x = scratch->projected_vertices[0].point.x;
                    top_x = ((s16)center_x + (s16)projected_left_x) << 0x10;
                    bottom_x = ((s16)center_x + (s16)scratch->projected_vertices[2].point.x) << 0x10;
                    do {
                        top_left_visible = 0;
                        packet_next->x0 = top_x >> 0x10;
                        packet_next->x1 = (top_x + top_x_step) >> 0x10;
                        packet_next->x2 = bottom_x >> 0x10;
                        packet_next->x3 = (bottom_x + bottom_x_step) >> 0x10;
                        packet_next->y0 = left_y >> 0x10;
                        packet_next->y1 = right_y >> 0x10;
                        packet_next->y2 = (left_y + left_y_step) >> 0x10;
                        packet_next->y3 = bottom_y;
                        if (packet_next->x0 >= -0x20 && packet_next->x0 <= 0x160) {
                            clip_y = (u16)(packet_next->y0 + 0x20);
                            top_left_visible = clip_y < 0x121U;
                        }
                        top_right_visible = 0;
                        if (packet_next->x1 >= -0x20 && packet_next->x1 <= 0x160) {
                            clip_y = (u16)(packet_next->y1 + 0x20);
                            top_right_visible = clip_y < 0x121U;
                        }
                        bottom_left_visible = 0;
                        top_visible = top_left_visible | top_right_visible;
                        if (packet_next->x2 >= -0x20 && packet_next->x2 <= 0x160) {
                            clip_y = (u16)(packet_next->y2 + 0x20);
                            bottom_left_visible = clip_y < 0x121U;
                        }
                        bottom_right_visible = 0;
                        three_visible = top_visible | bottom_left_visible;
                        if (packet_next->x3 >= -0x20 && packet_next->x3 <= 0x160) {
                            bottom_right_visible = bottom_clip_y < 0x121U;
                        }
                        if ((three_visible | bottom_right_visible) != 0) {
                            uv_inset = sprite->color.c.code;
                            u_end = (texture_u + u_step) - uv_inset;
                            if (texture_u >= u_end) {
                                u_end = texture_u + 1;
                            }
                            v_end = (texture_v + v_step) - uv_inset;
                            if (texture_v >= v_end) {
                                v_end = texture_v + 1;
                            }
                            if (u_end >= 0x100) {
                                u_end = 0xFF;
                            }
                            if (v_end >= 0x100) {
                                v_end = 0xFF;
                            }
                            packet_next->u0 = texture_u;
                            packet_next->v0 = texture_v;
                            packet_next->u1 = u_end;
                            packet_next->v1 = texture_v;
                            packet_next->u2 = texture_u;
                            packet_next->v2 = v_end;
                            packet_next->u3 = u_end;
                            packet_next->v3 = v_end;
                            setlen(packet_next, GPU_POLY_FT4_LENGTH);
                            clut = sprite->clut;
                            sprite->flags &= ~SPRITE_OFFSCREEN;
                            clut += part->clut;
                            packet_next->clut = clut;
                            if (sprite->tpage_abr != 0) {
                                tpage = sprite->tpage_abr + (part->tpage & ~BLEND_MASK);
                            } else {
                                tpage = part->tpage;
                            }
                            packet_next->tpage = tpage;
                            /* BYTES: The sprite color and command are written together. Separate members generate four byte stores. */
                            *(s32 *)&packet_next->r0 = sprite->color.word;
                            packet_next->code = GPU_POLY_FT4;
                            draw_flags = scratch->sprite_flags;
                            if (draw_flags & SPRITE_SET_SEMI_TRANS) {
                                if (!(draw_flags & SPRITE_SEMI_TRANS)) {
                                    command = GPU_POLY_FT4;
                                    packet_next->code = command;
                                } else {
                                    command = 0x2E;
                                    packet_next->code = command;
                                }
                            }
                            AddPrim(scratch->ordering_table + scratch->sort_depth, packet_next);
                            packet_next++;
                        }
                        column += 1;
                        texture_u += u_step;
                        top_x += top_x_step;
                        bottom_x += bottom_x_step;
                    } while (column < 4);
                    row += 1;
                    texture_v += v_step;
                    left_y += left_y_step;
                    saved_right_y = next_right_y;
                    next_right_y += right_y_step;
                    right_y = saved_right_y;
                } while (row < 4);
            } else {
                draw_callback = part->data.callback;
                if (draw_callback != NULL) {
                    result = draw_callback(actor, position, sprite, part, packet_next);
                    /* A positive result is the physical address of a command. */
                    if ((s32)result > 0) {
                        part = (SpritePartCommand *)((s32)result | 0x80000000);
                    } else {
                        packet_next = result;
                    }
                }
            }
            part_flags = (s8)part->flags;
            part++;
        } while (part_flags >= 0);
        PopMatrix();
    }
    render_globals->draw_buffer->packetCursor = packet_next;
}


/* Creates a dungeon effect with a central object and up to eleven surrounding children. */
ObjectNodeHeader *create_central_and_child_effects(s16 tile_x, s16 tile_y, s16 z, s16 channels, s16 tile_flag_mode) {
    void *image_data;
    s32 color;
    ObjectNodeHeader *parent;
    ObjectNodeHeader *child;
    CentralChildEffectState *state;
    ObjectPosition * center;
    ObjectPosition *child_coord;
    SpriteFrameState *render;
    s16 shade;
    s32 remaining;
    s32 angle;

    parent = allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (parent != NULL) {
        s16 frame;
        parent->update_callback = update_timed_tile_effect;
        register_node(parent, draw_linked_sprites_clipped);
        color = 0x404040;
        state = NODE_BODY(parent);
        remaining = 0xB;
        shade = -0xAA7;
        center = parent->position;
        center->x.w.i = tile_center(tile_x);
        angle = 0xEA7;
        center->y.w.i = tile_center(tile_y);
        center->z.w.i = z;
        render = parent->sprite;
        render->source = central_effect_image;
        render->scale_x = render->scale_y = ONE * 3 / 2;
        render->tpage_abr = BLEND_ADD;
        render->offset_y = -0x5;
        render->color.word = color;
        render->offset_x = -0x1;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        frame = 0x37;
        state->tile_x = tile_x;
        state->tile_y = tile_y;
        state->channels = channels;
        state->ticks_left = 0x14;
        state->tile_flag_mode = tile_flag_mode;
        for (; remaining > 0; remaining--) {
            child = allocate_list_node(NODE_WITH_SPRITE, &parent->next);
            if (child != NULL) {
                child->update_callback = update_pulsing_color_fade;
                register_node(child, draw_linked_sprite_parts_as_quads);
                child_coord = child->position;
                child_coord->x.w.i = center->x.w.i + (rcos(angle) >> 7);
                child_coord->y.w.i = center->y.w.i + (rsin(angle) >> 7);
                child_coord->z.w.i = center->z.w.i;
                render = child->sprite;
                render->angle_x = 0xFC00;
                render->angle_y = shade;
                render->scale_x = 0x410;
                if (state->channels < 0) {
                    render->tpage_abr = BLEND_SUBTRACT;
                }
                state = NODE_BODY(child);
                state->channels = channels;
                image_data = &state->part;
                render->source = image_data;
                copy_words_forward(image_data, central_effect_child_image_template, 3);
                state->part.v0 = frame & 0xBF;
                state->phase = frame;
                state->parent = parent;
            }
            shade += 0x155;
            angle -= 0x155;
            frame -= 5;
        }
    }
    return parent;
}


/* Update target tracking and smoothly approach its position and transition value. */
void update_target_tracking_and_transition(ViewSlotWork *tracker) {
    GameView *state = &g_game_work.view;
    s16 frames_left;
    s16 target_height;
    ObjectPosition *target_pos;
    ObjectNodeHeader *tracked_object;

    tracked_object = tracker->tracked_node;
    if ((tracked_object != 0) && (tracked_object->flags & NODE_REMOVE)) {
        ObjectPosition *saved_pos = &effect_saved_position;
        tracker->tracked_node = 0;
        saved_pos->x.w.i = tracker->target->x.w.i;
        saved_pos->y.w.i = tracker->target->y.w.i;
        saved_pos->z.w.i = tracker->target->z.w.i;
        tracker->target = saved_pos;
    }
    frames_left = tracker->transition_frames_left;
    if (frames_left > 0) {
        state->view_offset.parts.vz +=
            (tracker->target_view_offset_z - state->view_offset.parts.vz) / frames_left;
    } else {
        camera_transition_timer = 0;
    }
    tracker->transition_frames_left--;
    if (tracker->transition_frames_left < -0x80) {
        tracker->transition_frames_left = -0x80;
    }
    tracker->target_x = tracker->target->x.w.i;
    tracker->target_y = tracker->target->y.w.i;
    target_pos = tracker->target;
    target_height = sample_terrain_surface_height(target_pos->x.w.i, target_pos->y.w.i, target_pos->z.w.i - 0x20);
    tracker->target_z = target_height;
    if (target_height > TERRAIN_NO_FLOOR) {
        tracker->target_z = tracker->target->z.w.i;
    }
    state->camera_position.vx +=
        (tracker->target_x - state->camera_position.vx) >> 2;
    state->camera_position.vy +=
        (tracker->target_y - state->camera_position.vy) >> 2;
    if (camera_height_tracking[0] != 0) {
        state->camera_position.vz +=
            (tracker->target_z - state->camera_position.vz) >> 2;
    }
    camera_height_tracking[0] = state->camera_position.vz != tracker->target_z;
    state->view_offset.parts.vx >>= 2;
    state->view_offset.parts.vy >>= 2;
}


/* Selects a nearby target, initializes its state slot, and returns change flags. */
s16 start_camera_tracking_if_near(ObjectNodeHeader *tracked_object, ObjectPosition *target, s32 target_id, s32 slot_value) {
    s32 distance;
    s32 target_coord;
    s32 change_flags;
    ObjectPosition *previous_target;
    GameView *state;
    ViewSlotWork *tracker;
    s16 new_target_id;

    distance = view_reference_entity.x.w.i;
    target_coord = target->x.w.i;
    distance -= target_coord;
    if (distance < 0)
        distance = -distance;
    new_target_id = target_id;
    if (distance >= 0xC1) {
        return 0;
    }
    distance = view_reference_entity.y.w.i;
    target_coord = target->y.w.i;
    distance -= target_coord;
    if (distance < 0)
        distance = -distance;
    if (distance >= 0xC1) {
        return 0;
    }

    state = &g_game_work.view;
    tracker = &state->slot[0].work.tracking;
    previous_target = tracker->target;
    tracker->tracked_node = tracked_object;
    tracker->target = target;
    tracker->unk_28 = 0;
    tracker->vector = &tracker->target_x;
    change_flags = previous_target != target;
    if (tracker->mode != 9)
        change_flags |= 2;
    tracker->mode = 9;
    tracker->phase = 0;
    tracker->target_view_offset_z = slot_value;
    state->slot[0].callback = update_target_tracking_and_transition;
    if (change_flags & 1)
        camera_transition_timer = new_target_id;
    tracker->transition_frames_left = target_id;
    return change_flags;
}

/* Sets up the object at the supplied position if both planar distances are at most 192. */
void start_camera_tracking_of_point_if_near(ObjectNodeHeader *object, s32 x, s32 y, s32 height, s32 mode, s32 settings)
{
    s32 saved_mode;

    saved_mode = mode;
    mode = view_reference_entity.x.w.i - x;
    if (mode < 0) {
        mode = -mode;
    }
    if (mode < 193) {
        mode = view_reference_entity.y.w.i - y;
        if (mode < 0) {
            mode = -mode;
        }
        if (mode < 193) {
            ObjectPosition *position = &effect_saved_position;

            position->x.w.i = x;
            position->y.w.i = y;
            position->z.w.i = height;
            start_camera_tracking_if_near(object, position, (s16)saved_mode, settings);
        }
    }
}



/* Apply table offsets to a position near the camera and pass it to start_camera_tracking_if_near. */
s32 apply_camera_offset_and_select_target(ObjectNodeHeader *object, struct ObjectPosition *source_pos, s32 helper_arg, s32 slot_value)
{
    s32 delta;
    s32 source_coord;
    s32 x_offset_index;
    s32 y_offset_index;
    s32 adjusted_x;
    u16 source_x;
    ActorRecord *work;
    ObjectPosition *camera;
    ObjectPosition *destination;

    camera = &view_reference_entity;

    delta = camera->x.w.i;
    source_coord = source_pos->x.w.i;
    source_x = source_pos->x.w.i;
    delta -= source_coord;
    if (delta < 0) {
        delta = -delta;
    }
    if (delta < 0xC1) {
        delta = camera->y.w.i;
        source_coord = source_pos->y.w.i;
        delta -= source_coord;
        if (delta < 0) {
            delta = -delta;
        }
        if (delta < 0xC1) {
            work = NODE_BODY(object);
            destination = &effect_saved_position;
            x_offset_index = FACING_DIRECTION(work->creature.facing);
            adjusted_x = (s16)direction_x_offsets[x_offset_index] / 2;
            destination->x.w.i = source_x - -adjusted_x;
            y_offset_index = FACING_DIRECTION(work->creature.facing);
            destination->y.w.i = source_pos->y.w.i + (s16)direction_y_offsets[y_offset_index] / 2;
            destination->z.w.i = source_pos->z.w.i;
            start_camera_tracking_if_near(object, destination, (s16)helper_arg, slot_value);
        }
    }
    return 0;
}

/* Process the midpoint of two objects when it is near the reference position. */
void process_nearby_object_midpoint(SpriteFrameState *start_sprite, SpriteFrameState *end_sprite,
    s16 start_height, s16 end_height, s16 call_param, s32 call_arg) {
    s32 frame_pad[2];
    s32 coord;
    s32 mid_coord;
    s32 x_distance;
    s32 y_adjust;
    ObjectPosition *midpoint;

    coord = tile_center(start_sprite->tile_x);
    mid_coord = tile_center(end_sprite->tile_x);
    mid_coord -= coord;
    mid_coord = mid_coord >> 1;
    coord += mid_coord;
    mid_coord = coord;
    x_distance = view_reference_entity.x.w.i - mid_coord;
    if (x_distance < 0) {
        x_distance = -x_distance;
    }
    if (x_distance < 0xC1) {
        midpoint = &effect_saved_position;
        midpoint->x.w.i = mid_coord;
        coord = tile_center(start_sprite->tile_y);
        mid_coord = tile_center(end_sprite->tile_y);
        mid_coord -= coord;
        y_adjust = (u32)mid_coord >> 31;
        mid_coord += y_adjust;
        mid_coord = mid_coord >> 1;
        coord += mid_coord;
        mid_coord = coord;
        y_adjust = view_reference_entity.y.w.i - mid_coord;
        if (y_adjust < 0) {
            y_adjust = -y_adjust;
        }
        if (y_adjust < 0xC1) {
            midpoint->y.w.i = mid_coord;
            midpoint->z.w.i = start_height + ((end_height - start_height) / 2);
            start_camera_tracking_if_near(0, midpoint, call_param, call_arg);
        }
    }
}

/* Move the camera toward its target, then dispatch the next state. */
void ease_camera_to_target_then_follow_player(ViewSlotWork *camera) {
    GameView *blend = &g_game_work.view;
    s32 state = camera->phase;
    s16 *pitch_presets;

    switch (state) {
    case 0:
        if (camera->transition_frames_left > 0) {
            s16 half_ticks;
            s16 *table = camera_pitch_presets;
            camera->depth_offset -= camera->depth_offset >> 2;
            blend->view_offset.parts.vz = camera->target_view_offset_z + camera->depth_offset;
            blend->camera_rotation.parts.camera_rotation_x +=
                (table[GAME_STATE->camera_pitch_index] - blend->camera_rotation.parts.camera_rotation_x) /
                camera->transition_frames_left;
            blend->camera_rotation.parts.viewAngle +=
                (0 - blend->camera_rotation.parts.viewAngle) / camera->transition_frames_left;
            blend->camera_position.vx +=
                (camera->target->x.w.i - blend->camera_position.vx) /
                camera->transition_frames_left;
            blend->camera_position.vy +=
                (camera->target->y.w.i - blend->camera_position.vy) /
                camera->transition_frames_left;
            half_ticks = camera->transition_frames_left / 2;
            if (half_ticks != 0) {
                blend->camera_position.vz +=
                    (camera->target->z.w.i - blend->camera_position.vz) / half_ticks;
            }
            camera->transition_frames_left--;
            if (camera->transition_frames_left > 0) {
                return;
            }
        }
        pitch_presets = camera_pitch_presets;
        blend->camera_rotation.parts.camera_rotation_x = pitch_presets[GAME_STATE->camera_pitch_index];
        blend->camera_rotation.parts.viewAngle = 0;
        blend->view_offset.parts.vz = camera->target_view_offset_z;
        camera->phase += 1;
        return;
    case 1:
        start_camera_tracking_if_near(NODE_HEADER(dungeon_player_actor), &view_reference_entity, CAMERA_FOLLOW_FRAMES, camera_depth_target[0]);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}

/* Runs the selected callback list (after submitting its CD entry) with each entry's stored arguments. */
void run_indexed_callback_list(s16 list_index) {
    IndexedEffectCallbackEntry *entry;

    load_indexed_item_module(special_floor_callback_modules[list_index]);
    entry = special_floor_callback_lists[list_index];
    while (entry->callback != 0) {
        entry->callback(entry->stored_arg0, entry->stored_arg1, entry->stored_arg2, entry->stored_arg3);
        entry++;
    }
}

/* Apply a mode-adjusted quarter-value change when the source and target item flags permit it. */
s32 prepare_quarter_damage_return(ActorRecord *target, ActorRecord *source) {
    DungeonItemEntry *target_item;
    s16 total_value;
    u8 mode;
    s16 adjustment;

    if (source->creature.talent_flags & TALENT_ELECTRIC_SHOCK) {
        target_item = target->creature.weapon;
        if (target_item != 0) {
            u8 category_index = target_item->kind;
            u8 item_index = target_item->subtype;
            ItemRecord *records = item_category_groups[category_index].records.full;

            if (!((s16)records[item_index].flags & ITEM_METAL)) {
                return 0;
            }
        }
        total_value = target->creature.hp + target->creature.hp_delta;
        if (total_value <= 0) {
            return 0;
        }
        adjustment = source->creature.hp_delta >> 2;
        if (adjustment == 0) {
            adjustment = -1;
        }
        if (-total_value >= adjustment) {
            return 0;
        }
        if (target->creature.shield != 0) {
            mode = target->creature.shield->subtype;
            if (mode >= ITEM_WOOD_SHIELD && mode <= ITEM_LEATHER_SHIELD) {
                adjustment = (adjustment - 1) / 2;
            } else if (mode == ITEM_EARTH_SHIELD) {
                return 0;
            }
        }
        target->creature.hp_delta = adjustment;
        g_dungeon_status.pending_display_owner = NODE_HEADER(target);
        target->creature.target = 0;
        create_textured_ellipse_effect(NODE_HEADER(target)->position, target);
        play_sound_if_enabled(0x60F);
        target->creature.state_flags |= ACTOR_HURT_BY_EFFECT;
        if (target->creature.species == 0) {
            pending_player_damage_kind = 2;
        }
        return 1;
    }
    return 0;
}
