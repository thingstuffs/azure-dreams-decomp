/* Timed target effects, textured quad rendering, scattered fragments, and segment animation. */
#include "dungeon/effect/sprite/update_directional_actor_effect.h"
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
#include "dungeon/effect/sprite/render_rotated_grid_surface.h"
#include "dungeon/level/terrain_surface_height_api.h"

typedef s32 M2C_UNK;



/* The module's entry pointer, the first word of its read-only data. The phase table of the switch below
 * follows it, and then the code. */
void (*const dungeon_19a8800_entry)(TimedTargetHitSpellBody *, ObjectPosition *) = update_aqua_wheel_spell;

/* spell.phase of the spell. */
enum FragmentGridSpellPhase {
    FRAGMENT_GRID_SPELL_BEGIN = 0,
    FRAGMENT_GRID_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    FRAGMENT_GRID_SPELL_GATHER = 2, /* wait ten ticks */
    FRAGMENT_GRID_SPELL_FRAGMENTS = 3, /* wait 13 ticks, then create the grid */
    FRAGMENT_GRID_SPELL_STRIKE = 4, /* wait 62 ticks (not with the player off screen) and for the last part; do the damage with eight left; with the player off screen it can end before the damage */
};

/* Advance a timed effect sequence, spawning objects and applying the effect to targets. */
void update_aqua_wheel_spell(TimedTargetHitSpellBody *state_data, ObjectPosition *position_data)
{
    SVECTOR offset;
    ObjectNodeHeader *object;
    ObjectNodeHeader *caster_node;
    ActorRecord *source;

    source = state_data->spell.caster;
    state_data->ticks_left--;
    caster_node = NODE_HEADER(source);

    switch (state_data->spell.phase) {
    case FRAGMENT_GRID_SPELL_BEGIN:
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        position_data->x.v = caster_node->position->x.v;
        position_data->y.v = caster_node->position->y.v;
        position_data->z.v = caster_node->position->z.v;
        state_data->spell.phase++;
    /* fallthrough */
    case FRAGMENT_GRID_SPELL_WAIT_RELEASE:
    {
        TargetFragmentEmitterBody *spawn_data;
        if (*state_data->spell.context & ACTION_SPELL_RELEASED) {
            ActorRecord *actor = primary_actor_record;
            state_data->ticks_left = 10;
            actor->action_data.halves.high--;
            actor->tail.player.attack_spell_id = state_data->spell.spell_id;

            object = allocate_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != 0) {
                if (get_sprite_attachment_offset(caster_node->sprite->source,
                                  caster_node->sprite, &offset, 0) == 0) {
                    offset.vx = offset.vy = offset.vz = 0;
                }
                object->update_callback = update_effect_and_spawn_fragments;
                register_node(object, draw_linked_sprite_effect_quads);
                spawn_data = NODE_BODY(object);
                spawn_data->spell = state_data;

                position_data->x.v = caster_node->position->x.v + (offset.vx << 16);
                spawn_data->x.v = position_data->x.v;
                position_data->y.v = caster_node->position->y.v + (offset.vy << 16);
                spawn_data->y.v = position_data->y.v;
                position_data->z.v = caster_node->position->z.v + (offset.vz << 16);
                spawn_data->z.v = position_data->z.v;
            }
            state_data->spell.phase++;
        }
        break;
    }

    case FRAGMENT_GRID_SPELL_GATHER:
    {
        s32 effect_id;
        s32 sound_status;
        if (state_data->ticks_left <= 0) {
            sound_status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
            effect_id = AUDIO_RESUME_CD;
            if (sound_status != SOUND_STATUS_PAUSED) {
                effect_id = AUDIO_PLAY_CD_CUE;
            }
            play_sound_if_enabled(effect_id);
            state_data->ticks_left = 13;
            state_data->spell.phase++;
        }
        break;
    }

    case FRAGMENT_GRID_SPELL_FRAGMENTS:
    {
        DirectionalGridEffectBody *grid;
        s32 entry_index;
        if (state_data->ticks_left <= 0) {
            object = allocate_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != 0) {
                grid = NODE_BODY(object);
                object->update_callback = update_directional_grid_segments;
                register_node(object, render_rotated_grid_surface);
                offset.vx = FACING_DIRECTION(primary_actor_record->creature.facing);
                grid->origin.vx = tile_center(reference_tile_object.tile_x);
                grid->origin.vy = tile_center(reference_tile_object.tile_y);
                grid->origin.vz = position_data->z.w.i;
                for (entry_index = 7; entry_index >= 0; entry_index--) {
                    grid->entries[entry_index].angle = 0;
                    grid->entries[entry_index].height = 0;
                }
                grid->spell = state_data;
                grid->stage = 0;
            }
            state_data->ticks_left = 0x3D;
            state_data->spell.phase++;
        }
        break;
    }

    case FRAGMENT_GRID_SPELL_STRIKE:
        if (state_data->ticks_left == 8) {
            ActorRecord *target = primary_actor_record;
            if (target != NULL) {
                ActorRecord *list_head = target;
                while ((target = find_next_actor_in_room_or_adjacent(reference_tile_object.tile_x, reference_tile_object.tile_y,
                                                      list_head, target)) != NULL) {
                    if (!(target->creature.state_flags & ACTOR_PLAYER_SIDE)) {
                        apply_attack_power_and_element_effects(target, 0x10, state_data->spell.variant,
                                                              ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                                              source->creature.facing, source, 2);
                    }
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) || state_data->ticks_left < 0) {
            if (state_data->child_active_flags & SPELL_PART_ALIVE) {
                state_data->child_active_flags &= ~SPELL_PART_ALIVE;
            } else {
                g_dungeon_status.active_actor = 0;
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                NODE_MARK_REMOVE(state_data);
            }
        }
        break;
    }
}


/* Projects each linked sprite effect and queues a textured quad centred on its screen position into
 * the ordering table.  The chain runs through each header's chain_next link. */
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *node, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    SVECTOR world_pos;
    DVECTOR screen_points[2];
    s32 projection_scratch;
    GameWork *render_state = &g_game_work;
    ObjectNodeHeader *next_node;

    for (;;) {
        TargetFragmentEmitterBody *item = node;
        s32 i;
        u32 depth;
        s32 half_width;
        POLY_FT4 *packet;
        POLY_GT4 *reservation;
        u8 tex_u;
        u8 tex_v;

        world_pos.vx = item->x.w.i;
        world_pos.vy = item->y.w.i;
        world_pos.vz = item->z.w.i;
        world_pos.vz -= item->size >> 1;
        for (i = 0; i < 2; i++) {
            depth = RotTransPers(&world_pos, (s32 *)&screen_points[i], &projection_scratch, &projection_scratch) - 8;
            world_pos.vz += item->size;
        }

        half_width = (screen_points[0].vy - screen_points[1].vy) >> 1;
        if (depth < GPU_ORDER_DEPTH_COUNT) {
            packet = render_state->draw_buffer->packetCursor;
            /* The cursor reserves a full textured slot for this quad. */
            reservation = render_state->draw_buffer->packetCursor;
            render_state->draw_buffer->packetCursor = reservation + 1;
            /* BYTES: writes the packed color and command together. */
            *(u32 *)&packet->r0 = 0xA0A0A0;
            SetPolyFT4(packet);
            SetSemiTrans(packet, 1);
            packet->tpage = item->tpage;
            packet->clut = item->clut;
            packet->x0 = packet->x1 = screen_points[0].vx + half_width;
            packet->x2 = packet->x3 = screen_points[0].vx - half_width;
            packet->y0 = packet->y2 = screen_points[0].vy;
            packet->y1 = packet->y3 = screen_points[1].vy;
            tex_u = item->tex_u;
            packet->u0 = packet->u1 = tex_u;
            tex_u += item->tex_width;
            packet->u2 = packet->u3 = tex_u;
            tex_v = item->tex_v;
            packet->v0 = packet->v2 = tex_v;
            tex_v += item->tex_height;
            packet->v1 = packet->v3 = tex_v;
            addPrim(&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], packet);
        }

        next_node = NODE_HEADER(node)->chain_next;
        if (next_node == 0) {
            break;
        }
        node = NODE_BODY(next_node);
    }

    return 0;
}


/* Moves an animated effect toward the actor's sprite offset and emits randomized fragments until it ends. */
void update_effect_and_spawn_fragments(TargetFragmentEmitterBody *obj)
{
    SVECTOR hit;
    s32 state_count;
    s32 count;
    ObjectNodeHeader *effect;
    FragmentSpawningEffectBody *fragment;
    SpriteFrameState *child;
    void *callback;
    SpriteSourceEntry *resource;
    obj->frame++;
    obj->spell->child_active_flags |= 0x8000;
    state_count = -1;

    switch (obj->phase) {
    case 0:
        obj->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x2C0, 0x100);
        obj->clut = GetClut(0x80, 0x1F7);
        obj->tex_height = 0x1F;
        obj->tex_width = 0x1F;
        obj->frame = 0;
        obj->size = 0x30;
        obj->phase++;
    /* fallthrough */
    case 1:
        state_count = 14;
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &hit, 0)) {
            obj->x.v += (hit.vx + view_reference_entity.x.w.i - obj->x.w.i) << 14;
            obj->y.v += (hit.vy + view_reference_entity.y.w.i - obj->y.w.i) << 14;
            obj->z.v += (hit.vz + view_reference_entity.z.w.i - obj->z.w.i) << 14;
            obj->z.v -= rsin((obj->frame << 11) / 10) << 9;
        }
        if (obj->frame >= 10) {
            obj->timer = 0x10;
            obj->phase++;
        }
        break;
    case 2:
        state_count = 9;
        if (obj->frame >= 11) {
            state_count = 4;
        }
        obj->size += 2;
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &hit, 0)) {
            obj->x.v += (hit.vx + view_reference_entity.x.w.i - obj->x.w.i) << 15;
            obj->y.v += (hit.vy + view_reference_entity.y.w.i - obj->y.w.i) << 15;
            obj->z.v += (hit.vz + view_reference_entity.z.w.i - obj->z.w.i) << 15;
        }
        if (obj->frame >= 13) {
            obj->frame = 8;
        }
        obj->timer--;
        if (obj->timer <= 0 && obj->frame == 12) {
            obj->phase++;
        }
        break;
    case 3:
        state_count = 5;
        if (obj->frame == 15) {
            NODE_MARK_REMOVE(obj);
        }
        break;
    }

    count = state_count;

    obj->tex_u = (obj->frame & 3) << 5;
    obj->tex_v = (obj->frame >> 2) * 32 + 0x80;

    if (count < 0) {
        return;
    }

    callback = animate_sprite_once_marking_spell_alive;
    resource = directional_sprite_entries;
    do {
        effect = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect != 0) {
            effect->update_callback = callback;
            fragment = NODE_BODY(effect);
            register_node(effect, project_sprite_chain);
            child = effect->sprite;

            effect->position->x.v = obj->x.v +
                (((rand() & 0x3FF) - 0x1FF) << 12);
            effect->position->y.v = obj->y.v +
                (((rand() & 0x3FF) - 0x1FF) << 12);
            effect->position->z.v = obj->z.v +
                (((rand() & 0x3FF) - 0x1FF) << 11);

            child->scale_x = child->scale_y = ONE;
            child->tpage_abr = BLEND_ADD_QUARTER;
            child->frame_entry = resource;
            child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child->source = resource->source;
            child->frame_index = 0;
            child->frame_ticks = 0;
            child->color.word = COLOR_NEUTRAL;
            fragment->spell = obj->spell;
            fragment->state = 0;
        }
    } while (--count >= 0);
}

/* Animates a spell fragment, keeps the spell marked as having live parts and removes the fragment when its animation
 * ends. */
void animate_sprite_once_marking_spell_alive(FragmentSpawningEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    TimedTargetHitSpellBody *object;

    object = body->spell;
    object->child_active_flags |= 0x8000;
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
    for (segment_index = 0; segment_index < 7; segment_index++) {
        effect->entries[segment_index].height = effect->entries[segment_index + 1].height;
    }

    for (segment_index = 7; segment_index >= 0; segment_index--) {
        effect->entries[segment_index].angle += effect->entries[segment_index].angular_velocity;
    }

    effect->stage_ticks--;
    switch (effect->stage) {
    case 0:
        effect->stage_ticks = 0;
        effect->color = 0;
        effect->stage++;
                        /* fallthrough */
    case 1:
    {
        s32 color = effect->color;
        s32 phase = effect->stage_ticks;
        color += 0xC0C0C;
        effect->color = color;
        effect->entries[7].height = rsin(phase << 9) >> 7;
        if (effect->color > 0x60605F) {
            effect->stage_ticks = 0x38;
            effect->stage++;
            return;
        }
        return;
    }
    case 2:
        segment_index = 7;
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
