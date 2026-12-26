#include "engine/graphics.h"
#include "modules/dungeon_ovl_19cc800.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/travel.h"
#include "dungeon/effect/travel/warp_event.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_source.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "shared/dungeon_height_query.h"
#include "shared/gpu_packets.h"
#include "shared/dungeon_effect_status.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/effect/state.h"
#include "dungeon/item/position.h"
#include "dungeon/system.h"
#include "engine/scene.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/travel/warp_phase_effect.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "modules/dungeon_native_abi.h"
#include "shared/dir_step.h"
#include "sdk/libgte_matrix.h"
#include "sdk/memory.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "dungeon/effect/travel/waving_segment_body.h"
#include "shared/actor_property_flags.h"
#include "engine/resource.h"
/* Warp sequencing, camera effects, linked sprite pieces, particle trails, and color fades. */

void (*const dungeon_19cc800_entry)(struct EventState *event) = update_gaia_shoot_spell;


/* The module entry occupies the
 * first read-only word. The aligned switch
 * table follows, before the code. */

/* spell.phase of the warp. */
enum WarpSpellPhase {
    WARP_SPELL_BEGIN = 0, /* set up */
    WARP_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the effect */
    WARP_SPELL_DELAY = 2, /* wait 17 ticks */
    WARP_SPELL_START_LIGHT = 3, /* start the way back to the plain view colour */
    WARP_SPELL_LIGHTEN_VIEW = 4, /* give the view its plain colour in 32 ticks */
    WARP_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Advances a dungeon event through setup, activation, timed color fades, and cleanup. */
void update_gaia_shoot_spell(EventState *event) {
    GpuRectBuffer setup;
    GameWork *colors;

    colors = &g_game_work;
    switch (event->spell.phase) {
    case WARP_SPELL_BEGIN:
    {
        ActorRecord *object;
        u8 event_option;

        setup.words[0] = RECT_WORD(0x3A0, 0x100);
        setup.words[1] = RECT_WORD(0x20, 0x40);
        decode_and_upload_image(warp_effect_texture_image, &setup.rect);
        upload_vram_row_and_cache(warp_effect_palette_row, CLUT_ID(0, 491), 1, PALETTES_NOT_KEPT);
        object = primary_actor_record;
        warp_effect_active_flag = 1;
        event_option = event->spell.variant;
        warp_position_phase = 0;
        warp_attack_option = event_option;
        warp_attack_event = event->spell.caster;
        ((PlayerRecord *)object)->trail_sprite_source = 0;
        object->tail.player.attack_spell_id = event->spell.spell_id;
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        event->spell.phase++;
    }
    /* fallthrough */
    case WARP_SPELL_WAIT_RELEASE:
        if ((*event->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }
        event->result = create_warp_phase_effect(NODE_HEADER(event->spell.caster)->position, event->spell.caster);
        if (event->result == 0) {
            break;
        }
        event->mode20 = -1;
        event->timer22 = 0x20;
        event->timer1C = 0x10;
        primary_actor_record->action_data.halves.high--;
        event->spell.phase++;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case WARP_SPELL_DELAY:
        event->timer1C--;
        if (event->timer1C >= 0) {
            break;
        }
        event->spell.phase++;
        break;

    case WARP_SPELL_START_LIGHT:
        warp_effect_active_flag = 0;
        event->timer1A = 0x20;
        event->mode20 = 0;
        event->spell.phase++;
        break;

    case WARP_SPELL_LIGHTEN_VIEW:
        colors->view.tint.parts.r += (COLOR_NEUTRAL_LEVEL - colors->view.tint.parts.r) / event->timer1A;
        colors->view.tint.parts.b += (COLOR_NEUTRAL_LEVEL - colors->view.tint.parts.b) / event->timer1A;
        event->timer1A--;
        if (event->timer1A > 0) {
            break;
        }
        colors->view.tint.parts.r = colors->view.tint.parts.b = COLOR_NEUTRAL_LEVEL;
        event->spell.phase++;
        break;

    case WARP_SPELL_WAIT_PARTS:
        if ((s16)warp_effect_counters[0] == 0) {
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(event);
        }
    }
    if (event->mode20 < 0) {
        colors->view.tint.parts.r += (0x20 - colors->view.tint.parts.r) / event->timer22;
        colors->view.tint.parts.b += (0x20 - colors->view.tint.parts.b) / event->timer22;
        event->timer22--;
        if (event->timer22 <= 0) {
            event->mode20 = 0;
        }
    }
    warp_effect_counters[0] = 0;
}



/* Follows the source sprite's offset and spawns the nine warp trail sprites, then brightens and fades
   the effect. */
void advance_effect_phases(WarpPhaseEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 mode;
    u16 mode_value;
    ObjectPosition *offsets;
    SpriteFrameState *data_ptr;

    warp_effect_counters[0] = warp_effect_counters[0] + 1;
    mode = body->phase;
    mode_value = body->phase;

    if (mode == 0) {
        data_ptr = body->source_node->sprite;
        if (body->initialized == 0) {
            if (resolve_record_orientation_or_fallback(data_ptr->source, data_ptr,
                              &body->offset, 0) == 0) {
                if (data_ptr->flags & SPRITE_OFFSCREEN) {
                    body->offset.vz = -0x40;
                }
            }
            body->initialized = 1;
        }

        offsets = body->source_node->position;
        position->x.w.i =
            offsets->x.w.i + body->offset.vx;
        position->y.w.i =
            offsets->y.w.i + body->offset.vy;
        position->z.w.i =
            offsets->z.w.i + body->offset.vz;
        if (spawn_nine_warp_trail_sprites(position) != 0) {
            register_node(NODE_HEADER(body), project_sprite_chain);
            body->phase++;
            return;
        }
    } else if (mode == 1) {
        if ((u8)sprite->color.word < 0xC0) {
            sprite->color.word += 0x202020;
            return;
        }
        body->phase = mode_value + 1;
        return;
    } else if (mode == 2) {
        sprite->color.word += 0xFFEFEFF0;
        if ((u8)sprite->color.word == 0) {
            NODE_MARK_REMOVE(body);
        }
    }
}



/* Position block (three 4-byte slots, only the second halfword of each is used). */

/* Render data the node's sprite member points at. */


/* Allocate and initialize an effect object from the supplied part data. */
void *create_warp_phase_effect(ObjectPosition *source_pos, ActorRecord *caster) {
    GpuRectBuffer init_data;
    ObjectNodeHeader *object;
    WarpPhaseEffectBody *record;
    ObjectPosition *pos;
    SpriteFrameState *sprite;
    void *result;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        init_data.words[0] = RECT_WORD(0x340, 0x100);
        init_data.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(warp_phase_ellipse_parameters, &init_data, 1, 0);

        pos = object->position;
        object->update_callback = advance_effect_phases;
        pos->x.w.i = source_pos->x.w.i;
        pos->y.w.i = source_pos->y.w.i;
        pos->z.w.i = source_pos->z.w.i;

        sprite = object->sprite;
        sprite->source = warp_sprite_entries;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
        record = NODE_BODY(object);
        record->source_node = NODE_HEADER(caster);
    }

    result = NULL;
    if (object != NULL) {
        result = NODE_BODY(object);
    }
    return result;
}


/* Per trail sprite: pick a point by the player's facing, ease this sprite to it, fade out and fire the arrival effects. */
void run_warp_cutscene(WarpTrailMotion *motion, ObjectPosition *position, SpriteFrameState *sprite)
{
    SVECTOR delta;
    SVECTOR base;
    ActorRecord *entity;
    SpriteFrameState *source;

    *warp_effect_counters = *warp_effect_counters + 1;

    switch (motion->state) {
    case 0:
        base.vx = view_reference_entity.x.w.i;
        base.vy = view_reference_entity.y.w.i;
        entity = dungeon_actor_ring_anchor;
        base.vz = entity->ground_height - 0x50;

        resolve_record_orientation_or_fallback(
            actor_direction_sprites[VIEW_DIRECTION(entity->facing)],
            &reference_tile_object, &delta, 0);

        base.vx += delta.vx;
        motion->target_x = base.vx;
        base.vy += delta.vy;
        motion->target_y = base.vy;
        base.vz += delta.vz;
        motion->target_z = base.vz;
        motion->state++;

    /* fallthrough */
    case 1:
        position->velocity_x.w.i +=
            (motion->current_x +
             ((motion->target_x - motion->current_x) / 8) *
                     (motion->phase + 1) -
             position->velocity_x.w.i) /
            motion->timer;

        position->velocity_y.w.i +=
            (motion->current_y +
             ((motion->target_y - motion->current_y) / 8) *
                     (motion->phase + 1) -
             position->velocity_y.w.i) /
            motion->timer;

        position->velocity_z.w.i +=
            (motion->current_z +
             ((motion->target_z - motion->current_z) / 8) *
                     (motion->phase + 1) -
             position->velocity_z.w.i) /
            motion->timer;

        motion->current_x += (position->velocity_x.w.i - motion->current_x) >> 2;
        position->x.w.i = motion->current_x;
        motion->current_y += (position->velocity_y.w.i - motion->current_y) >> 2;
        position->y.w.i = motion->current_y;
        motion->current_z += (position->velocity_z.w.i - motion->current_z) >> 2;
        position->z.w.i = motion->current_z;

        motion->timer--;
        if (motion->timer > 0) {
            return;
        }
        spawn_blinking_sprite_flash(motion->target_x, motion->target_y, motion->target_z);
        motion->timer = 5; motion->state++;
        return;
    case 2:
        sprite->color.c.g -= sprite->color.c.g / motion->timer;
        motion->timer--;
        if (motion->timer > 0) {
            return;
        }
        if (motion->phase == 0) {
            sprite->color.c.g = 0;
            motion->effect_timer = 4;
            warp_trail_spawn_counter = 0;
            motion->state++;
            return;
        }
        break;

    case 3:
        source = &reference_tile_object;
        if (resolve_record_orientation_or_fallback(source->source, source, &base, 0) != 0) {
            spawn_warp_trail_sprites(
                view_reference_entity.x.w.i + base.vx,
                view_reference_entity.y.w.i + base.vy,
                view_reference_entity.z.w.i + base.vz,
                dungeon_actor_ring_anchor->facing, 0);
        }

        motion->effect_timer--;
        if (motion->effect_timer > 0) {
            return;
        }
        create_linked_sprite_pieces(
            view_reference_entity.x.w.i,
            view_reference_entity.y.w.i,
            view_reference_entity.z.w.i - 0x20,
            dungeon_actor_ring_anchor->facing);

        break;
    default:
        return;
    }

    (NODE_HEADER(motion)->flags) |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}



/* Spawn the nine trail sprites at the source position, the last one larger and all fading with distance. */
void *spawn_nine_warp_trail_sprites(ObjectPosition *origin)
{
    s32 i;
    void (*handler)(WarpTrailMotion *, ObjectPosition *, SpriteFrameState *);
    u8 *sub_handler;
    s32 last_index;
    ObjectNodeHeader *obj;
    s32 shade;
    u16 scale;
    u16 x;
    u16 y;
    u16 z;
    SpriteFrameState *render;
    WarpTrailMotion *part;
    ObjectPosition *coords;

    i = 0;
    handler = run_warp_cutscene;
    sub_handler = warp_sprite_entries;
    last_index = 8;
    while (i < 9) {
        obj = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (obj != NULL) {
            obj->update_callback = handler;
            register_node(obj, draw_linked_segment_aligned_quads);
            coords = obj->position;
            x = origin->x.w.i;
            part = NODE_BODY(obj);
            coords->x.w.i = x;
            coords->velocity_x.w.i = x;
            part->current_x = x;
            y = origin->y.w.i;
            coords->y.w.i = y;
            coords->velocity_y.w.i = y;
            part->current_y = y;
            z = origin->z.w.i;
            coords->z.w.i = z;
            coords->velocity_z.w.i = z;
            part->current_z = z;
            render = obj->sprite;
            render->source = sub_handler;
            if (i != last_index) {
                render->scale_y = ONE / 8;
            } else {
                render->scale_y = ONE / 2;
            }
            shade = -0x80 - (last_index - i) * 4;
            scale = render->scale_y;
            render->color.c.g = shade;
            render->scale_x = scale;
            part->phase = i;
            if (i == last_index) {
                part->phase = 7;
            }
            part->timer = last_index;
        }
        i += 1;
    }
    return obj;
}


/*
 * Update position, reduce movement speed, and flag completion when speed runs out.
 *
 * 16.16 fixed-point coordinate: the whole part is the high halfword.
 *
 * The effect record the callback runs on (the object header precedes it).
 */
void advance_effect_motion_and_speed(MotionRecord *motion, ObjectPosition *position)
{
    u16 update_count = warp_effect_counters[0];
    u16 z = position->z.w.i;
    u16 x = position->x.w.i;
    u16 y = position->y.w.i;

    warp_effect_counters[0] = update_count + 1;
    if (position->z.w.i < sample_terrain_surface_height(x, y, z + 2)) {
        position->x.v -= (dir_step_x[motion->direction] * motion->speed) << 11;
        position->y.v -= (dir_step_y[motion->direction] * motion->speed) << 11;
        position->z.v += (0xC0 - motion->speed) << 10;
    }

    motion->speed -= 8;
    if (motion->speed <= 0) {
        NODE_MARK_REMOVE(motion);
    }
}



/* Position block (three 4-byte slots, only the second halfword of each is used). */

/* The effect record (the object header precedes it). */

/* Render data the header's sprite member points at. */

/* Spawn two pairs of effects at random offsets around the source. */
void update_effect_position_and_color(ObjectNodeHeader *parent, s16 effect_param, s32 render_param)
{
    s32 remaining;
    ObjectNodeHeader *effect;
    MotionRecord *record;
    SpriteFrameState *sprite;
    for (remaining = 2; remaining > 0; remaining--) {
        effect = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (effect != 0) {
            effect->update_callback = advance_effect_motion_and_speed;
            register_node(effect, project_sprite_chain);
            record = NODE_BODY(effect);
            effect->position->x.w.i = (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->y.w.i = (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->z.w.i = (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            sprite = effect->sprite;
            sprite->source = warp_scatter_sprite_source;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.word = render_param;
            sprite->depth_bias = 8;
            record->direction = effect_param;
            record->speed = (rand() & 0xFF) | 0x80;
        }
    }
    for (remaining = 2; remaining > 0; remaining--) {
        effect = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (effect != 0) {
            effect->update_callback = advance_effect_motion_and_speed;
            register_node(effect, queue_linked_visible_rectangle_copies);
            record = NODE_BODY(effect);
            effect->position->x.w.i = (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->y.w.i = (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->z.w.i = (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            record->copy.width = 0x20;
            record->copy.height = 0x20;
            record->copy.delta_x = 1;
            record->copy.delta_y = 0;
            record->direction = effect_param;
            record->speed = (rand() & 0xFF) | 0x80;
        }
    }
}


/* Position block (three 4-byte slots, only the second halfword of each is used). */

/* The follower copies only the colour word from the owner's sprite. */
/*
 * Copy the owner's position and colour; flag the follower for removal once the owner is marked for removal.
 *
 * The follower's record (the object header precedes it): it tracks the object stored at +8.
 */
void copy_follower_owner_position_and_color(FollowerRecord *record, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectNodeHeader *owner;
    ObjectPosition *owner_pos;
    s32 owner_done;

    owner = record->owner;
    owner_done = owner->flags & NODE_REMOVE;
    warp_effect_counters[0]++;
    if (owner_done != 0) {
        NODE_MARK_REMOVE(record);
        return;
    }
    sprite->color.word = owner->sprite->color.word;
    owner_pos = record->owner->position;
    position->x.w.i = owner_pos->x.w.i;
    position->y.w.i = owner_pos->y.w.i;
    position->z.w.i = owner_pos->z.w.i;
}


/* Creates an object at its owner's position and initializes its sprite and angle. */
void create_warp_follower_sprite(ObjectNodeHeader *owner, s16 angle) {
    GpuRectBuffer rect;
    ObjectNodeHeader *spawned;
    SpriteFrameState *sprite;
    FollowerRecord *record;

    spawned = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner->next);
    if (spawned != 0) {
        spawned->update_callback = copy_follower_owner_position_and_color;
        register_node(spawned, project_sprite_chain);
        spawned->position->x.w.i = owner->position->x.w.i;
        spawned->position->y.w.i = owner->position->y.w.i;
        spawned->position->z.w.i = owner->position->z.w.i;
        sprite = spawned->sprite;
        sprite->source = warp_follower_sprite_source;
        sprite->scale_x = sprite->scale_y = ONE * 5 / 2;
        sprite->depth_bias = 8;
        sprite->angle_z = angle + ANGLE_QUARTER_TURN;
        record = NODE_BODY(spawned);
        sprite->color.word = COLOR_NEUTRAL;
        record->owner = owner;
        record->angle = angle;
        rect.words[0] = RECT_WORD(0x340, 0x140);
        rect.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(warp_follower_ellipse_first_pass_parameters, &rect, 0, 0);
        draw_textured_ellipse(warp_follower_ellipse_second_pass_parameters, &rect, 1, 0);
    }
}



s32 rcos(s32);
void PushMatrix();
void RotTrans(void *, void *, s32 *);

/* Per-frame projectile step: fade in/out, fly along its heading, attack actors on each tile it enters and expire. */
void update_warp_camera_and_effects(LinkedWarpProjectileBody *entity, ObjectPosition *motion, SpriteFrameState *sprite) {
    typedef struct Local20 {
        s16 unk0;
        u16 unk2;
        s16 unk4;
        u16 unk6;
        s16 unk8;
        u16 unkA;
        s32 unkC;
        s32 unk10;
        s32 unk14;
    } Local20;
    typedef struct Local38 {
        s16 unk0;
        s16 unk2;
        s16 unk4;
    } Local38;
    Local20 warp_params;
    Local38 zero_vec;
    s32 rotated;
    s16 phase;
    s16 hits_left;
    s32 tile_y;
    s32 component;
    s32 dz;
    s8 level;
    s8 want_kind;
    u8 tint;
    u8 next_tint;
    u8 tint_out;
    u8 next_tint_out;
    u16 saved_x;
    u16 saved_y;
    ActorRecord *node;
    LinkedWarpProjectileBody *linked_body;
    ObjectNodeHeader *attached;
    ObjectPosition *attached_position;
    SpriteFrameState *info;
    void *head;
    void *link;

    link = entity->linked_node;
    if (link == 0) {
        phase = entity->phase;
        if (phase == 0) {
            tint = sprite->color.c.r;
            next_tint = tint + ((COLOR_NEUTRAL_LEVEL - tint) / entity->fade_ticks);
            sprite->color.c.r = next_tint;
            sprite->color.c.g = next_tint;
            sprite->color.c.b = next_tint;
            entity->fade_ticks--;
            if (entity->fade_ticks <= 0) {
                sprite->color.word = COLOR_NEUTRAL;
                entity->phase++;
            }
        } else if (phase >= 2) {
            tint_out = sprite->color.c.r;
            next_tint_out = tint_out - (tint_out / entity->fade_ticks);
            sprite->color.c.r = next_tint_out;
            sprite->color.c.g = next_tint_out;
            sprite->color.c.b = next_tint_out;
            entity->fade_ticks--;
            if (entity->fade_ticks <= 0) {
                sprite->color.word = 0;
                NODE_MARK_REMOVE(entity);
                return;
            }
            if (entity->phase >= 3) {
                return;
            }
        }
        motion->velocity_x.v = rcos(entity->heading) << 8;
        motion->velocity_y.v = rsin(entity->heading) << 8;
        level = sprite->frame_index;
        if (level < 3) {
            component = motion->velocity_x.v;
            component -= component >> (level + 1);
            motion->velocity_x.v = component;
            motion->velocity_y.v -= motion->velocity_y.v >> (sprite->frame_index + 1);
        }
        motion->z.v = motion->z.v - motion->velocity_z.v;
        motion->x.v = motion->x.v + motion->velocity_x.v;
        motion->y.v = motion->y.v + motion->velocity_y.v;
        motion->z.v = motion->z.v + motion->velocity_z.v;
        sprite->angle_x = ANGLE_QUARTER_TURN;
        sprite->angle_z = (calculate_planar_heading(0, 0, motion->velocity_x.v >> 16,
            motion->velocity_y.v >> 16) - ANGLE_QUARTER_TURN);
        advance_animation_index_within_bounds(sprite, &entity->animation_index, entity->animation_start, entity->animation_end);
        copy_anim_entry_and_widen_fields(&entity->animation_state, sprite->frame_entry);
        if (sprite->flags & SPRITE_ANIM_ENDED) {
            sprite->frame_index = 0;
        }
        if (entity->hits_left > 0) {
            entity->current_tile.tile.x = motion->x.w.i / TILE_SIZE;
            tile_y = motion->y.w.i / TILE_SIZE;
            entity->current_tile.tile.y = tile_y;
            if (entity->previous_tile.packed != entity->current_tile.packed) {
                if (check_left_tile_and_center_height(tile_center(entity->current_tile.tile.x),
                    tile_center(tile_y), motion->z.w.i) != 0) {
                    entity->fade_ticks = 4;
                    entity->phase = 3;
                    return;
                }
                node = primary_actor_record;
                head = node;
                link = node->next_actor_header;
                node = NODE_BODY(link);
                if (node != head) {
                    do {
                        info = NODE_HEADER(node)->sprite;
                        if (info->tile_x == entity->current_tile.tile.x) {
                            if (info->tile_y == entity->current_tile.tile.y) {
                                dz = node->ground_height;
                                component = motion->z.w.i;
                                dz -= component;
                                if (dz < 0) {
                                    dz = 0 - dz;
                                }
                                if (dz < 0x40) {
                                    /*
                                     * BUG: Gaia Shoot passes water flags 0xA instead of wind flags 0xC, so
                                     * damage affinity and the impact effect use water.
                                     * Found and documented by the Azure Dreams community
                                     * (adrando.com/guide/bugs.html).
                                     */
                                    apply_attack_power_and_element_effects(node, 0xC, warp_attack_option, ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                        entity->damage_power << 9, warp_attack_event, 2);
                                }
                            }
                        }
                        node = NODE_BODY(node->next_actor_header);
                    } while (node != primary_actor_record);
                }
                saved_x = entity->current_tile.tile.x;
                saved_y = entity->current_tile.tile.y;
                hits_left = --entity->hits_left;
                entity->previous_tile.tile.x = saved_x;
                entity->previous_tile.tile.y = saved_y;
                if (hits_left <= 0) {
                    entity->fade_ticks = 4;
                    entity->phase++;
                }
            }
        }
        create_positioned_linked_mesh_effect(motion->x.w.i, motion->y.w.i,
            motion->z.w.i, entity->heading);
        create_fading_copy_effect(&entity->animation_state, motion, sprite);
        return;
    } else {
        attached = (void *) ((s32) link | 0x80000000);
        if (attached->flags & NODE_REMOVE) {
            NODE_MARK_REMOVE(entity);
            return;
        }
        link = attached->position;
        info = attached->sprite;
        attached_position = link;
        motion->x.w.i = attached_position->x.w.i;
        motion->y.w.i = attached_position->y.w.i;
        motion->z.w.i = attached_position->z.w.i;
        sprite->angle_x = info->angle_x;
        sprite->angle_y = info->angle_y;
        sprite->angle_z = info->angle_z;
        sprite->scale_x = info->scale_x;
        sprite->scale_y = info->scale_y;
        sprite->offset_x = info->offset_x;
        sprite->color.word = info->color.word;
        want_kind = warp_piece_attachment_kinds[entity->piece_index];
        linked_body = NODE_BODY(attached);
        if ((want_kind >= 0) && (info->frame_index == want_kind)) {
            PushMatrix(attached);
            set_effect_gte_matrix(&entity->animation_state, motion, sprite);
            zero_vec.unk0 = 0;
            zero_vec.unk2 = 0;
            zero_vec.unk4 = 0;
            RotTrans(&zero_vec, &motion->velocity_x.v, &rotated);
            PopMatrix();
            warp_params.unk2 = motion->velocity_x.v;
            warp_params.unk6 = motion->velocity_y.v;
            warp_params.unkA = motion->velocity_z.v;
            warp_params.unkC = rcos(linked_body->heading) * 0x10;
            warp_params.unk10 = rsin(linked_body->heading) * 0x10;
            warp_params.unk14 = 0;
            spawn_opposite_offset_effect(&warp_params, linked_body->heading);
        }
        set_animation_entry_address(sprite, info->frame_index);
        copy_anim_entry_and_widen_fields(&entity->animation_state, sprite->frame_entry);
    }
}


typedef struct Obj Obj;



/* Signed step of a heading given as twice its direction number (0 to 14). */
static __inline__ s16 dir_step(s16 *table, u16 offset) {
    return table[offset >> 1];
}

/* Creates twelve linked sprite pieces at an offset from the given position and angle. */
void *create_linked_sprite_pieces(s16 x, s16 y, s16 z, s16 heading) {
    ObjectNodeHeader *objects[12];
    s32 piece_index;
    s16 *x_offsets;
    SpriteFrameState *color_table;
    SpriteFrameState *sprite;
    LinkedWarpProjectileBody *effect_state;
    ObjectPosition *position;
    u8 color_first;
    u32 color_second;
    u32 offset_addr;
    s32 y_offset;
    u16 sprite_flags;

    if (has_enough_available_nodes(12) == 0) {
        return 0;
    }

    piece_index = 0;
    x_offsets = dir_step_x;
    color_table = &reference_tile_object;
    while (piece_index < 12) {
        ObjectNodeHeader **list_head;

        if (piece_index != 0) {
            list_head = &objects[0]->next;
        } else {
            list_head = &scene_object_list_anchor.next;
        }
        objects[piece_index] = allocate_list_node(NODE_SPRITE, list_head);
        objects[piece_index]->update_callback = update_warp_camera_and_effects;
        register_node(objects[piece_index], draw_linked_model_chain);

        offset_addr = (heading >> 8) & 0xE;
        position = objects[piece_index]->position;
        position->x.w.i = x + (dir_step(x_offsets, offset_addr) << 5);
        y_offset = dir_step(dir_step_y, offset_addr) << 5;
        position->z.w.i = z;
        position->y.w.i = y + y_offset;

        sprite = objects[piece_index]->sprite;
        sprite->offset_x = 0x1000;
        sprite->scale_y = ONE;
        sprite->scale_x = ONE;
        sprite->source = &warp_piece_slots[piece_index];
        sprite_flags = sprite->flags;
        sprite->tpage_abr = BLEND_ADD;
        sprite->angle_x = ANGLE_QUARTER_TURN;
        sprite->angle_z = heading - ANGLE_QUARTER_TURN;
        sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);

        effect_state = NODE_BODY(objects[piece_index]);
        if (piece_index != 0) {
            if (warp_piece_link_parents[piece_index] != 0) {
                effect_state->linked_node = (void *)((u32)objects[warp_piece_link_parents[piece_index] - 1] & 0x7FFFFFFF);
            } else {
                effect_state->linked_node = objects[piece_index - 1];
            }
        }

        effect_state->fade_ticks = 4;
        effect_state->animation_end = 15;
        effect_state->animation_index = 1;
        effect_state->heading = heading;
        effect_state->piece_index = piece_index;
        effect_state->hits_left = 8;
        color_first = color_table->tile_x;
        effect_state->current_tile.tile.x = color_first;
        effect_state->previous_tile.tile.x = color_first;
        color_second = color_table->tile_y;
        effect_state->current_tile.tile.y = color_second;
        effect_state->previous_tile.tile.y = color_second;
        piece_index++;
    }

    return objects[0];
}



/* Expands an animation entry into a matrix: the rotation is copied, the byte translation widened. */
void copy_anim_entry_and_widen_fields(MATRIX *dst, AnimEntry *src)
{
    __builtin_memcpy(dst->m, src->m, sizeof(dst->m));
    dst->t[0] = src->t[0];
    dst->t[1] = src->t[1];
    dst->t[2] = src->t[2];
}


/* Select the current frame, then step its index and set the clamp flag at either limit. */
void advance_animation_index_within_bounds(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index) {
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


/*
 * Sets the player's current entry address using a 22-byte stride.
 *
 * Animation player state (see advance_animation_index_within_bounds): the first word is the
 * current entry in the owner's table.
 *
 * Owner of the animation table.
 */
void set_animation_entry_address(SpriteFrameState *sprite, s16 entry_index) {
    LauncherAnimationSlot *slot = sprite->source;

    sprite->frame_entry = &slot->entries[entry_index];
}




extern struct MATRIX *CompMatrix(void *, void *, void *);
extern void ReadRotMatrix(void *);
extern void TransMatrix(void *, void *);
extern void SetRotMatrix(void *);
extern void SetTransMatrix(void *);
extern void RotMatrixX(u16, void *);
extern struct MATRIX *RotMatrixY(s32, void *);
extern struct MATRIX *RotMatrixZ(s32, void *);

/* Build and install a transform from position, rotation, and a base matrix. */
void set_effect_gte_matrix(MATRIX *base_matrix, ObjectPosition *position, SpriteFrameState *sprite)
{
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    MATRIX matrix;

    scratch->translation.vx = position->x.w.i;
    scratch->translation.vy = position->y.w.i;
    scratch->translation.vz = position->z.w.i;
    ReadRotMatrix(&matrix);

    scratch->matrix_50.m[0][0] = scratch->matrix_50.m[1][1] =
        scratch->matrix_50.m[2][2] = 0x1000;
    scratch->matrix_50.m[0][1] = scratch->matrix_50.m[0][2] =
        scratch->matrix_50.m[1][0] = scratch->matrix_50.m[1][2] =
        scratch->matrix_50.m[2][0] = scratch->matrix_50.m[2][1] = 0;

    RotMatrixX(sprite->angle_x, &scratch->matrix_50);
    RotMatrixZ(sprite->angle_z, &scratch->matrix_50);
    RotMatrixY(sprite->angle_y, &scratch->matrix_50);
    TransMatrix(&scratch->matrix_50, &scratch->translation);
    CompMatrix(&scratch->matrix_50, base_matrix, &scratch->matrix_D0);
    SetTransMatrix(&scratch->matrix_D0);
    SetRotMatrix(&scratch->matrix_D0);
}


/* Fade RGB toward black and set flags when red falls below eight. */
void fade_warp_color_by_half(MATRIX *owner, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    *warp_effect_counters = *warp_effect_counters + 1;
    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 1);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 1);
    sprite->color.c.b = blue - (blue >> 1);
    if (sprite->color.c.r < 8) {
        NODE_MARK_REMOVE(owner);
    }
}


/* Draw each registered sprite with all twelve model slots. */
s32 draw_warp_pieces(MATRIX *frame, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectNodeHeader *next;
    /* The setter receives the sprite for each piece. At the end of the group
     * the same cursor receives the next draw node. */
    void *entry_or_link;
    LauncherAnimationSlot *slot_base = warp_piece_slots;
    LauncherAnimationSlot *slot;
    s32 slot_index;

    for (;;) {
        slot_index = 0;
        slot = slot_base;
        entry_or_link = sprite;
        while (slot_index < 12) {
            sprite->source = slot++;
            set_animation_entry_address(entry_or_link, sprite->frame_index);
            slot_index++;
            copy_anim_entry_and_widen_fields(frame, sprite->frame_entry);
            transform_shade_and_queue_model_quads(frame, position, sprite, sprite->depth_bias);
            entry_or_link = sprite;
        }

        entry_or_link = NODE_HEADER(frame)->chain_next;
        if (entry_or_link == 0) {
            break;
        }
        next = entry_or_link;
        frame = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
    return 0;
}



/* Creates an object and copies the supplied triplet, state fields, and 32-byte data block. */
void *create_fading_copy_effect(MATRIX *source_frame, ObjectPosition *source_position, SpriteFrameState *source_sprite)
{
    ObjectNodeHeader *object;
    ObjectPosition *triplet;
    SpriteFrameState *state;
    void *frame; /* no type: the copy reads and writes unaligned words */

    object = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = fade_warp_color_by_half;
        register_node(object, draw_warp_pieces);
        triplet = object->position;
        triplet->x.w.i = source_position->x.w.i;
        triplet->y.w.i = source_position->y.w.i;
        triplet->z.w.i = source_position->z.w.i;
        state = object->sprite;
        state->scale_x = source_sprite->scale_x;
        state->scale_y = source_sprite->scale_y;
        state->offset_x = source_sprite->offset_x;
        state->angle_x = source_sprite->angle_x;
        state->angle_y = source_sprite->angle_y;
        state->angle_z = source_sprite->angle_z;
        state->color.word = source_sprite->color.word;
        state->flags = source_sprite->flags;
        state->frame_entry = source_sprite->frame_entry;
        state->source = source_sprite->source;
        state->tpage_abr = source_sprite->tpage_abr;
        state->frame_index = source_sprite->frame_index;
        frame = NODE_BODY(object);
        memcpy(frame, source_frame, sizeof(MATRIX));
    }
    return object;
}


/* Update two animated points, fade their intensity, and flag expiration. */
void animate_waving_point_pair_and_fade(WavingSegmentEffectBody *body, ObjectPosition *points, SpriteFrameState *sprite) {
    s32 phase_angle;
    s32 phase_step;
    s32 side_offset_x;
    s32 side_offset_y;
    s32 radial_offset_x;
    s32 radial_offset_y;
    s32 start_wave_x;
    s32 start_wave_y;
    s32 direction_x;
    s32 direction_y;
    s32 end_wave_x;
    s32 end_wave_y;
    s32 side_direction_x;
    s32 side_direction_y;
    u8 intensity;

    phase_step = body->wave_phase;
    phase_angle = (s16)(phase_step << 6);
    *warp_effect_counters = *warp_effect_counters + 1;
    start_wave_x = rsin(phase_angle);
    points->x.v = (body->origin_x << 0x10) +
        ((start_wave_x * rcos(body->angle
            + ANGLE_QUARTER_TURN) * body->wave_radius) >> 7);
    start_wave_y = rsin(phase_angle);
    points->y.v = (body->origin_y << 0x10) +
        ((start_wave_y * rsin(body->angle
            + ANGLE_QUARTER_TURN) * body->wave_radius) >> 7);
    points->z.v = (body->origin_z << 0x10) +
        ((rcos(phase_angle) * body->wave_radius) << 5);
    end_wave_x = rsin(phase_angle);
    direction_x = rcos(body->angle + ANGLE_QUARTER_TURN);
    side_direction_x = rcos(body->angle + ANGLE_HALF_TURN);
    radial_offset_x = end_wave_x * direction_x;
    radial_offset_x *= body->wave_radius;
    side_offset_x = side_direction_x * body->segment_length;
    points->velocity_x.v = (body->origin_x << 0x10) +
        (radial_offset_x >> 7) + (side_offset_x << 6);
    end_wave_y = rsin(phase_angle);
    direction_y = rsin(body->angle + ANGLE_QUARTER_TURN);
    side_direction_y = rsin(body->angle + ANGLE_HALF_TURN);
    radial_offset_y = end_wave_y * direction_y;
    radial_offset_y *= body->wave_radius;
    side_offset_y = side_direction_y * body->segment_length;
    points->velocity_y.v = (body->origin_y << 0x10) +
        (radial_offset_y >> 7) + (side_offset_y << 6);
    points->velocity_z.v = (body->origin_z << 0x10) +
        ((rcos(phase_angle) * body->wave_radius) << 5);
    body->segment_length += 2;
    body->wave_phase++;
    intensity = sprite->color.c.g;
    sprite->color.c.g = intensity - (intensity >> 3);
    body->ticks_left--;
    if (body->ticks_left <= 0) {
        (NODE_HEADER(body)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    body->elapsed_ticks++;
}



/* Creates an effect at the supplied position and initializes its rendering and state. */
void *create_positioned_linked_mesh_effect(s16 x, s16 y, s16 z, s16 effect_param) {
    WavingSegmentEffectBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteFrameState *render_state;

    effect = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = animate_waving_point_pair_and_fade;
        register_node(effect, draw_linked_segment_aligned_quads);
        position = effect->position;
        effect_state = NODE_BODY(effect);
        position->velocity_x.w.i = x;
        position->x.w.i = x;
        position->velocity_y.w.i = y;
        position->y.w.i = y;
        position->velocity_z.w.i = z;
        position->z.w.i = z;
        render_state = effect->sprite;
        render_state->scale_x = render_state->scale_y = ONE / 8;
        render_state->color.c.g = 0x20;
        render_state->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_state->source = &warp_sprite_entries;
        render_state->tpage_abr = BLEND_ADD;
        effect_state->ticks_left = 0x20;
        effect_state->wave_radius = 0x10;
        effect_state->angle = effect_param;
        effect_state->segment_length = 0x18;
        effect_state->wave_phase = rand();
        effect_state->origin_x = x;
        effect_state->origin_y = y;
        effect_state->origin_z = z;
    }
    return effect;
}


/* Colour bytes of the effect's render data. */
/* Fade the effect color and set flags when red falls below four. */
void fade_warp_color_by_quarter(WarpTrailSpriteBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    warp_effect_counters[0]++;

    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 2);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 2);
    sprite->color.c.b = blue - (blue >> 2);

    if (sprite->color.c.r < 4) {
        NODE_MARK_REMOVE(body);
    }
}



/* Spawns an effect actor or builds a curved trail toward the saved position. */
void *spawn_warp_trail_sprites(s16 x, s16 y, s16 z, s16 angle, s16 spawn_actor) {
    ObjectNodeHeader *actor;
    WarpTrailSpriteBody *trail_body;
    ObjectPosition *coord;
    SpriteFrameState *prim;
    s16 step_x;
    s16 step_y;
    s16 step_z;
    s16 trail_x;
    s16 trail_y;
    s16 trail_z;
    s32 trail_index;

    actor = NULL;
    if (spawn_actor != 0) {
        actor = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (actor != NULL) {
            actor->update_callback = fade_warp_color_by_quarter;
            register_node(actor, project_sprite_chain);
            coord = actor->position;
            coord->x.w.i = x;
            coord->y.w.i = y;
            coord->z.w.i = z;
            prim = actor->sprite;
            prim->scale_x = prim->scale_y = ONE / 4;
            prim->source = warp_sprite_entries;
            prim->color.word = COLOR_NEUTRAL;
            prim->tpage_abr = BLEND_ADD;
            prim->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            trail_body = NODE_BODY(actor);
            trail_body->fade_parameter = 16;
        }
    } else {
        if (warp_trail_spawn_counter == 3) {
            step_x = (warp_motion_target.x - x) / 16;
            step_y = (warp_motion_target.y - y) / 16;
            step_z = (warp_motion_target.z - z) / 16;
            trail_x = x + step_x;
            trail_y = y + step_y;
            trail_z = z + step_z;
            for (trail_index = 0; trail_index < 16; trail_index++) {
                spawn_warp_trail_sprites(trail_x + ((rcos(angle) * rsin(trail_index << 7)) >> 21),
                              trail_y + ((rsin(angle) * rsin(trail_index << 7)) >> 21),
                              trail_z, angle, 1);
                trail_x += step_x;
                trail_y += step_y;
                trail_z += step_z;
            }
        }
        if (warp_trail_spawn_counter == 0) {
            warp_motion_target.x = x;
            warp_motion_target.y = y;
            warp_motion_target.z = z;
        }
        warp_trail_spawn_counter++;
    }
    return actor;
}
