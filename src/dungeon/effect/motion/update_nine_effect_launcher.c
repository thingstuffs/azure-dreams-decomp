#include "slus.h"
#include "engine/resource.h"
#include "shared/audio_commands.h"
/* Homing attack movement, linked visual copies, and particle creation. */
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/effect/motion/update_nine_effect_launcher.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/travel.h"
#include "engine/graphics.h"
#include "dungeon/system.h"

void (*const dungeon_ovl_19a332c_entry)(ImageTintTransitionBody *transition) = advance_image_tint_transition;

/* Load the paired effects, dim and restore the scene tint, then wait for cleanup. */
void advance_image_tint_transition(ImageTintTransitionBody *transition) {
    GpuRectBuffer setup_args;
    s32 state_or_frames;
    s32 phase;
    u8 transition_kind;
    ActorRecord *transition_data;
    GameWork *levels;
    PlayerRecord *active_state;
    ActorRecord *source_data;

    levels = &g_game_work;
    state_or_frames = (s16)transition->spell.phase;
    switch (state_or_frames) {
    case 0:
        setup_args.words[0] = 0x010003A0;
        setup_args.words[1] = 0x400020;
        decode_and_upload_image(&tint_transition_image, (RECT *)&setup_args);
        upload_vram_row_and_cache(&tint_transition_vram_row, 0x7AC0, 1, 2);
        tint_transition_image_pending = 1;
        transition_kind = transition->spell.variant;
        active_state = (PlayerRecord *)primary_actor_record;
        D_800269D0 = 0;
        tint_transition_kind = transition_kind;
        /* Reading the caster through its slot keeps the load after tint_transition_kind. */
        {
            ActorRecord **caster_slot = &transition->spell.caster;
            source_data = *caster_slot;
        }
        active_state->trail_sprite_source = 0;
        tint_transition_source = source_data;
        active_state->actor.tail.player.attack_spell_id = transition->spell.spell_id;
        clear_nonplayer_actor_node_flag(active_state);
        primary_actor_record->action_timer = 0x14;
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        transition->spell.phase++;
    case 1:
        if (!(*transition->spell.context & 0x80)) {
            break;
        }
        transition_data = transition->spell.caster;
        transition->launcher = create_double_ellipse_sprite_effect(NODE_HEADER(transition_data)->position, transition_data);
        if (transition->launcher == NULL) {
            break;
        }
        transition->dimming = -1;
        transition->dim_frames = 0x20;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        transition->spell.phase++;
        break;
    case 2:
        state_or_frames = 0x10;
        if (tint_transition_image_pending != 0) {
            break;
        }
        transition->restore_frames = state_or_frames;
        transition->spell.phase++;
        break;
    case 3:
        levels->view.tint.parts.tint_g = (u8) (levels->view.tint.parts.tint_g + ((s32) (0x80
            - levels->view.tint.parts.tint_g) / (s16) transition->restore_frames));
        levels->view.tint.parts.tint_r = levels->view.tint.parts.tint_r + ((s32) (0x80 - levels->view.tint.parts.tint_r) / transition->restore_frames);
        transition->restore_frames--;
        if ((s16)transition->restore_frames > 0) {
            break;
        }
        levels->view.tint.parts.tint_r = levels->view.tint.parts.tint_g = 0x80;
        transition->spell.phase++;
        break;
    case 4:
        if (image_tint_update_count != 0) {
            break;
        }
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_HEADER(transition)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    default:
        break;
    }
update_dimming:
    if (transition->dimming < 0) {
        levels->view.tint.parts.tint_g = (u8) (levels->view.tint.parts.tint_g + ((s32) (0x20
            - levels->view.tint.parts.tint_g) / (s16) transition->dim_frames));
        levels->view.tint.parts.tint_r = (u8) (levels->view.tint.parts.tint_r + ((s32) (0x20
            - levels->view.tint.parts.tint_r) / (s16) transition->dim_frames));
        transition->dim_frames--;
        if ((s16)transition->dim_frames <= 0) {
            transition->dimming = 0;
        }
    }
    image_tint_update_count = 0;
}
/* Places the launcher on its owner, brightens it, spawns nine linked effects, then fades out. */

void update_nine_effect_launcher(EllipseEffectBody *entity, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 state;
    SpriteFrameState *owner_sprite;
    ObjectPosition *origin;

    image_tint_update_count++;
    state = entity->state;

    if (state == 0) {
        owner_sprite = entity->owner->sprite;
        if (entity->active == 0) {
            if (resolve_record_orientation_or_fallback(owner_sprite->source, owner_sprite,
                              &entity->offset, 0) != 0) {
                entity->active = 1;
            } else if (owner_sprite->flags & SPRITE_OFFSCREEN) {
                entity->active = 1;
                entity->offset.vz = -0x40;
            }
            if (entity->active == 0) {
                return;
            }
        }

        origin = entity->owner->position;
        position->x.w.i = origin->x.w.i + entity->offset.vx;
        position->y.w.i = origin->y.w.i + entity->offset.vy;
        position->z.w.i = origin->z.w.i + entity->offset.vz;
        register_node(NODE_HEADER(entity), project_sprite_chain);
        entity->state++;
        return;
    }

    if (state == 1) {
        if (sprite->color.c.r < 0xC0) {
            sprite->color.word += 0x00202020U;
            return;
        }
        if (create_nine_linked_effects(position->x.w.i, position->y.w.i, position->z.w.i,
                          tint_transition_source->facing) != 0) {
            entity->state++;
        }
        return;
    }

    if (state == 2) {
        sprite->color.word += 0xFFFBFBFCU;
        if (sprite->color.c.r == 0) {
            NODE_MARK_REMOVE(entity);
        }
    }
}

/* Loads two effect textures and creates an object with copied coordinates, fixed sprite scales, and an
   owner link. */
EllipseEffectBody *create_double_ellipse_sprite_effect(ObjectPosition *source_position, ActorRecord *owner_body)
{
    GpuRectBuffer rect;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    EllipseEffectBody *effect;
    EllipseEffectBody *result;

    obj = allocate_flagged_object_node(2);
    if (obj != NULL) {
        rect.words[0] = 0x01000340;
        rect.words[1] = 0x200020;
        draw_textured_ellipse(&double_ellipse_first_parameters, &rect.rect, 1, 0);
        rect.words[0] = 0x01200340;
        rect.words[1] = 0x200020;
        draw_textured_ellipse(&launcher_second_ellipse_parameters, &rect.rect, 1, 0);
        position = obj->position;
        obj->update_callback = update_nine_effect_launcher;
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;
        sprite = obj->sprite;
        sprite->source = &double_ellipse_effect_commands;
        sprite->scale_x = sprite->scale_y = 0xC00;
        effect = NODE_BODY(obj);
        effect->owner = NODE_HEADER(owner_body);
    }
    result = NULL;
    if (obj != NULL) {
        result = NODE_BODY(obj);
    }
    return result;
}

/* Advances an accelerating particle, fades its color, and eases its scale toward 0x400 until its
   countdown ends. */
void move_fade_and_expand_effect(HomingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite_data)
{
    s32 next_x;
    u16 scale;
    u16 count_or_scale;
    u8 brightness;
    u8 faded_brightness;
    count_or_scale = image_tint_update_count + 1;
    next_x = motion->x.v + motion->velocity_x.v;
    image_tint_update_count = (u16) count_or_scale;
    motion->x.v = next_x;
    motion->y.v = motion->y.v + motion->velocity_y.v;
    motion->z.v = motion->z.v + motion->velocity_z.v;
    motion->velocity_z.v += 0xC000;
    advance_sprite_animation_and_textures(sprite_data);
    brightness = sprite_data->color.c.r;
    faded_brightness = brightness - (((s32) brightness) / effect->remaining_ticks);
    sprite_data->color.c.r = faded_brightness;
    sprite_data->color.c.g = faded_brightness;
    sprite_data->color.c.b = faded_brightness;
    scale = sprite_data->scale_x;
    count_or_scale = scale + (((s32) (0x400 - scale)) / effect->remaining_ticks);
    sprite_data->scale_x = count_or_scale;
    sprite_data->scale_y = count_or_scale;
    effect->remaining_ticks--;
    if ((s16)effect->remaining_ticks <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates the requested number of gray particles with random velocities, animation frames, and lifetimes. */
void *spawn_random_motion_particles(s16 x, s16 y, s16 z, s16 heading, s16 count)
{
    ObjectNodeHeader *particle = 0;
    s16 base_angle = (s16)heading;
    s32 remaining = count;

    while (remaining > 0) {
        particle = allocate_flagged_object_node(0x202);
        if (particle != 0) {
            s32 angle_offset;
            s32 move_angle;
            ObjectPosition *motion;
            SpriteFrameState *sprite;
            HomingEffectBody *extra;

            particle->update_callback = move_fade_and_expand_effect;
            register_node(particle, project_sprite_chain);
            motion = particle->position;
            motion->x.w.i = x;
            motion->y.w.i = y;
            motion->z.w.i = z + 0x10;

            angle_offset = (s16)((rand() & 0x7FF) - 0x400);
            angle_offset -= 0x800;
            move_angle = base_angle + angle_offset;
            motion->velocity_x.v = rcos(move_angle) << 6;
            motion->velocity_y.v = rsin(move_angle) << 6;
            motion->velocity_z.v =
                (rand() & 0x1FFFF) - 0x10000;

            sprite = particle->sprite;
            sprite->scale_x = sprite->scale_y = 0x1000;
            sprite->color.word = 0x808080;
            select_record_entry_and_value(sprite, random_motion_particle_sprite_sources, rand() & 7);

            extra = NODE_BODY(particle);
            extra->remaining_ticks = (rand() & 7) + 0x10;
            extra->heading = heading;
        }
        remaining--;
    }
    return particle;
}

/* Moves a particle with vertical acceleration, fades its grayscale color, and removes it when its
   lifetime expires. */
void advance_effect_motion_and_color_fade(HomingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 velocity_x;
    s32 velocity_y;
    u16 update_count;
    u8 brightness;
    u8 faded_brightness;

    update_count = image_tint_update_count;
    velocity_x = motion->velocity_x.v;
    velocity_y = motion->velocity_y.v;
    image_tint_update_count = update_count + 1;
    motion->x.v += velocity_x;
    motion->y.v += velocity_y;
    motion->z.v = motion->z.v + motion->velocity_z.v;
    motion->velocity_z.v += 0x2000;
    brightness = sprite->color.c.r;
    faded_brightness = brightness - (brightness >> 4);
    sprite->color.c.r = faded_brightness;
    sprite->color.c.g = faded_brightness;
    sprite->color.c.b = faded_brightness;
    effect->remaining_ticks--;
    if ((s16)effect->remaining_ticks <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates up to 32 gray particles with velocities distributed around a ring oriented by the supplied
   angle. */
void *spawn_thirty_two_angled_particles(s16 x, s16 y, s16 z, s16 angle, s32 unused_context) {
    s32 direction_x;
    s32 direction_y;
    s32 ring_angle;
    s32 direction_angle;
    s32 particle_index;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    ObjectNodeHeader *particle;
    /* UNION: effect_state holds the sprite color word and flags, then the new particle's body pointer; one
     * s32 or one pointer does not match. */
    union { HomingEffectBody * pointer; s32 value; } effect_state;
    s32 size_texture;

    particle_index = 0;
    direction_angle = angle + 0x400;
    while (particle_index < 0x20) {
        particle = allocate_flagged_object_node(0x202);
        if (particle != NULL) {
            particle->update_callback = advance_effect_motion_and_color_fade;
            register_node(particle, project_sprite_chain);
            motion = particle->position;
            motion->x.w.i = x;
            motion->y.w.i = y;
            motion->z.w.i = z;
            ring_angle = particle_index << 7;
            direction_x = rcos(direction_angle);
            motion->velocity_x.v = ((s32) (direction_x * rcos(ring_angle)) >> 6);
            direction_y = rsin(direction_angle);
            motion->velocity_y.v = ((s32) (direction_y * rcos(ring_angle)) >> 6);
            motion->velocity_z.v = (rsin(ring_angle) << 6);
            effect_state.value = 0x808080;
            sprite = particle->sprite;
            size_texture = 0x400;
            sprite->scale_x = sprite->scale_y = size_texture;
            size_texture = (s32)&positioned_motion_sprite_data;
            sprite->color.word = effect_state.value;
            effect_state.value = sprite->flags;
            sprite->source = (void *)size_texture;
            sprite->tpage_abr = 0x20;
            sprite->flags = effect_state.value | 0xC;
            effect_state.pointer = NODE_BODY(particle);
            effect_state.pointer->remaining_ticks = 0xC;
            effect_state.pointer->heading = angle;
        }
        particle_index += 1;
    }
    return particle;
}

/* Reduces each sprite color channel by a quarter and removes the effect when red falls below 4. */
void fade_effect_color_by_quarter(TrailFadeBody *effect_data, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    image_tint_update_count++;

    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 2);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 2);
    sprite->color.c.b = blue - (blue >> 2);

    if (sprite->color.c.r < 4) {
        NODE_MARK_REMOVE(effect_data);
    }
}

/* Creates a fading sprite or samples positions and emits 16 sprites along a curved trail on the fourth
   call. */
ObjectNodeHeader *spawn_effect_actor_or_curved_trail(s16 x, s16 y, s16 z, s16 angle, s16 spawn_actor) {
    ObjectNodeHeader *actor;
    TrailFadeBody *trail;
    ObjectPosition *coord;
    SpriteFrameState *prim;
    s16 step_x;
    s16 step_y;
    s16 step_z;
    s16 path_x;
    s16 path_y;
    s16 path_z;
    s32 point_index;

    actor = NULL;
    if (spawn_actor != 0) {
        actor = allocate_flagged_object_node(514);
        if (actor != NULL) {
            actor->update_callback = fade_effect_color_by_quarter;
            register_node(actor, project_sprite_chain);
            coord = actor->position;
            coord->x.w.i = x;
            coord->y.w.i = y;
            coord->z.w.i = z;
            prim = actor->sprite;
            prim->scale_x = prim->scale_y = 2048;
            prim->source = positioned_motion_sprite_data;
            prim->color.word = 0x808080;
            prim->tpage_abr = 96;
            prim->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            trail = NODE_BODY(actor);
            trail->initial_value = 16;
        }
    } else {
        if (curved_trail_sample_count == 3) {
            step_x = (curved_trail_position.x - x) / 16;
            step_y = (curved_trail_position.y - y) / 16;
            step_z = (curved_trail_position.z - z) / 16;
            path_x = x + step_x;
            path_y = y + step_y;
            path_z = z + step_z;
            for (point_index = 0; point_index < 16; point_index++) {
                spawn_effect_actor_or_curved_trail(path_x + ((rcos(angle) * rsin(point_index << 7)) >> 21),
                              path_y + ((rsin(angle) * rsin(point_index << 7)) >> 21),
                              path_z, angle, 1);
                path_x += step_x;
                path_y += step_y;
                path_z += step_z;
            }
        }
        if (curved_trail_sample_count == 0) {
            curved_trail_position.x = x;
            curved_trail_position.y = y;
            curved_trail_position.z = z;
        }
        curved_trail_sample_count++;
    }
    return actor;
}

/* Moves a homing attack through launch, target hits, and fade-out, or follows its owner as an attached
   copy. */
void update_homing_effect_and_attached_copies(LinkedHomingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *visual) {
    SVECTOR emit_offset;
    s32 aim_angle;
    s32 step;
    s32 scale;
    s32 red;
    s32 heading;
    ObjectNodeHeader *owner_node;
    s32 height_value;
    u32 owner_ref;
    s32 history_index;
    s32 hit_height_gap;
    LinkedHomingEffectBody *owner_state;
    SpriteFrameState *actor_sprite;
    ObjectNodeHeader *hit_node;
    ObjectPosition *related_motion;
    ActorRecord *new_target;
    ActorRecord *target;
    ActorRecord *hit_actor;
    SpriteFrameState *state34_base;
    ObjectPosition *state34_move;
    ObjectPosition *state34_emit;

    image_tint_update_count++;
    for (history_index = 0; history_index >= 0; history_index--) {
        effect->history[history_index + 1] = effect->history[history_index];
    }
    owner_ref = effect->parent_link;
    effect->history[0].x = motion->x.w.i;
    effect->history[0].y = motion->y.w.i;
    effect->history[0].z = motion->z.w.i;
    if (owner_ref == 0) {
        switch (effect->phase) {
        case 0:
            resolve_record_orientation_or_fallback(actor_direction_sprites[VIEW_DIRECTION(dungeon_actor_ring_anchor->facing)], &reference_tile_object, &effect->target_position, 0);
            effect->target_position.vx += view_reference_entity.x.w.i - (rcos(dungeon_actor_ring_anchor->facing) >> 4)
                + (rcos(dungeon_actor_ring_anchor->facing - 0x400) >> 4);
            effect->target_position.vy += view_reference_entity.y.w.i - (rsin(dungeon_actor_ring_anchor->facing) >> 4)
                + (rsin(dungeon_actor_ring_anchor->facing - 0x400) >> 4);
            effect->target_position.vz += dungeon_actor_ring_anchor->ground_height - 0x50;
            effect->timer = 16;
            motion->velocity_z.v = ((effect->target_position.vz - motion->z.w.i) << 16) / effect->timer;
            effect->phase++;
        case 1:
            aim_angle = (s16)calculate_planar_heading(motion->x.w.i, motion->y.w.i,
                effect->target_position.vx, effect->target_position.vy);
            if (effect->heading & 0x800) {
                effect->heading |= 0xF800;
            } else {
                effect->heading &= 0x7FF;
            }
            aim_angle = (aim_angle & 0x800) ? aim_angle | ~0x7FF : aim_angle & 0x7FF;
            if (__builtin_abs((s16)effect->heading - aim_angle) > 0x800) {
                effect->heading = (aim_angle & ~0xFFF) | (effect->heading & 0xFFF);
            }
            heading = (s16)effect->heading;
            if (__builtin_abs(aim_angle - heading) > 0x80) {
                effect->heading = effect->turn_direction != 0 ? heading + 0x80 : heading - 0x80;
            } else {
                effect->heading = aim_angle;
            }
            motion->velocity_x.v = rcos((s16) effect->heading) << 8;
            motion->velocity_y.v = rsin((s16) effect->heading) << 8;
            effect->timer--;
            if (effect->timer <= 0) {
                motion->z.w.i = effect->target_position.vz;
                effect->timer = 0;
                motion->velocity_z.v = 0;
            }
            primary_actor_record->action_timer = 2;
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
            if (__builtin_abs(motion->x.w.i - effect->target_position.vx) >= 0x40) {
                break;
            }
            if (__builtin_abs(motion->y.w.i - effect->target_position.vy) >= 0x40) {
                break;
            }
            if (__builtin_abs(motion->z.w.i - (s16)effect->target_position.vz) >= 0x40) {
                break;
            }
            resolve_record_orientation_or_fallback(actor_direction_sprites[VIEW_DIRECTION(dungeon_actor_ring_anchor->facing)], &reference_tile_object, &effect->target_position, 0);
            effect->target_position.vx += view_reference_entity.x.w.i;
            effect->target_position.vy += view_reference_entity.y.w.i;
            effect->target_position.vz += dungeon_actor_ring_anchor->ground_height - 0x50;
            primary_actor_record->action_data.halves.high--;
            effect->phase++;
            break;
        case 2:
            aim_angle = (s16)calculate_planar_heading(motion->x.w.i, motion->y.w.i,
                effect->target_position.vx, effect->target_position.vy);
            if (effect->heading & 0x800) {
                effect->heading |= 0xF800;
            } else {
                effect->heading &= 0x7FF;
            }
            aim_angle = (aim_angle & 0x800) ? aim_angle | ~0x7FF : aim_angle & 0x7FF;
            if (__builtin_abs((s16)effect->heading - aim_angle) > 0x800) {
                effect->heading = (aim_angle & ~0xFFF) | (effect->heading & 0xFFF);
            }
            heading = (s16)effect->heading;
            if (__builtin_abs(aim_angle - heading) > 0x80) {
                effect->heading = effect->turn_direction != 0 ? heading + 0x80 : heading - 0x80;
            } else {
                effect->heading = aim_angle;
            }
            motion->velocity_x.v = rcos((s16) effect->heading) << 8;
            motion->velocity_y.v = rsin((s16) effect->heading) << 8;
            effect->timer--;
            if (effect->timer <= 0) {
                motion->z.w.i = effect->target_position.vz;
                effect->timer = 0;
                motion->velocity_z.v = 0;
            }
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
            primary_actor_record->action_timer = 2;
            if (__builtin_abs(motion->x.w.i - effect->target_position.vx) >= 0x20) {
                break;
            }
            if (__builtin_abs(motion->y.w.i - effect->target_position.vy) >= 0x20) {
                break;
            }
            effect->timer = 4;
            effect->phase++;
            primary_actor_record->action_timer = 0;
            effect->heading = dungeon_actor_ring_anchor->facing;
            curved_trail_sample_count = 0;
            effect->attack_direction = ((u16)dungeon_actor_ring_anchor->facing >> 9) & 7;
            break;
        case 3:
        case 4:
            state34_base = &reference_tile_object;
            if (resolve_record_orientation_or_fallback(state34_base->source, state34_base, &emit_offset, 0) != 0) {
                if (effect->phase == 3) {
                    state34_move = &view_reference_entity;
                    spawn_blinking_sprite_flash(state34_move->x.w.i + emit_offset.vx, state34_move->y.w.i + emit_offset.vy,
                        state34_move->z.w.i + emit_offset.vz);
                    effect->phase++;
                }
                state34_emit = &view_reference_entity;
                spawn_effect_actor_or_curved_trail((s16) (((u16)state34_emit->x.w.i) + (u16) emit_offset.vx),
                    (s16) (((u16)state34_emit->y.w.i) + (u16) emit_offset.vy),
                    (s16) (((u16)state34_emit->z.w.i) + (u16) emit_offset.vz),
                    dungeon_actor_ring_anchor->facing, 0);
            }
            motion->velocity_x.v = rcos((s16) effect->heading) << 8;
            motion->velocity_y.v = rsin((s16) effect->heading) << 8;
            motion->velocity_z.w.i = 0x16;
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
            if (motion->z.w.i > dungeon_actor_ring_anchor->ground_height) {
                motion->z.w.i =
                    dungeon_actor_ring_anchor->ground_height;
            }
            effect->timer--;
            if (effect->timer > 0) {
                break;
            }
            effect->previous_tile_x = effect->tile_x = reference_tile_object.tile_x;
            effect->previous_tile_y = effect->tile_y = reference_tile_object.tile_y;
            effect->phase = 5;
            effect->tiles_left = 3;
            effect->timer = 0;
            play_sound_if_enabled(0x300);
            break;
        case 5:
            motion->velocity_x.v = rcos((s16) effect->heading) << 8;
            motion->velocity_y.v = rsin((s16) effect->heading) << 8;
            motion->velocity_z.v = 0;
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
            effect->tile_x = motion->x.w.i / 64;
            effect->tile_y = motion->y.w.i / 64;
            if (effect->previous_tile_x == effect->tile_x && effect->previous_tile_y == effect->tile_y) {
                break;
            }
            hit_actor = primary_actor_record;
            for (hit_actor = NODE_BODY(hit_actor->next_actor_header); hit_actor != primary_actor_record;
                hit_actor = NODE_BODY(hit_actor->next_actor_header)) {
                actor_sprite = NODE_HEADER(hit_actor)->sprite;
                if ((actor_sprite->tile_x == effect->tile_x) &&
                    (actor_sprite->tile_y == effect->tile_y)) {
                    hit_height_gap = __builtin_abs(hit_actor->ground_height - motion->z.w.i);
                    hit_node = NODE_HEADER(hit_actor);
                    if ((hit_height_gap < 0x80) && !(hit_node->flags & NODE_EFFECT_STRUCK)) {
                        apply_attack_power_and_element_effects(hit_actor, 0xC, tint_transition_kind, 0xA, (s32) (s16) (effect->attack_direction << 9),
                            tint_transition_source, 2);
                        related_motion = NODE_HEADER(hit_actor)->position;
                        spawn_thirty_two_angled_particles(related_motion->x.w.i,
                            related_motion->y.w.i, related_motion->z.w.i,
                            (s16) effect->heading, (rand() & 3) | 4);
                        hit_node->flags |= NODE_EFFECT_STRUCK;
                    }
                }
            }
            effect->previous_tile_x = effect->tile_x;
            effect->previous_tile_y = effect->tile_y;
            effect->tiles_left--;
            if ((s16)effect->tiles_left > 0) {
                break;
            }
            effect->phase_counter = (rand() & 0x1F) + 0x10;
            effect->target = 0;
            effect->phase++;
            break;
        case 6:
            target = effect->target;
            if (target != 0) {
                related_motion = NODE_HEADER(target)->position;
                aim_angle = (s16)calculate_planar_heading(motion->x.w.i, motion->y.w.i,
                    related_motion->x.w.i, related_motion->y.w.i);
                if (effect->heading & 0x800) {
                    effect->heading |= 0xF800;
                } else {
                    effect->heading &= 0x7FF;
                }
                aim_angle = (aim_angle & 0x800) ? aim_angle | ~0x7FF : aim_angle & 0x7FF;
                if (__builtin_abs((s16)effect->heading - aim_angle) > 0x800) {
                    effect->heading = (aim_angle & ~0xFFF) | (effect->heading & 0xFFF);
                }
                effect->aim_timer--;
                if ((s16)effect->aim_timer <= 0) {
                    effect->aim_timer = 0x1E;
                    effect->heading = aim_angle;
                }
                heading = (s16)effect->heading;
                if (__builtin_abs(aim_angle - heading) > 0x80) {
                    effect->heading = effect->turn_direction != 0 ? heading + 0x80 : heading - 0x80;
                } else {
                    effect->heading = aim_angle;
                }
                if (effect->timer != 0) {
                    effect->timer--;
                    if (effect->timer == 0) {
                        motion->z.w.i = related_motion->z.w.i - 0x40;
                        motion->velocity_z.v = 0;
                        effect->phase_counter = 0;
                    }
                } else {
                    effect->phase_counter++;
                    motion->velocity_z.w.i = rsin((s16)effect->phase_counter << 7) >> 9;
                }
                if (__builtin_abs(motion->x.w.i - related_motion->x.w.i) < 0x20) {
                    if (__builtin_abs(motion->y.w.i - related_motion->y.w.i) < 0x20) {
                        hit_node = NODE_HEADER(effect->target);
                        apply_attack_power_and_element_effects(effect->target, 0xC, tint_transition_kind, 0xA, (s32) (s16) (effect->attack_direction << 9),
                            tint_transition_source, 2);
                        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                        spawn_thirty_two_angled_particles(related_motion->x.w.i, related_motion->y.w.i,
                            (s16) (u16)related_motion->z.w.i, (s16) effect->heading,
                            (rand() & 3) | 4);
                        hit_node->flags |= NODE_EFFECT_STRUCK;
                        effect->target = 0;
                        effect->phase_counter = (rand() & 0x1F) + 0x10;
                    }
                }
                motion->velocity_x.v = rcos((s16) effect->heading) << 8;
                motion->velocity_y.v = rsin((s16) effect->heading) << 8;

                if ((s16) effect->heading == aim_angle) {
                    motion->velocity_x.v += motion->velocity_x.v >> 1;
                    motion->velocity_y.v += motion->velocity_y.v >> 1;
                }
            } else {
                motion->velocity_z.v = 0;
                effect->phase_counter--;
                if ((s16)effect->phase_counter <= 0) {
                    new_target = find_eligible_nearby_entity(&reference_tile_object);
                    effect->target = new_target;
                    if (new_target == 0) {
                        effect->phase = 0x10;
                        effect->phase_counter = 8;
                    } else {
                        related_motion = NODE_HEADER(new_target)->position;
                        effect->timer = 0x10;
                        height_value = motion->z.w.i + 0x40;
                        motion->velocity_z.v = ((related_motion->z.w.i - height_value) << 16) / effect->timer;
                        effect->aim_timer = 0x3C;
                    }
                } else {
                    effect->heading += 0x80;
                }
                motion->velocity_x.v = rcos((s16) effect->heading) << 8;
                motion->velocity_y.v = rsin((s16) effect->heading) << 8;
            }
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
            break;
        case 16:
            motion->velocity_x.v -= motion->velocity_x.v >> 3;
            motion->velocity_y.v -= motion->velocity_y.v >> 3;
            if ((effect->fade_height - 0x10) < motion->z.w.i) {
                motion->z.w.i = effect->fade_height - 0x10;
            }
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
            visual->color.c.r -= visual->color.c.r / (s16)effect->phase_counter;
            visual->color.c.g -= visual->color.c.g / (s16)effect->phase_counter;
            visual->color.c.b -= visual->color.c.b / (s16)effect->phase_counter;
            effect->phase_counter--;
            if ((s16)effect->phase_counter > 0) {
                return;
            }
            tint_transition_image_pending = 0;
            do {
                NODE_MARK_REMOVE(effect);
                return;
            } while (0);
        }
        visual->angle_z = ((s16)calculate_planar_heading(0, 0, motion->velocity_x.w.i, motion->velocity_y.w.i) - 0x400);
        step = motion->velocity_z.w.i;
        scale = visual->scale_x;
        red = visual->color.c.r;
        aim_angle = step * 4;
        step = aim_angle + 0x400;
        visual->angle_x = step;
        step = (0x2000 - scale) >> 2;
        scale += step;
        red += 8;
        visual->color.c.r = red;
        visual->scale_x = scale;
        visual->offset_x = scale;
        visual->scale_y = scale;
        if ((u8)red > 0x80) {
            visual->color.word = 0x808080;
        } else {
            visual->color.c.g += 8;
            visual->color.c.b += 8;
        }
        set_camera_track_target(NODE_HEADER(effect), motion, 8, 0x300);
        step_and_clamp_entry_index(visual, &effect->frame_step, effect->min_frame, effect->max_frame);
        copy_anim_entry_and_widen_fields(&effect->frame, visual->frame_entry);
        if ((s8)visual->frame_index == effect->max_frame) {
            effect->frame_step = -1;
        } else if ((s8)visual->frame_index == effect->min_frame) {
            effect->frame_step = 1;
        }
        spawn_random_motion_particles(motion->x.w.i, motion->y.w.i,
            motion->z.w.i, (s16) effect->heading, homing_effect_frame_particle_counts[visual->frame_index]);
        effect->update_count++;
        return;
    }
    owner_node = (ObjectNodeHeader *)(unsigned long)(owner_ref | 0x80000000);
    if (owner_node->flags & NODE_REMOVE) {

        NODE_MARK_REMOVE(effect);
        return;
    }
    actor_sprite = owner_node->sprite;
    related_motion = owner_node->position;
    if (owner_ref & 0x80000000) {
        owner_state = NODE_BODY(owner_node);
        visual->angle_z = ((s16)calculate_planar_heading(motion->x.w.i,
            motion->y.w.i, related_motion->x.w.i,
            related_motion->y.w.i) - 0x400);
        aim_angle = (related_motion->z.w.i - motion->z.w.i) * 10;
        visual->angle_x = aim_angle + 0x400;
        visual->flags = actor_sprite->flags;
        motion->x.w.i = owner_state->history[1].x;
        motion->y.w.i = owner_state->history[1].y;
        motion->z.w.i = owner_state->history[1].z;
    } else {
        motion->x.w.i = related_motion->x.w.i;
        motion->y.w.i = related_motion->y.w.i;
        motion->z.w.i = related_motion->z.w.i;
        visual->angle_x = actor_sprite->angle_x;
        visual->angle_y = actor_sprite->angle_y;
        visual->angle_z = actor_sprite->angle_z;
        visual->flags = actor_sprite->flags;
    }
    visual->scale_x = actor_sprite->scale_x;
    visual->scale_y = actor_sprite->scale_y;
    visual->offset_x = actor_sprite->offset_x;
    visual->color.word = actor_sprite->color.word;
    if (linked_homing_part_animated_flags[effect->part_index] != 0) {
        set_animation_entry_address(visual, actor_sprite->frame_index);
        copy_anim_entry_and_widen_fields(&effect->frame, visual->frame_entry);
    }
    effect->update_count++;
}

/* Creates nine linked homing-effect parts with shared parent links, animation frames, and position
   histories. */
void *create_nine_linked_effects(s32 x, s32 y, s32 z, s32 angle)
{
    ObjectNodeHeader *objects[9];
    u16 spawn_x;
    u16 spawn_y;
    u16 spawn_z;
    s32 spawn_angle;
    ObjectPosition *target_pos;
    ObjectNodeHeader **object_base;
    ObjectNodeHeader **object_slot;
    ObjectPosition *pos;
    SpriteFrameState *part;
    LinkedHomingEffectBody *entity;
    LinkedHomingEffectBody *prev_entity;
    s32 object_index;
    s32 history_index;
    s32 target_angle;
    s32 normalized_target;
    s32 signed_target;
    s32 angle_bits;
    s32 angle_delta;
    ObjectNodeHeader *prev_object;

    spawn_angle = angle;
    prev_entity = 0;
    spawn_x = x;
    spawn_y = y;
    spawn_z = z;
    if (has_enough_available_nodes(9) == 0) {
        return prev_entity;
    }

    object_index = 0;
    object_base = &objects[object_index];
    target_pos = &view_reference_entity;
    object_slot = object_base;
    do {
        if (object_index != 0) {
            prev_object = object_slot[-1];
        } else {
            prev_object = &scene_object_list_anchor;
        }
        *object_slot = allocate_list_node(2, &prev_object->next);
        (*object_slot)->update_callback = update_homing_effect_and_attached_copies;
        register_node(*object_slot, draw_linked_model_chain);

        pos = (*object_slot)->position;
        pos->x.w.i = spawn_x;
        pos->y.w.i = spawn_y;
        pos->z.w.i = spawn_z;

        part = (*object_slot)->sprite;
        part->angle_x = 0x400;
        part->angle_z = spawn_angle - 0x400;
        part->source = &linked_homing_part_animation_slots[object_index];
        part->tpage_abr = 0x60;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        entity = NODE_BODY(*object_slot);
        if (object_index != 0) {
            if (linked_homing_part_parent_indices[object_index] != 0) {
                entity->parent_link = (unsigned long)object_base[linked_homing_part_parent_indices[object_index] - 1] & 0x7FFFFFFF;
            } else {
                entity->parent_link = (unsigned long)object_slot[-1];
            }
        }

        entity->timer = 0x10;
        entity->heading = spawn_angle + 0x400;
        entity->attack_direction = ((u32)spawn_angle >> 9) & 7;
        entity->min_frame = 0;
        entity->max_frame = linked_homing_part_animated_flags[object_index] != 0 ? 0xF : 0;
        entity->frame_step = 1;
        entity->part_index = object_index;

        if (prev_entity != 0) {
            prev_entity->next_part = *object_slot;
        }

        target_angle = calculate_planar_heading(pos->x.w.i, pos->y.w.i,
                              target_pos->x.w.i,
                              target_pos->y.w.i);

        angle_bits = (u16)entity->heading;
        entity->heading = (angle_bits & 0x800)
            ? (angle_bits | 0xF800)
        : (angle_bits & 0x7FF);

        normalized_target = target_angle & 0x800;
        if (normalized_target != 0) {
            normalized_target = target_angle | 0xF800;
        } else {
            normalized_target = target_angle & 0x7FF;
        }
        target_angle = normalized_target;

        angle_bits = (s32)((u32)target_angle << 16);
        signed_target = angle_bits >> 16;
        angle_delta = (s16)entity->heading;
        angle_delta -= signed_target;
        angle_bits = (u16)entity->heading;
        if (angle_delta < 0) {
            angle_delta = -angle_delta;
        }
        if (angle_delta >= 0x801) {
            entity->heading = (target_angle & -0x1000) |
                            (angle_bits & 0xFFF);
        }

        entity->turn_direction = (s16)entity->heading < signed_target;

        for (history_index = 7; history_index >= 0; history_index--) {
            entity->history[history_index].x = pos->x.w.i;
            entity->history[history_index].y = pos->y.w.i;
            entity->history[history_index].z = pos->z.w.i;
        }

        select_sprite_entry_and_clear_flags(part, 0);
        copy_anim_entry_and_widen_fields(&entity->frame, part->frame_entry);
        prev_entity = entity;
        object_slot++;
        object_index++;
    } while (object_index < 9);

    return objects[0];
}

/*
 * Copies the leading words, then widens the source halfword and three following bytes into the
 * destination fields.
 */
void copy_anim_entry_and_widen_fields(AnimFrame *dst, AnimEntry *src)
{
    s32 halfword;

    dst->words = src->words;
    halfword = src->m22;
    dst->m22 = halfword;
    dst->tx = src->tx;
    dst->ty = src->ty;
    dst->tz = src->tz;
}

/* Resets the entry substate, clears flags 0x6000, and selects the indexed 0x16-byte animation entry. */
void select_sprite_entry_and_clear_flags(SpriteFrameState *sprite, s16 entry_index) {
    LauncherAnimationSlot *slot;
    AnimEntry *entries;

    sprite->frame_index = entry_index;
    sprite->frame_ticks = 0;
    slot = sprite->source;
    entries = slot->entries;
    sprite->flags &= ~SPRITE_ANIM_DONE;
    sprite->frame_entry = &entries[entry_index];
}

/* Points to the current 22-byte entry, steps its index, and clamps the new index while recording
   whether it hit a limit. */
void step_and_clamp_entry_index(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index) {
    s16 step;
    s8 index;
    s32 initial_index = sprite->frame_index;
    LauncherAnimationSlot *slot = sprite->source;

    sprite->frame_entry = &slot->entries[initial_index];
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

/* Sets the current animation-entry address using the owner table base and a 0x16-byte stride. */
void set_animation_entry_address(SpriteFrameState *sprite, s16 entry_index) {
    LauncherAnimationSlot *slot = sprite->source;
    sprite->frame_entry = &slot->entries[entry_index];
}

/* Clears flag 0x2000 in every object header in the circular actor list except the primary actor's header. */
void clear_nonplayer_actor_node_flag(PlayerRecord *unused_actor)
{
    ActorRecord *link;
    ObjectNodeHeader *object;
    ActorRecord *head;
    s32 link_value;
    s32 next;

    link = primary_actor_record;
    next = (s32)link->next_actor_header;
    link_value = (u32)link;
    next += 0x20;
    link = next;
    if (link == (void *)(u32)link_value) {
        return;
    }
    head = (void *)(u32)link_value;
    do {
        object = NODE_HEADER(link);
        next = object->flags;
        next &= 0xDFFF;
        object->flags = next;
        link_value = (s32)link->next_actor_header;
        link = (void *)(link_value + 0x20);
    } while (link != head);
}

/* Finds an eligible linked actor by matching its owner's +0x26 to the source, or by a four-tile
   distance limit. */
ActorRecord *find_eligible_nearby_entity(SpriteFrameState *source_sprite)
{
    ActorRecord *node;
    s16 owner_limit;
    s32 initial_limit;
    ObjectNodeHeader *next_link;
    s8 entity_floor;
    SpriteFrameState *owner;

    node = primary_actor_record;
    initial_limit = 0x100;
    if (source_sprite->room_index < 0) {
        initial_limit = 4;
    }
    next_link = node->next_actor_header;
    node = NODE_BODY(next_link);
    if (node != primary_actor_record) {
        do {
            ObjectNodeHeader *entry_link;
            if ((check_entity_interaction_compatibility(primary_actor_record, node) != 0) &&
                (check_entity_eligibility(node) != 0) &&
                !(NODE_HEADER(node)->flags & NODE_EFFECT_STRUCK)) {
                entity_floor = source_sprite->room_index;
                owner = NODE_HEADER(node)->sprite;
                if (entity_floor >= 0) {
                    if (entity_floor == owner->room_index) {
                        return node;
                    }
                } else {
                    owner_limit = initial_limit;
                    if (get_tile_chebyshev_distance(owner, source_sprite) < owner_limit) {
                        return node;
                    }
                }
            }
            entry_link = node->next_actor_header;
            node = NODE_BODY(entry_link);
        } while (node != primary_actor_record);
    }
    return 0;
}

/* Eases the camera toward its tracked object, blends the vertical view offset, and damps horizontal
   view offsets. */
void ease_launcher_camera(TrackedCameraWork *tracker) {
    s16 blend_ticks;
    ObjectPosition *target;
    GameView *state;

    blend_ticks = tracker->transition_frames_left;
    state = &g_game_work.view;
    if (blend_ticks > 0) {
        state->view_offset.parts.view_offset_z = (u16) ((u16)state->view_offset.parts.view_offset_z) + ((s32) (tracker->target_view_offset_z
            - state->view_offset.parts.view_offset_z) / blend_ticks);
    }
    tracker->transition_frames_left--;
    if ((s16)tracker->transition_frames_left < -0x80) {
        tracker->transition_frames_left = -0x80;
    }
    if (camera_transition_timer != 0) {
        camera_transition_timer--;
    }
    tracker->target_x = tracker->target->x.w.i;
    target = tracker->target;
    tracker->target_y = target->y.w.i;
    tracker->target_z = target->z.w.i;
    state->camera_position.camera_position_x = (u16) ((u16)state->camera_position.camera_position_x) + ((s32) (tracker->target_x - state->camera_position.camera_position_x) >> 2);
    state->camera_position.camera_position_y = (u16) ((u16)state->camera_position.camera_position_y) + ((s32) (tracker->target_y - state->camera_position.camera_position_y) >> 2);
    if (launcher_camera_z_ease_pending_flag[0] != 0) {
        state->camera_position.camera_position_z = (u16) ((u16)state->camera_position.camera_position_z) + ((s32) (tracker->target_z - state->camera_position.camera_position_z)
            >> 2);
    }
    launcher_camera_z_ease_pending_flag[0] = state->camera_position.camera_position_z != tracker->target_z;
    state->view_offset.parts.view_offset_x = ((s16)((u16)state->view_offset.parts.view_offset_x) >> 2);
    state->view_offset.parts.view_offset_y = ((s16)((u16)state->view_offset.parts.view_offset_y) >> 2);
}

/* Sets camera tracking mode 13, its target and timing, installs the tracking callback, and returns change flags. */
s32 set_camera_track_target(ObjectNodeHeader *unused, ObjectPosition *target_position, s32 transition_frames_left, s16 secondary_value) {
    GameView *state = &g_game_work.view;
    TrackedCameraWork *substate = (TrackedCameraWork *)&state->slot[0].unk_04;
    void *next_field = &substate->target_x;
    s16 saved_value;
    ObjectPosition *previous_key;
    s32 change_flags;

    previous_key = substate->target;
    substate->target = target_position;
    substate->unk_28 = 0;
    substate->payload_start = next_field;
    saved_value = transition_frames_left;
    change_flags = previous_key != target_position;
    if (substate->mode != 9) {
        change_flags |= 2;
    }
    substate->mode = 0xD;
    substate->unk_18 = 0;
    substate->target_view_offset_z = secondary_value;
    state->slot[0].callback = ease_launcher_camera;
    if (change_flags & 1) {
        camera_transition_timer = saved_value;
    }
    substate->transition_frames_left = transition_frames_left;
    return change_flags;
}
