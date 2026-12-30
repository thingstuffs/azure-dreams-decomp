/* Timed target effects, textured quad rendering, scattered fragments, and segment animation. */
#include "dungeon/spell/aqua_wheel/particle_and_grid_attack.h"
#include "dungeon/effect/screen.h"
#include "shared/gpu_packets.h"
#include "slus.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "dungeon/effect/sprite/offset_parent.h"
#include "dungeon/effect/sprite.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "shared/sound_volume.h"
#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/spell/aqua_wheel/render_rotated_grid_surface.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/effect.h"
#include "dungeon/effect/particle.h"

typedef s32 M2C_UNK;

/* The module's entry pointer, the first word of its read-only data. The phase table of the switch below
 * follows it, and then the code. */
void (*const aqua_wheel_entry)(TimedSpellBody *, ObjectPosition *) = update_aqua_wheel_spell;

/* spell.phase of the spell. */
enum FragmentGridSpellPhase {
    FRAGMENT_GRID_SPELL_BEGIN = 0,
    FRAGMENT_GRID_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    FRAGMENT_GRID_SPELL_GATHER = 2, /* wait ten ticks */
    FRAGMENT_GRID_SPELL_FRAGMENTS = 3, /* wait 13 ticks, then create the grid */
    FRAGMENT_GRID_SPELL_STRIKE = 4, /* wait 62 ticks (not with the player off screen) and for the emitter and
                                     * fragments; do the damage with eight left; with the player off screen it can
                                     * end before the damage */
};

/* Advance a timed effect sequence, spawning objects and applying the effect to targets. */
void update_aqua_wheel_spell(TimedSpellBody *body, ObjectPosition *position) {
    SVECTOR offset;
    ObjectNodeHeader *object;
    ObjectNodeHeader *caster_node;
    ActorRecord *source;

    source = body->effect.caster;
    body->ticks_left--;
    caster_node = NODE_HEADER(source);

    switch (body->effect.phase) {
    case FRAGMENT_GRID_SPELL_BEGIN:
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;
        position->x.v = caster_node->position->x.v;
        position->y.v = caster_node->position->y.v;
        position->z.v = caster_node->position->z.v;
        body->effect.phase++;
    /* fallthrough */
    case FRAGMENT_GRID_SPELL_WAIT_RELEASE: {
        TargetFragmentEmitterBody *emitter;
        if (*body->effect.context & ACTION_SPELL_RELEASED) {
            ActorRecord *primary_actor = primary_actor_record;
            body->ticks_left = 10;
            primary_actor->action_data.halves.high--;
            primary_actor->tail.player.attack_spell_id = body->effect.spell_id;

            object = alloc_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                if (get_sprite_attachment_offset(caster_node->sprite->source,
                                                 caster_node->sprite, &offset, 0) == NULL) {
                    offset.vx = offset.vy = offset.vz = 0;
                }
                object->update_callback = update_effect_and_spawn_fragments;
                register_node(object, draw_linked_sprite_effect_quads);
                emitter = NODE_BODY(object);
                emitter->spell = body;

                position->x.v = caster_node->position->x.v + (offset.vx << 16);
                emitter->x.v = position->x.v;
                position->y.v = caster_node->position->y.v + (offset.vy << 16);
                emitter->y.v = position->y.v;
                position->z.v = caster_node->position->z.v + (offset.vz << 16);
                emitter->z.v = position->z.v;
            }
            body->effect.phase++;
        }
        break;
    }

    case FRAGMENT_GRID_SPELL_GATHER: {
        s32 sound;
        s32 sound_status;
        if (body->ticks_left <= 0) {
            sound_status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
            sound = AUDIO_RESUME_CD;
            if (sound_status != SOUND_STATUS_PAUSED) {
                sound = AUDIO_PLAY_CD_CUE;
            }
            play_sound_if_enabled(sound);
            body->ticks_left = 13;
            body->effect.phase++;
        }
        break;
    }

    case FRAGMENT_GRID_SPELL_FRAGMENTS: {
        DirectionalGridEffectBody *grid;
        s32 entry_index;
        if (body->ticks_left <= 0) {
            object = alloc_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                grid = NODE_BODY(object);
                object->update_callback = update_directional_grid_segments;
                register_node(object, draw_rotated_grid_surface);
                offset.vx = FACING_DIRECTION(primary_actor_record->creature.facing);
                grid->origin.vx = tile_center(reference_tile_object.tile_x);
                grid->origin.vy = tile_center(reference_tile_object.tile_y);
                grid->origin.vz = position->z.w.i;
                for (entry_index = GRID_INNER_RING; entry_index >= 0; entry_index--) {
                    grid->entries[entry_index].angle = 0;
                    grid->entries[entry_index].height = 0;
                }
                grid->spell = body;
                grid->stage = 0;
            }
            body->ticks_left = 61;
            body->effect.phase++;
        }
        break;
    }

    case FRAGMENT_GRID_SPELL_STRIKE:
        if (body->ticks_left == 8) {
            ActorRecord *target = primary_actor_record;
            if (target != NULL) {
                ActorRecord *list_head = target;
                while ((target = find_next_actor_in_room_or_adjacent(
                            reference_tile_object.tile_x, reference_tile_object.tile_y, list_head, target)) != NULL) {
                    if (!(target->creature.state_flags & ACTOR_PLAYER_SIDE)) {
                        apply_attack_power_and_element_effects(target, 0x10, body->effect.variant,
                                                               ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                                               source->creature.facing, source, 2);
                    }
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) || body->ticks_left < 0) {
            if (body->particle_flags & SPELL_PART_ALIVE) {
                body->particle_flags &= ~SPELL_PART_ALIVE;
            } else {
                g_dungeon_status.active_actor = NULL;
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                NODE_MARK_REMOVE(body);
            }
        }
        break;
    }
}

/* Projects each linked sprite effect and queues a textured quad centred on its screen position into
 * the ordering table.  The chain runs through each header's chain_next link. */
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *node, ObjectPosition *unused_position,
                                    SpriteFrameState *unused_sprite) {
    SVECTOR world_pos;
    PackedScreenPoint screen_points[2];
    s32 projection_scratch;
    GameWork *render_state = &g_game_work;
    ObjectNodeHeader *next_node;

    for (;;) {
        TargetFragmentEmitterBody *emitter = node;
        s32 i;
        u32 depth;
        s32 half_width;
        SpriteQuadPacket *packet;
        VerticalQuadSlot *reservation;
        u8 tex_u;
        u8 tex_v;

        world_pos.vx = emitter->x.w.i;
        world_pos.vy = emitter->y.w.i;
        world_pos.vz = emitter->z.w.i;
        world_pos.vz -= emitter->size >> 1;
        for (i = 0; i < 2; i++) {
            depth = RotTransPers(&world_pos, &screen_points[i].word, &projection_scratch, &projection_scratch) - 8;
            world_pos.vz += emitter->size;
        }

        half_width = (screen_points[0].parts.y - screen_points[1].parts.y) >> 1;
        if (depth < GPU_ORDER_DEPTH_COUNT) {
            packet = render_state->draw_buffer->packetCursor;
            /* The SDK quad starts the 0x34-byte reservation. */
            reservation = render_state->draw_buffer->packetCursor;
            render_state->draw_buffer->packetCursor = reservation + 1;
            packet->color.word = FRAGMENT_QUAD_RGB;
            SetPolyFT4(&reservation->quad);
            SetSemiTrans(&reservation->quad, GPU_SEMITRANS_ON);
            packet->tex1.halves.attr = emitter->tpage;
            packet->tex0.halves.attr = emitter->clut;
            packet->xy0.parts.x = packet->xy1.parts.x = screen_points[0].parts.x + half_width;
            packet->xy2.parts.x = packet->xy3.parts.x = screen_points[0].parts.x - half_width;
            packet->xy0.parts.y = packet->xy2.parts.y = screen_points[0].parts.y;
            packet->xy1.parts.y = packet->xy3.parts.y = screen_points[1].parts.y;
            tex_u = emitter->tex_u;
            packet->tex0.bytes.u = packet->tex1.bytes.u = tex_u;
            packet->tex2.bytes.u = packet->tex3.bytes.u = tex_u + emitter->tex_width;
            tex_v = emitter->tex_v;
            packet->tex0.bytes.v = packet->tex2.bytes.v = tex_v;
            packet->tex1.bytes.v = packet->tex3.bytes.v = tex_v + emitter->tex_height;
            addPrim(&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], packet);
        }

        next_node = NODE_HEADER(node)->chain_next;
        if (next_node == NULL) {
            break;
        }
        node = NODE_BODY(next_node);
    }

    return 0;
}

/* Moves an animated effect toward the actor's sprite offset and emits randomized fragments until it ends. */
void update_effect_and_spawn_fragments(TargetFragmentEmitterBody *emitter) {
    SVECTOR attachment_offset;
    s32 last_fragment;
    s32 fragment_index;
    ObjectNodeHeader *effect;
    FragmentSpawningEffectBody *fragment;
    SpriteFrameState *child;
    void *callback;
    SpriteSourceEntry *frame_entry;
    emitter->frame++;
    emitter->spell->particle_flags |= SPELL_PART_ALIVE;
    last_fragment = FRAGMENT_NONE;

    switch (emitter->phase) {
    case FRAGMENT_SETUP:
        emitter->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
        emitter->clut = GetClut(128, DUNGEON_EFFECT_CLUT_Y);
        emitter->tex_height = EFFECT_STRIP_CELL_SPAN;
        emitter->tex_width = EFFECT_STRIP_CELL_SPAN;
        emitter->frame = FRAGMENT_FIRST_FRAME;
        emitter->size = 0x30;
        emitter->phase++;
    /* fallthrough */
    case FRAGMENT_APPROACH:
        last_fragment = FRAGMENT_APPROACH_BURST_LAST;
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &attachment_offset, 0)) {
            emitter->x.v += (attachment_offset.vx + view_reference_entity.x.w.i - emitter->x.w.i) << 14;
            emitter->y.v += (attachment_offset.vy + view_reference_entity.y.w.i - emitter->y.w.i) << 14;
            emitter->z.v += (attachment_offset.vz + view_reference_entity.z.w.i - emitter->z.w.i) << 14;
            emitter->z.v -= rsin((emitter->frame << 11) / FRAGMENT_APPROACH_END) << 9;
        }
        if (emitter->frame >= FRAGMENT_APPROACH_END) {
            emitter->timer = 16;
            emitter->phase++;
        }
        break;
    case FRAGMENT_TRACK_AND_GROW:
        last_fragment = FRAGMENT_GROW_BURST_LAST;
        if (emitter->frame >= FRAGMENT_REDUCE_EMISSION) {
            last_fragment = FRAGMENT_SPARSE_BURST_LAST;
        }
        emitter->size += 2;
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &attachment_offset, 0)) {
            emitter->x.v += (attachment_offset.vx + view_reference_entity.x.w.i - emitter->x.w.i) << 15;
            emitter->y.v += (attachment_offset.vy + view_reference_entity.y.w.i - emitter->y.w.i) << 15;
            emitter->z.v += (attachment_offset.vz + view_reference_entity.z.w.i - emitter->z.w.i) << 15;
        }
        if (emitter->frame >= FRAGMENT_LOOP_END) {
            emitter->frame = FRAGMENT_LOOP_FIRST;
        }
        emitter->timer--;
        if (emitter->timer <= 0 && emitter->frame == FRAGMENT_LOOP_LAST) {
            emitter->phase++;
        }
        break;
    case FRAGMENT_FINAL_BURST:
        last_fragment = FRAGMENT_FINAL_BURST_LAST;
        if (emitter->frame == FRAGMENT_LAST_FRAME) {
            NODE_MARK_REMOVE(emitter);
        }
        break;
    }

    fragment_index = last_fragment;

    emitter->tex_u = (emitter->frame & 3) << 5;
    emitter->tex_v = (emitter->frame >> 2) * 32 + 128;

    if (fragment_index < 0) {
        return;
    }

    callback = animate_sprite_once_marking_spell_alive;
    frame_entry = directional_sprite_entries;
    do {
        effect = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect != NULL) {
            effect->update_callback = callback;
            fragment = NODE_BODY(effect);
            register_node(effect, project_sprite_chain);
            child = effect->sprite;

            effect->position->x.v = emitter->x.v +
                                    (((rand() & 0x3FF) - 0x1FF) << 12);
            effect->position->y.v = emitter->y.v +
                                    (((rand() & 0x3FF) - 0x1FF) << 12);
            effect->position->z.v = emitter->z.v +
                                    (((rand() & 0x3FF) - 0x1FF) << 11);

            child->scale_x = child->scale_y = ONE;
            child->tpage_abr = BLEND_ADD_QUARTER;
            child->frame_entry = frame_entry;
            child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child->source = frame_entry->source;
            child->frame_index = 0;
            child->frame_ticks = 0;
            child->color.word = COLOR_NEUTRAL;
            fragment->spell = emitter->spell;
            fragment->state = 0;
        }
    } while (--fragment_index >= 0);
}

/* Animates a spell fragment, keeps the spell marked as having live parts and removes the fragment when its animation
 * ends. */
void animate_sprite_once_marking_spell_alive(FragmentSpawningEffectBody *body, ObjectPosition *unused_position,
                                             SpriteFrameState *sprite) {
    TimedSpellBody *spell;

    spell = body->spell;
    spell->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* Updates an eight-segment effect's samples, motion, color, and lifetime. */
void update_directional_grid_segments(DirectionalGridEffectBody *effect) {
    s32 segment_index;
    s32 base_speed;
    s32 gap_limit;
    for (segment_index = 0; segment_index < GRID_INNER_RING; segment_index++) {
        effect->entries[segment_index].height = effect->entries[segment_index + 1].height;
    }

    for (segment_index = GRID_INNER_RING; segment_index >= 0; segment_index--) {
        effect->entries[segment_index].angle += effect->entries[segment_index].angular_velocity;
    }

    effect->stage_ticks--;
    switch (effect->stage) {
    case 0:
        effect->stage_ticks = 0;
        effect->color = 0;
        effect->stage++;
                        /* fallthrough */
    case 1: {
        s32 color = effect->color;
        s32 phase = effect->stage_ticks;
        color += 0xC0C0C;
        effect->color = color;
        effect->entries[GRID_INNER_RING].height = rsin(phase << 9) >> 7;
        if (effect->color > 0x60605F) {
            effect->stage_ticks = 56;
            effect->stage++;
            return;
        }
        return;
    }
    case 2:
        segment_index = GRID_INNER_RING;
        base_speed = 0xD0;
        while (segment_index >= 0) {
            s32 index_squared = segment_index * segment_index;
            s32 speed_bias;
            speed_bias = base_speed - (u16)effect->stage_ticks;
            base_speed -= 0x18;
            effect->entries[segment_index].angular_velocity = speed_bias + ((index_squared >> 2) * 0x14);
            segment_index--;
        }
        segment_index = 6;
        gap_limit = 0x160;
        while (segment_index >= 0) {
            s16 next_angle = effect->entries[segment_index + 1].angle;
            s16 angle = effect->entries[segment_index].angle;

            if (gap_limit < next_angle - angle) {
                effect->entries[segment_index].angle = angle + (gap_limit + (gap_limit >> 1));
            }
            gap_limit -= 0x10;
            segment_index--;
        }
        if (effect->stage_ticks < 8) {
            effect->color += 0xFFF3F3F4;
        }
        if (effect->stage_ticks <= 0) {
            effect->stage++;
            return;
        }
        return;
    case 3:
        NODE_MARK_REMOVE(effect);
        return;
    default:
        return;
    }
}
