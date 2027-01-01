#include "common.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_effect_status.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/vec3s.h"
#include "shared/vector.h"
#include "engine/graphics.h"
#include "engine/node/allocation.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"
#include "dungeon/effect/mesh_callbacks_api.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/linked_object_chain.h"
#include "dungeon/effect/sprite_effect_count_data.h"
#include "dungeon/item/position.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/spell/heat_wave.h"
#include "dungeon/system.h"
#include "slus.h"

/* The spell Fire Shoot: the view turns red, an ellipse opens on the screen and linked chains of fire fly out of it
 * to the target. The other routines are the ellipse, the chains and their segments, the rings and the sparks. */

#define RING_SAMPLE_LOW_MASK 0x7FF

#define RING_SPARK_COUNT 0x20

/* The fire chain passes a packed sprite color to spawn_paired_random_effects. */
#define LINKED_CHAIN_SPARK_RED 0xF0 /* Use red sparks both in flight and during the final fade */

#define LINKED_CHAIN_NODE_COUNT 18

/* spell.phase of the spell with the screen ellipse. */
enum ScreenTransitionPhase {
    SCREEN_TRANSITION_BEGIN = 0, /* load the image */
    SCREEN_TRANSITION_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the ellipse and start to darken green and blue */
    SCREEN_TRANSITION_WAIT_ELLIPSE = 2, /* wait for the ellipse to enter SEGMENT_FLASH_BRIGHTEN */
    SCREEN_TRANSITION_PLAY_CUE = 3, /* wait 14 ticks, then play the CD cue or resume the paused stream */
    SCREEN_TRANSITION_WAIT_CHAIN = 4, /* wait until the linked effects end */
    SCREEN_TRANSITION_RESTORE = 5, /* bring the green and blue of the view back */
    SCREEN_TRANSITION_FINISH = 6, /* wait until no part was updated, then remove */
};

/* Values of FollowingColorBlendEffectBody.stage. */
enum RingStage {
    RING_EASE_IN = 0, /* The ring sprite eases to full height and brightness at its target position */
    RING_SPAWN = 1, /* Let the first member retry creating the chain and spawn the screen copy ring before fading */
    RING_FADE = 2, /* The sprite dims to black over 16 ticks and disappears */
};

static ScreenTransitionEffectBody *create_screen_ellipse_effect(ObjectPosition *origin, ActorRecord *caster);

static ObjectNodeHeader *create_linked_effect_segments(ObjectPosition *position);

static ObjectNodeHeader *create_ring_object_group(s16 center_x, s16 center_y, s16 center_z, s16 radius_scale);

static void *spawn_screen_copy_ring(s16 x, s16 y, s16 z);

static void *create_linked_object_chain(s16 x, s16 y, s16 z, s16 angle);

static void build_sprite_frame_matrix(MATRIX *dest, LinkedSpriteFrame *frame);

static void step_entry_index_within_bounds(SpriteFrameState *sprite, s16 *step, s32 lower, s32 upper);

static void set_sprite_animation_entry(SpriteFrameState *sprite, s16 entry_index);

/* The entry pointer, the first word of the bank. */
void (*const fire_shoot_entry)(ScreenTransitionSpellBody *, ObjectPosition *,
                               SpriteFrameState *) = update_fire_shoot_spell;

/* Builds a transform with a fixed-point offset and passes it to the output helper.
 * BUG: the offset is shifted up by 12 bits, but the rotation reads Z from the lower half of the word, where the 0xA0
 * of the only caller leaves nothing. So the first light of Fire Shoot stands still for 16 updates where it should fly
 * outward and turn. */
static void build_offset_transform(SVECTOR *angles, s32 offset, VECTOR *output) {
    MATRIX transform;
    s32 local_offset[2]; /* Packed SVECTOR, XY in the first word and Z in the second. */

    transform.t[0] = transform.t[1] = transform.t[2] = 0;
    local_offset[0] = 0;
    local_offset[1] = offset << 12;
    RotMatrix(angles, &transform);
    transform_vector_with_saved_matrix(&transform, local_offset, output);
}

/* Dim green and blue as Fire Shoot's ellipse appears, play the cue and restore the view after the linked attack.
 * Finish when the parts stop updating. */
void update_fire_shoot_spell(ScreenTransitionSpellBody *body, ObjectPosition *unused_position,
                             SpriteFrameState *unused_sprite) {
    GameWork *screen = &g_game_work;
    GpuRectBuffer upload_rect;
    s32 phase;
    s32 fade_duration;
    ActorRecord *parent;
    PlayerRecord *primary_actor;
    ScreenTransitionEffectBody *child;
    s16 previous_state;
    switch (body->spell.phase) {
    case SCREEN_TRANSITION_BEGIN:

        /* Packed VRAM rectangle at (928, 256), 32 by 64. */
        upload_rect.words[0] = RECT_WORD(928, 256);
        upload_rect.words[1] = RECT_WORD(32, 64);
        decode_and_upload_image(screen_transition_compressed_image, &upload_rect.rect);
        upload_vram_row_and_cache(screen_transition_pixels, CLUT_ID(0, 491), 1, PALETTES_NOT_KEPT);
        linked_effect_chain_updated[0] = LINKED_CHAIN_PENDING;
        linked_effect_chain_attack_option = body->spell.variant;
        linked_effect_chain_caster[0] = body->spell.caster;

        primary_actor = (PlayerRecord *)primary_actor_record;
        primary_actor->trail_sprite_source = screen_effect_sprite_entries;
        primary_actor->actor.action_timer = 20;
        primary_actor->actor.tail.player.attack_spell_id = body->spell.spell_id;
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;

        body->spell.phase++;
    /* fallthrough */
    case SCREEN_TRANSITION_WAIT_RELEASE:
        if ((*body->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }

        parent = body->spell.caster;
        child = create_screen_ellipse_effect(NODE_HEADER(parent)->position, parent);
        body->child = child;
        if (child == NULL) {
            break;
        }

        fade_duration = 32;
        previous_state = body->spell.phase;
        phase = -1;
        body->tint_restore_ticks = fade_duration;
        body->tint_dimming = phase;
        body->tint_dim_ticks = fade_duration;
        body->spell.phase = previous_state + 1;
        break;

    case SCREEN_TRANSITION_WAIT_ELLIPSE:
        if (body->child->phase != SEGMENT_FLASH_BRIGHTEN) {
            break;
        }
        body->audio_cue_countdown = 24;
        body->spell.phase++;
    /* fallthrough */
    case SCREEN_TRANSITION_PLAY_CUE:
        body->audio_cue_countdown--;
        if (body->audio_cue_countdown >= 11) {
            break;
        }
        primary_actor_record->action_data.halves.high--;
        play_sound_if_enabled(read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED
                                  ? AUDIO_PLAY_CD_CUE
                                  : AUDIO_RESUME_CD);
        body->spell.phase++;
        break;

    case SCREEN_TRANSITION_WAIT_CHAIN:
        if (linked_effect_chain_updated[0] != LINKED_CHAIN_FINISHED) {
            break;
        }
        body->tint_restore_ticks = 32;
        body->tint_dimming = 0;
        body->spell.phase++;
        break;

    case SCREEN_TRANSITION_RESTORE:
        screen->view.tint.c.g += (COLOR_NEUTRAL_LEVEL - screen->view.tint.c.g) / body->tint_restore_ticks;
        screen->view.tint.c.b += (COLOR_NEUTRAL_LEVEL - screen->view.tint.c.b) / body->tint_restore_ticks;
        body->tint_restore_ticks--;
        if (body->tint_restore_ticks > 0) {
            break;
        }
        screen->view.tint.c.g = COLOR_NEUTRAL_LEVEL;
        screen->view.tint.c.b = COLOR_NEUTRAL_LEVEL;
        body->spell.phase++;
        break;

    case SCREEN_TRANSITION_FINISH:
        if (sprite_effect_update_count != 0) {
            break;
        } else {
            g_dungeon_status.active_actor = NULL;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        NODE_MARK_REMOVE(body);
        break;

    default:
        break;
    }

    if (body->tint_dimming < 0) {
        screen->view.tint.c.g += (0x20 - screen->view.tint.c.g) / body->tint_dim_ticks;
        screen->view.tint.c.b += (0x20 - screen->view.tint.c.b) / body->tint_dim_ticks;
        body->tint_dim_ticks--;
        if (body->tint_dim_ticks <= 0) {
            body->tint_dimming = 0;
        }
    }
    sprite_effect_update_count = 0;
}

/* Updates the effect's position, then brightens and fades its color. */
static void update_linked_segment_flash(ScreenTransitionEffectBody *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s16 phase;
    u16 phase_value;
    ObjectPosition *base_position;
    SpriteFrameState *source;

    sprite_effect_update_count++;
    phase = effect->phase;
    phase_value = effect->phase;

    if (phase == SEGMENT_FLASH_ATTACH) {
        source = effect->owner->sprite;
        if (effect->offset_ready == 0) {
            if (get_sprite_attachment_offset(source->source, source,
                                             &effect->attachment_offset, 0) != NULL) {
                effect->offset_ready = 1;
            } else if (source->flags & SPRITE_OFFSCREEN) {
                effect->offset_ready = 1;
                effect->attachment_offset.vz = -64;
            }
            if (effect->offset_ready == 0) {
                return;
            }
        }

        base_position = effect->owner->position;
        position->x.w.i =
            base_position->x.w.i + effect->attachment_offset.vx;
        position->y.w.i =
            base_position->y.w.i + effect->attachment_offset.vy;
        position->z.w.i =
            base_position->z.w.i + effect->attachment_offset.vz;
        if (create_linked_effect_segments(position) != NULL) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase++;
            return;
        }
    } else if (phase == SEGMENT_FLASH_BRIGHTEN) {
        if ((u8)sprite->color.word < 0xC0) {
            sprite->color.word += 0x202020;
            return;
        }
        effect->phase = phase_value + 1;
        return;
    } else if (phase == SEGMENT_FLASH_DIM) {
        sprite->color.word += 0xFFFBFBFC;
        if ((u8)sprite->color.word == 0) {
            NODE_MARK_REMOVE(effect);
        }
    }
}

/* Draws the ellipse texture and creates its sprite at the origin, linked to the caster. Returns the effect's body, or
 * NULL. */
static ScreenTransitionEffectBody *create_screen_ellipse_effect(ObjectPosition *origin, ActorRecord *caster) {
    GpuRectBuffer rect;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ScreenTransitionEffectBody *body;
    ScreenTransitionEffectBody *result;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        rect.words[0] = RECT_WORD(832, 256);
        rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&shared_effect_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);

        position = object->position;
        object->update_callback = update_linked_segment_flash;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        position->z.w.i = origin->z.w.i;

        sprite = object->sprite;
        sprite->source = screen_ellipse_effect_sprite_commands;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
        body = NODE_BODY(object);
        body->owner = NODE_HEADER(caster);
    }

    result = NULL;
    if (object != NULL) {
        result = NODE_BODY(object);
    }
    return result;
}

/* Compute direction angles between two points, with the third angle set to zero. */
static void compute_direction_angles_between_points(s16 start_x, s16 start_y, s16 start_z, s16 end_x, s16 end_y,
                                                    s16 end_z, s16 *angles) {
    IntVector3 delta;
    s32 divisor;

    delta.x = end_x - start_x;
    delta.y = end_y - start_y;
    delta.z = end_z - start_z;

    divisor = delta.z;
    if (divisor == 0) {
        divisor = 1;
    }
    angles[0] = -ratan2(delta.y, divisor);

    divisor = SquareRoot0(delta.y * delta.y + delta.z * delta.z);
    if (divisor == 0) {
        divisor = 1;
    }
    angles[1] = ratan2(delta.x, divisor);
    angles[2] = 0;
}

static __inline__ u16 segment_angle_bits(u16 raw_angle) {
    return (raw_angle & ANGLE_HALF_TURN) ? (raw_angle | 0xF800) : (raw_angle & ANGLE_HALF_TURN_MASK);
}

/* Across the half-turn boundary keep the current angle's upper four bits. */
static __inline__ s16 match_segment_turn(s16 current, s16 goal) {
    return (current & 0xF000) | (goal & ANGLE_MASK);
}

/* The drawer uses the velocity fields as the other end of the segment. */
static __inline__ void follow_segment_tip(FollowingColorEffect *state, ObjectPosition *pos) {
    if (state->frame & 1) {
        pos->velocity_x.v += (pos->x.v - pos->velocity_x.v) >> 2;
        pos->velocity_y.v += (pos->y.v - pos->velocity_y.v) >> 2;
        pos->velocity_z.v += (pos->z.v - pos->velocity_z.v) >> 2;
    }
}

/* Lead the head of the trail back to the player, start the rings below it and fade each following segment in turn. */
static void update_following_color_blend_effect(FollowingColorEffect *body, ObjectPosition *position,
                                                SpriteFrameState *sprite) {
    SVECTOR offset;
    VECTOR delta;
    Vec3s angles_or_target;
    s32 iter;
    u16 fade;
    s16 phase;
    ObjectNodeHeader *node;
    ObjectPosition *target;
    SpriteFrameState *node_sprite;

    sprite_effect_update_count++;
    body->frame++;
    phase = body->phase;

    switch (phase) {
    case SEGMENT_REGISTER:
        register_node(NODE_HEADER(body), draw_linked_segment_aligned_quads);
        body->phase++;
    /* fallthrough */
    case SEGMENT_MOVE:
        node = body->node;
        if (node == NULL) {
            s16 chase_phase = body->chase_phase;

            if (chase_phase == TRAIL_STEER) {
                s32 gap;
                s16 goal_x, goal_y, current_z;

                compute_direction_angles_between_points(
                    position->x.w.i,
                    position->y.w.i,
                    position->z.w.i,
                    body->target_x,
                    body->target_y,
                    body->target_z,
                    &angles_or_target.x);

                body->rotation.vx = segment_angle_bits(body->rotation.vx);
                body->rotation.vy = segment_angle_bits(body->rotation.vy);
                body->rotation.vz = segment_angle_bits(body->rotation.vz);
                angles_or_target.x = segment_angle_bits(angles_or_target.x);
                angles_or_target.y = segment_angle_bits(angles_or_target.y);
                angles_or_target.z = segment_angle_bits(angles_or_target.z);

                gap = abs(angles_or_target.x - body->rotation.vx);
                goal_x = angles_or_target.x;
                if (gap > ANGLE_HALF_TURN) {
                    angles_or_target.x = match_segment_turn(body->rotation.vx, goal_x);
                }
                gap = abs(angles_or_target.y - body->rotation.vy);
                goal_y = angles_or_target.y;
                if (gap > ANGLE_HALF_TURN) {
                    angles_or_target.y = match_segment_turn(body->rotation.vy, goal_y);
                }
                gap = abs(angles_or_target.z - body->rotation.vz);
                current_z = body->rotation.vz;
                if (gap > ANGLE_HALF_TURN) {
                    angles_or_target.z = match_segment_turn(current_z, angles_or_target.z);
                }

                body->rotation.vx += (angles_or_target.x - body->rotation.vx) >> 2;
                body->rotation.vy += (angles_or_target.y - body->rotation.vy) >> 2;
                body->rotation.vz += (angles_or_target.z - body->rotation.vz) >> 2;

                build_offset_transform(&body->rotation, body->speed, &delta);
                position->x.v += delta.vx;
                position->y.v += delta.vy;
                position->z.v += delta.vz;

                body->speed = TRAIL_SPEED;
                body->steps--;
                if (body->steps <= 0) {
                    ObjectPosition *base = &view_reference_entity;
                    angles_or_target.x = base->x.w.i;
                    angles_or_target.y = base->y.w.i;
                    angles_or_target.z = dungeon_player_actor->actor.creature.ground_height - TRAIL_TARGET_HEIGHT;
                    get_sprite_attachment_offset(
                        actor_direction_sprites[VIEW_DIRECTION(dungeon_player_actor->actor.creature.facing)],
                        &reference_tile_object,
                        &offset,
                        0);
                    angles_or_target.x += offset.vx;
                    body->target_x = angles_or_target.x;
                    angles_or_target.y += offset.vy;
                    body->target_y = angles_or_target.y;
                    angles_or_target.z += offset.vz;
                    body->target_z = angles_or_target.z;
                    body->chase_phase = TRAIL_RETURN;
                    body->steps = TRAIL_RETURN_STEPS;
                }
                if (sprite->color.c.r < COLOR_NEUTRAL_LEVEL) {
                    sprite->color.word += TRAIL_RGB_STEP;
                }
            } else if (chase_phase == TRAIL_RETURN) {
                if (body->steps > 0) {
                    position->x.w.i += (body->target_x - position->x.w.i) / body->steps;
                    position->y.w.i += (body->target_y - position->y.w.i) / body->steps;
                    position->z.w.i += (body->target_z - position->z.w.i) / body->steps;
                }
                body->steps--;
                if (body->steps <= 0) {
                    body->steps = 0;
                    position->x.w.i = body->target_x;
                    position->y.w.i = body->target_y;
                    position->z.w.i = body->target_z;
                    if (create_ring_object_group(
                            body->target_x,
                            body->target_y,
                            body->target_z + TRAIL_RING_DROP,
                            0)) {
                        for (iter = 3; iter >= 2; iter--) {
                            create_ring_object_group(
                                body->target_x,
                                body->target_y,
                                body->target_z + TRAIL_RING_DROP,
                                iter);
                        }
                        body->steps = TRAIL_HEAD_FADE_STEPS;
                        body->phase++;
                    }
                }
            }
            follow_segment_tip(body, position);
            return;
        }
        if (node->flags & NODE_REMOVE) {
            body->steps = TRAIL_LINK_FADE_STEPS;
            body->phase++;
        }
        node = body->node;
        target = node->position;
        position->x.v += (target->x.v - position->x.v) >> 2;
        position->y.v += (target->y.v - position->y.v) >> 2;
        position->z.v += (target->z.v - position->z.v) >> 2;

        follow_segment_tip(body, position);

        node = body->node;
        node_sprite = node->sprite;
        if (node_sprite->color.c.r < sprite->color.c.r) {
            sprite->color.c.r = node_sprite->color.c.r;
        }
        if (node_sprite->color.c.g < sprite->color.c.g) {
            sprite->color.c.g = node_sprite->color.c.g;
        }
        if (node_sprite->color.c.b < sprite->color.c.b) {
            sprite->color.c.b = node_sprite->color.c.b;
        }
        if (sprite->color.c.r < COLOR_NEUTRAL_LEVEL - (body->brightness_bias * TRAIL_LIGHT_STEP)) {
            sprite->color.word += TRAIL_RGB_STEP;
        }
        return;
    case SEGMENT_FADE:
        follow_segment_tip(body, position);
        fade = sprite->color.c.r;
        fade -= fade / body->steps;
        sprite->color.c.r = fade;
        sprite->color.c.g = fade;
        sprite->color.c.b = fade;
        body->steps--;
        if (body->steps <= 0) {
            NODE_MARK_REMOVE(body);
        }
    }
}

/* Creates up to sixteen linked effect segments at the given position. */
static ObjectNodeHeader *create_linked_effect_segments(ObjectPosition *position) {
    GpuRectBuffer setup_params;
    s32 segment_index;
    s32 alloc_flags;
    s16 angle;
    u16 x;
    u16 y;
    u16 z;
    ObjectNodeHeader **list_head;
    ObjectPosition *coords;
    FollowingColorEffect *segment_state;
    ObjectNodeHeader *segment;
    SpriteFrameState *render_state;
    ObjectNodeHeader *previous_segment;

    previous_segment = NULL;
    angle = compute_planar_heading(view_reference_entity.x.w.i, view_reference_entity.y.w.i, position->x.w.i,
                                   position->y.w.i);
    for (segment_index = 0; segment_index < 0x10; segment_index++) {
        alloc_flags = NODE_WITH_SPRITE;
        if (segment_index != 0) {
            alloc_flags = NODE_WITH_SPRITE | NODE_EVICTABLE;
        }
        list_head = previous_segment ? &previous_segment->next : &scene_object_list_anchor.next;
        segment = alloc_list_node(alloc_flags, list_head);
        segment_state = NODE_BODY(segment);
        if (segment != NULL) {
            coords = segment->position;
            segment->update_callback = update_following_color_blend_effect;
            x = position->x.w.i;
            coords->x.w.i = x;
            coords->velocity_x.w.i = x;
            y = position->y.w.i;
            coords->y.w.i = y;
            coords->velocity_y.w.i = y;
            z = position->z.w.i;
            coords->z.w.i = z;
            coords->velocity_z.w.i = z;
            render_state = segment->sprite;
            render_state->source = &linked_effect_segment_sprite_commands;
            render_state->scale_x = render_state->scale_y = ONE / 2;
            segment_state->steps = 0x10;
            if (segment_index == 0) {
                segment_state->target_x = coords->x.w.i + (rcos(angle) >> 5);
                segment_state->target_y = coords->y.w.i + (rsin(angle) >> 5);
                segment_state->target_z = coords->z.w.i - 64;
                compute_direction_angles_between_points(coords->x.w.i, coords->y.w.i, coords->z.w.i,
                                                        segment_state->target_x, segment_state->target_y,
                                                        segment_state->target_z, &segment_state->rotation.vx);
                setup_params.words[0] = RECT_WORD(832, 288);
                setup_params.words[1] = RECT_WORD(32, 32);
                draw_textured_ellipse(&shared_effect_ellipse_parameters, &setup_params, ELLIPSE_CLEAR_RECT,
                                      ELLIPSE_OPAQUE);
            }
            segment_state->node = previous_segment;
            previous_segment = segment;
            segment_state->brightness_bias = segment_index;
        } else {
            return previous_segment;
        }
    }
    return segment;
}

/* Eases a sprite into place and brightness, then fades and removes it. With radius_scale 0, the ring's first sprite
 * also starts a linked chain and ring sparks. */
static void update_ring_effect(FollowingColorBlendEffectBody *body, ObjectPosition *position,
                               SpriteFrameState *sprite) {
    s16 radius_scale;
    s32 brightness_gap;
    s16 stateId;
    u16 scale_y;
    s32 fade_in_brightness;
    s32 next_brightness;
    u8 next_tex_v;
    u8 brightness;

    sprite_effect_update_count++;
    stateId = body->stage;
    switch (stateId) {
    case RING_EASE_IN:
        scale_y = sprite->scale_y;
        fade_in_brightness = sprite->color.c.r;
        sprite->scale_y = scale_y + ((ONE - scale_y) / body->stage_ticks);
        brightness_gap = COLOR_NEUTRAL_LEVEL - fade_in_brightness;
        radius_scale = body->radius_scale;
        next_brightness = fade_in_brightness + ((brightness_gap - radius_scale) / body->stage_ticks);
        sprite->color.c.r = next_brightness;
        sprite->color.c.g = next_brightness;
        sprite->color.c.b = next_brightness;
        position->x.w.i += (body->target_x - position->x.w.i) / body->stage_ticks;
        position->y.w.i += (body->target_y - position->y.w.i) / body->stage_ticks;
        position->z.w.i += (body->target_z - position->z.w.i) / body->stage_ticks;
        body->stage_ticks--;
        if (body->stage_ticks <= 0) {
            body->stage_ticks = 16;
            sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL;
            if (body->radius_scale != 0) {
                body->stage = RING_FADE;
            } else {
                body->stage++;
            }
        }
        break;
    case RING_SPAWN:
        if (body->ring_index == 0) {
            if (create_linked_object_chain(body->spawn_x, body->spawn_y,
                                           body->spawn_z, dungeon_player_actor->actor.creature.facing) == NULL) {
                break;
            }
            spawn_screen_copy_ring(body->spawn_x, body->spawn_y,
                                   body->spawn_z);
        }
        body->stage_ticks = 16;
        body->stage++;
        break;
    case RING_FADE:
        brightness = sprite->color.c.r;
        brightness -= brightness / body->stage_ticks;
        sprite->color.c.r = brightness;
        sprite->color.c.g = brightness;
        sprite->color.c.b = brightness;
        body->stage_ticks--;
        if (body->stage_ticks <= 0) {
            NODE_MARK_REMOVE(body);
        }
        break;
    }

    if (body->ring_index != 0) {
        return;
    }
    if (body->radius_scale != 0) {
        return;
    }
    next_tex_v = ring_sprite_command[9] + 1;
    ring_sprite_command[9] = next_tex_v;
    if (next_tex_v >= 32) {
        ring_sprite_command[9] = 0;
    }
}

/* Create sixteen objects in a ring around the given center with a scaled radius. */
static ObjectNodeHeader *create_ring_object_group(s16 center_x, s16 center_y, s16 center_z, s16 radius_scale) {
    s32 object_flags;
    s16 pos_y;
    s16 pos_x;
    s32 ring_index;
    s32 y_scale_product;
    s16 y_component;
    s32 x_component;
    s32 x_offset;
    s32 angle;
    s32 neg_y_fixed;
    s32 x_fixed;
    FollowingColorBlendEffectBody *body;
    ObjectPosition *position;
    SpriteFrameState *transform;
    ObjectNodeHeader *object;

    for (ring_index = 0; ring_index < 0x10; ring_index++) {
        object_flags = NODE_WITH_SPRITE;
        if (radius_scale != 0) {
            object_flags = NODE_WITH_SPRITE | NODE_EVICTABLE;
        }
        object = alloc_flagged_object_node(object_flags);
        if (object != NULL) {
            object->update_callback = update_ring_effect;
            register_node(object, draw_linked_sprites_clipped);
            angle = ring_index << 8;
            position = object->position;
            x_component = rcos(angle) >> 7;
            x_offset = x_component + (((s16)x_component * radius_scale) >> 2);
            y_component = rsin(angle) >> 7;
            y_scale_product = y_component * radius_scale;
            body = NODE_BODY(object);
            pos_x = center_x + x_offset;
            position->x.w.i = pos_x;
            body->spawn_x = pos_x;
            pos_y = center_y + (y_component + (y_scale_product >> 2));
            position->y.w.i = pos_y;
            body->spawn_y = pos_y;
            position->z.w.i = center_z;
            body->spawn_z = center_z;
            transform = object->sprite;
            transform->source = &ring_sprite_command;
            transform->scale_x = ONE;
            transform->angle_z = angle + ANGLE_QUARTER_TURN;
            neg_y_fixed = 0 - (rsin(angle) << 12);
            transform->angle_x = (neg_y_fixed / 6) >> 12;
            x_fixed = rcos(angle) << 12;
            transform->angle_y = (x_fixed / 6) >> 12;
            body->target_x = pos_x;
            body->target_y = pos_y;
            body->target_z = center_z;
            body->ring_index = ring_index;
            body->stage_ticks = radius_scale + 4;
            body->radius_scale = radius_scale;
        }
    }
    return object;
}

/* Moves a ring spark with damped speed and removes it when its time is up or the sum of its X and Y speeds is under 4
 * either way. */
static void update_damped_motion(RingSparkBody *spark, ObjectPosition *motion) {
    s32 x_velocity;
    s32 y_velocity;
    s32 velocity_sum;
    s32 y_speed;
    s16 timer;
    u16 counter;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    x_velocity = motion->velocity_x.v;
    y_velocity = motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v = x_velocity - ((x_velocity >> 3) + (x_velocity >> 4));
    motion->velocity_y.v = y_velocity - ((y_velocity >> 3) + (y_velocity >> 4));

    counter = sprite_effect_update_count + 1;
    timer = --spark->ticks_left;
    sprite_effect_update_count = counter;

    if (timer > 0) {
        velocity_sum = motion->velocity_x.w.i;
        y_speed = motion->velocity_y.w.i;
        velocity_sum += y_speed;
        velocity_sum = abs(velocity_sum);
        if (velocity_sum >= 4) {
            return;
        }
    }

    NODE_MARK_REMOVE(spark);
}

/* Spawns 32 copies of a 32-pixel screen square at (x, y, z), each moving up and outward at its own angle. */
static void *spawn_screen_copy_ring(s16 x, s16 y, s16 z) {
    ObjectPosition *position;
    ObjectNodeHeader *obj;
    s32 i;
    s32 size_or_ticks;
    s32 sign_bits;
    RingSparkBody *spark;

    i = 0;
    sign_bits = -0x800;
    size_or_ticks = 0x20;
    while (i < RING_SPARK_COUNT) {
        obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (obj != NULL) {
            obj->update_callback = update_damped_motion;
            register_node(obj, queue_linked_visible_rectangle_copies);
            position = obj->position;
            position->x.w.i = x;
            position->y.w.i = y;
            position->z.w.i = z;
            position->velocity_x.v =
                ((rcos(i * 0x80) & 0x800) ? (rcos(i * 0x80) | sign_bits) : (rcos(i * 0x80) & RING_SAMPLE_LOW_MASK))
                << 11;
            position->velocity_y.v =
                ((rsin(i * 0x80) & 0x800) ? (rsin(i * 0x80) | sign_bits) : (rsin(i * 0x80) & RING_SAMPLE_LOW_MASK))
                << 11;
            position->velocity_z.v = WORLD_UNITS(-2);
            spark = NODE_BODY(obj);
            spark->copy.width = size_or_ticks;
            spark->copy.height = size_or_ticks;
            spark->copy.delta_x = 1;
            spark->copy.delta_y = 0;
            spark->ticks_left = size_or_ticks;
        }
        i += 1;
    }
    return obj;
}

/* Update position, reduce movement speed, and flag completion when speed runs out. */
static void update_speed_damped_effect(MotionRecord *motion, ObjectPosition *position) {
    u16 update_count = sprite_effect_update_count;
    u16 z = position->z.w.i;
    u16 x = position->x.w.i;
    u16 y = position->y.w.i;

    sprite_effect_update_count = update_count + 1;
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

/* Spawn two pairs of effects at random offsets around the source. */
static void spawn_paired_random_effects(ObjectNodeHeader *parent, s16 direction, s32 color) {
    s32 remaining;
    ObjectNodeHeader *effect;
    MotionRecord *body;
    SpriteFrameState *render_data;
    for (remaining = 2; remaining > 0; remaining--) {
        effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (effect != NULL) {
            effect->update_callback = update_speed_damped_effect;
            register_node(effect, project_sprite_chain);
            body = NODE_BODY(effect);
            effect->position->x.w.i =
                (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->y.w.i =
                (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->z.w.i =
                (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            render_data = effect->sprite;
            render_data->source = paired_random_effect_sprite_commands;
            render_data->scale_x = render_data->scale_y = ONE;
            render_data->color.word = color;
            render_data->depth_bias = 8;
            body->direction = direction;
            body->speed = (rand() & 0xFF) | 0x80;
        }
    }
    for (remaining = 2; remaining > 0; remaining--) {
        effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (effect != NULL) {
            effect->update_callback = update_speed_damped_effect;
            register_node(effect, queue_linked_visible_rectangle_copies);
            body = NODE_BODY(effect);
            effect->position->x.w.i =
                (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->y.w.i =
                (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->z.w.i =
                (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            body->copy.width = 32;
            body->copy.height = 32;
            body->copy.delta_x = 1;
            body->copy.delta_y = 0;
            body->direction = direction;
            body->speed = (rand() & 0xFF) | 0x80;
        }
    }
}

/* Copies a linked object's coordinates and color, or removes the effect when the linked object is
   marked for deletion. */
static void update_owner_positioned_sprite(OwnerPositionedSpriteBody *body, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    ObjectNodeHeader *owner;
    ObjectPosition *owner_position;
    s32 owner_removed;

    owner = body->owner;
    owner_removed = owner->flags & NODE_REMOVE;
    sprite_effect_update_count++;
    if (owner_removed != 0) {
        NODE_MARK_REMOVE(body);
        return;
    }
    sprite->color.word = owner->sprite->color.word;
    owner_position = body->owner->position;
    position->x.w.i = owner_position->x.w.i;
    position->y.w.i = owner_position->y.w.i;
    position->z.w.i = owner_position->z.w.i;
}

/* Create a sprite at the owner's position at 2.5 times normal size. Save the supplied angle and rotate the sprite a
 * quarter turn beyond it. */
static void create_owner_positioned_sprite(ObjectNodeHeader *owner, s16 angle) {
    GpuRectBuffer rect;
    ObjectNodeHeader *spawned;
    SpriteFrameState *sprite;
    OwnerPositionedSpriteBody *tail;

    spawned = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner->next);
    if (spawned != NULL) {
        spawned->update_callback = update_owner_positioned_sprite;
        register_node(spawned, project_sprite_chain);
        spawned->position->x.w.i = owner->position->x.w.i;
        spawned->position->y.w.i = owner->position->y.w.i;
        spawned->position->z.w.i = owner->position->z.w.i;
        sprite = spawned->sprite;
        sprite->source = screen_effect_sprite_entries;
        sprite->scale_x = sprite->scale_y = ONE * 5 / 2;
        sprite->depth_bias = 8;
        sprite->angle_z = angle + ANGLE_QUARTER_TURN;
        tail = NODE_BODY(spawned);
        sprite->color.word = COLOR_NEUTRAL;
        tail->owner = owner;
        tail->angle = angle;
        rect.words[0] = RECT_WORD(832, 320);
        rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&owner_positioned_sprite_ellipse_parameters, &rect, ELLIPSE_KEEP_RECT, ELLIPSE_OPAQUE);
        draw_textured_ellipse(&owner_positioned_sprite_offset_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT,
                              ELLIPSE_OPAQUE);
    }
}

/* Head of an object chain: rises, gathers at the player, then runs up to 7 tiles ahead with fire attacks and fades.
 * The others copy it. */
static void update_linked_chain_fire_attack(LinkedObjectChainBody *effect_in, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    SpriteFrameState *effect_sprite;
    SpriteFrameState *anchor_sprite;
    s32 speed_or_ticks;
    s32 frame_or_steps;
    SpriteFrameState *resident_sprite;
    ObjectPosition *head_position;
    ActorRecord *anchor_actor;
    s16 frame_toggle;
    s16 next_z;
    s32 corner_x;
    s32 corner_y;
    s32 target_x;
    struct SpritePartCommand *attachment_record;
    s32 probe_x_or_y_step;
    s32 probe_tile_y;
    ActorRecord *target_actor;
    s16 steps_left;
    s8 frame;
    u8 brightness;
    u8 next_brightness;
    ObjectNodeHeader *head;
    SpriteFrameState *linked_sprite;

    head = effect_in->head;
    effect_sprite = sprite;
    sprite_effect_update_count++;
    if (head == NULL) {
        step_entry_index_within_bounds(effect_sprite, &effect_in->frame_step, effect_in->first_frame,
                                       effect_in->last_frame);
        build_sprite_frame_matrix(&effect_in->transform, effect_sprite->frame_entry);
        switch (effect_in->phase) {
        case LINKED_CHAIN_APPEAR:
            position->z.v += WORLD_UNITS(-1);
            brightness = effect_sprite->color.c.r;
            next_brightness = brightness + ((COLOR_NEUTRAL_LEVEL - brightness) / effect_in->ticks_left);
            effect_sprite->color.c.r = next_brightness;
            effect_sprite->color.c.b = next_brightness;
            effect_sprite->color.c.g = next_brightness;
            frame_toggle = (effect_in->ticks_left ^ 1) & 1;
            effect_in->frame_step = frame_toggle;
            effect_in->ticks_left--;
            if ((effect_in->ticks_left <= 0) && (effect_sprite->flags & SPRITE_ANIM_ENDED)) {
                frame_or_steps = 8;
                anchor_actor = &dungeon_player_actor->actor;
                effect_in->first_frame = frame_or_steps;
                effect_in->last_frame = LINKED_CHAIN_ATTACK_LAST_FRAME;
                effect_in->frame_step = 1;
                effect_in->ground_height = anchor_actor->creature.ground_height;
                effect_in->direction = FACING_DIRECTION(anchor_actor->creature.facing);
                resident_sprite = &reference_tile_object;
                effect_in->tile_x = resident_sprite->tile_x;
                effect_in->tile_y = resident_sprite->tile_y;
                effect_in->steps_left = frame_or_steps;
                effect_in->ticks_left = 3;
                effect_in->phase++;
            }
            break;
        case LINKED_CHAIN_HOLD:
            anchor_sprite = &reference_tile_object;

            attachment_record =
                get_sprite_attachment_offset(anchor_sprite->source, anchor_sprite, &effect_in->position_offset, 0);
            effect_in->ticks_left--;
            if (effect_in->ticks_left <= 0 || attachment_record == NULL ||
                (anchor_sprite->flags & SPRITE_OFFSCREEN) != 0) {
                if (reference_tile_object.flags & SPRITE_OFFSCREEN) {
                    position->x.w.i = view_reference_entity.x.w.i;
                    position->y.w.i = view_reference_entity.y.w.i;
                    position->z.w.i = view_reference_entity.z.w.i - 16;
                }
                effect_in->ticks_left = 0;
                effect_in->phase++;
            } else {
                position->x.w.i =
                    view_reference_entity.x.w.i + effect_in->position_offset.vx;
                position->y.w.i =
                    view_reference_entity.y.w.i + effect_in->position_offset.vy;
                position->z.w.i =
                    view_reference_entity.z.w.i + effect_in->position_offset.vz;
            }
            break;
        case LINKED_CHAIN_CROSS_TILES:
            if (effect_in->ticks_left == 0) {
                probe_tile_y = effect_in->tile_y;
                probe_x_or_y_step = tile_center(effect_in->tile_x) & HALF_TILE_COORD_MASK;
                if (is_next_tile_blocked_or_without_floor(probe_x_or_y_step, tile_center(probe_tile_y),
                                                          effect_in->ground_height - HEIGHT_STEP,
                                                          effect_in->direction << DIRECTION_SHIFT) != 0 ||
                    (steps_left = effect_in->steps_left - 1, effect_in->steps_left = steps_left, steps_left <= 0)) {
                    effect_in->phase = LINKED_CHAIN_FADE;
                    position->velocity_x.w.i =
                        dir_step_x[effect_in->direction] * 8;
                    position->velocity_y.w.i =
                        dir_step_y[effect_in->direction] * 8;
                    speed_or_ticks = 8;
                    position->velocity_z.w.i = speed_or_ticks;
                    effect_in->ticks_left = speed_or_ticks;
                } else {
                    effect_in->tile_x += dir_step_x[effect_in->direction];
                    effect_in->tile_y += dir_step_y[effect_in->direction];
                    effect_in->ticks_left = 3;
                }
            }
            target_x = tile_origin(effect_in->tile_x);
            corner_x = position->x.w.i - TILE_SIZE / 2;
            position->x.w.i += (target_x - corner_x) / effect_in->ticks_left;
            probe_x_or_y_step = effect_in->tile_y;
            probe_x_or_y_step <<= TILE_SHIFT;
            corner_y = position->y.w.i - TILE_SIZE / 2;
            probe_x_or_y_step -= corner_y;
            probe_x_or_y_step /= effect_in->ticks_left;
            next_z = position->z.w.i + 5;
            position->z.w.i = next_z;
            position->y.w.i += probe_x_or_y_step;
            if ((effect_in->ground_height - 16) < next_z) {
                position->z.w.i =
                    (effect_in->ground_height - 16);
            }
            effect_in->ticks_left--;
            if (effect_in->ticks_left == 2) {
                target_actor = find_eligible_entry_at_coordinates(&dungeon_player_actor->actor, (u16)effect_in->tile_x,
                                                                  (u16)effect_in->tile_y);
                if (target_actor != NULL) {
                    apply_attack_power_and_element_effects(
                        target_actor, 0xC, linked_effect_chain_attack_option, ACTOR_ELEMENT_FIRE | HIT_NOT_REFLECTED,
                        effect_in->direction << DIRECTION_SHIFT, linked_effect_chain_caster[0], 5);
                }
            }
            spawn_paired_random_effects(NODE_HEADER(effect_in), effect_in->direction, LINKED_CHAIN_SPARK_RED);
            break;
        case LINKED_CHAIN_FADE:
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            position->z.v += position->velocity_z.v;
            position->velocity_x.v -= position->velocity_x.v >>
                                      2;
            position->velocity_y.v -= position->velocity_x.v >>
                                      2;
            if ((effect_in->ground_height - 16) <
                position->z.w.i) {
                position->z.w.i =
                    (effect_in->ground_height - 16);
            }
            effect_sprite->color.c.r -= effect_sprite->color.c.r / effect_in->ticks_left;
            effect_sprite->color.c.g -= effect_sprite->color.c.g / effect_in->ticks_left;
            effect_sprite->color.c.b -= effect_sprite->color.c.b / effect_in->ticks_left;
            effect_in->ticks_left--;
            if (effect_in->ticks_left <= 0) {
                linked_effect_chain_updated[0] = LINKED_CHAIN_FINISHED;
                NODE_MARK_REMOVE(effect_in);
                return;
            }
            frame = effect_sprite->frame_index;
            if (frame == effect_in->last_frame) {
                effect_in->frame_step = -1;
            } else if (frame == effect_in->first_frame) {
                effect_in->frame_step = 1;
            }
            spawn_paired_random_effects(NODE_HEADER(effect_in), effect_in->direction, LINKED_CHAIN_SPARK_RED);
            break;
        }
    } else {
        if (head->flags & NODE_REMOVE) {
            NODE_MARK_REMOVE(effect_in);
            return;
        }
        head_position = head->position;
        position->x.w.i = head_position->x.w.i;
        position->y.w.i = head_position->y.w.i;
        position->z.w.i = head_position->z.w.i;
        linked_sprite = effect_in->head->sprite;
        set_sprite_animation_entry(effect_sprite, linked_sprite->frame_index);
        build_sprite_frame_matrix(&effect_in->transform, effect_sprite->frame_entry);
        effect_sprite->scale_x = linked_sprite->scale_x;
        effect_sprite->scale_y = linked_sprite->scale_y;
        effect_sprite->offset_x = linked_sprite->offset_x;
        effect_sprite->color.word = linked_sprite->color.word;
        effect_sprite->angle_x = linked_sprite->angle_x;
        effect_sprite->angle_y = linked_sprite->angle_y;
        effect_sprite->angle_z = linked_sprite->angle_z;
    }
    if (effect_in->draw_registered == 0) {
        register_node(NODE_HEADER(effect_in), draw_linked_model_chain);
        effect_in->draw_registered++;
    }
}

/* Creates 18 linked sprites at the given position, a quarter turn past the angle; removes them all if one cannot be
 * made. */
static void *create_linked_object_chain(s16 x, s16 y, s16 z, s16 angle) {
    ObjectNodeHeader *objects[LINKED_CHAIN_NODE_COUNT];
    s32 i;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    LinkedObjectChainBody *object_state;
    ObjectNodeHeader *obj;

    if (has_enough_available_nodes(LINKED_CHAIN_NODE_COUNT) == 0) {
        return NULL;
    }
    for (i = 0; i < LINKED_CHAIN_NODE_COUNT; i++) {
        objects[i] = alloc_list_node(NODE_WITH_SPRITE, (i != 0) ? &objects[0]->next : &scene_object_list_anchor.next);
        if (objects[i] != NULL) {
            objects[i]->update_callback = update_linked_chain_fire_attack;
            position = objects[i]->position;
            position->x.w.i = x;
            position->y.w.i = y;
            position->z.w.i = z;
            sprite = objects[i]->sprite;
            sprite->angle_x = ANGLE_QUARTER_TURN;
            sprite->angle_z = angle + ANGLE_QUARTER_TURN;
            sprite->offset_x = 0x1000;
            sprite->scale_y = ONE;
            sprite->scale_x = ONE;
            sprite->source = &linked_object_chain_sprite_sources[i];
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            object_state = NODE_BODY(objects[i]);
            if (i != 0) {
                object_state->head = objects[0];
            }
            object_state->ticks_left = 16;
            object_state->start_angle = angle;
            object_state->last_frame = LINKED_CHAIN_APPEAR_LAST_FRAME;
        } else {
            for (i--; i >= 0; i--) {
                obj = objects[i];
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                obj->flags |= NODE_REMOVE;
            }
            return NULL;
        }
    }
    create_owner_positioned_sprite(objects[0], angle);
    return objects[0];
}

/* Build the chain node's matrix from its selected rotation, translation and scale. */
static void build_sprite_frame_matrix(MATRIX *dest, LinkedSpriteFrame *frame) {
    VECTOR scale;

    RotMatrix(&frame->rotation, dest);
    scale.vx = frame->scale.vx;
    scale.vy = frame->scale.vy;
    scale.vz = frame->scale.vz;
    ScaleMatrix(dest, &scale);
    dest->t[0] = frame->translation.vx;
    dest->t[1] = frame->translation.vy;
    dest->t[2] = frame->translation.vz;
}

/* Select a linked transform frame and reset the animation state. */
static void select_sprite_animation_entry(SpriteFrameState *sprite_state, s16 entry_index) {
    LinkedSpriteSource *source;
    LinkedSpriteFrame *frames;

    sprite_state->frame_index = entry_index;
    sprite_state->frame_ticks = 0;
    source = sprite_state->source;
    frames = source->frames;
    sprite_state->flags &= ~SPRITE_ANIM_DONE;
    sprite_state->frame_entry = &frames[entry_index];
}

/* Selects the current frame's entry and steps the frame by the sign of step; a step past a bound is held at the bound
 * and marks the animation ended. */
static void step_entry_index_within_bounds(SpriteFrameState *sprite, s16 *step, s32 lower, s32 upper) {
    LinkedSpriteSource *source;
    s8 index;

    source = sprite->source;
    sprite->frame_entry = &source->frames[sprite->frame_index];
    if (*step > 0) {
        sprite->frame_index++;
    } else if (*step < 0) {
        sprite->frame_index--;
    }

    index = sprite->frame_index;
    if (index < (s16)lower) {
        sprite->frame_index = lower;
        sprite->flags |=
            SPRITE_ANIM_ENDED;
        return;
    }
    if (index > (s16)upper) {
        sprite->frame_index = upper;
        sprite->flags |=
            SPRITE_ANIM_ENDED;
        return;
    }
    sprite->flags &= ~SPRITE_ANIM_ENDED;
}

/* Select one of the 16 transform frames for this sprite. */
static void set_sprite_animation_entry(SpriteFrameState *sprite, s16 entry_index) {
    LinkedSpriteSource *source = sprite->source;
    sprite->frame_entry = &source->frames[entry_index];
}
