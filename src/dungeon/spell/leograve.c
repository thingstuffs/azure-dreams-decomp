#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "dungeon/level/tile_flags.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
/* Moving attack visuals, linked particle creation, and timed view parameter updates. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/spell/leograve.h"
#include "shared/object_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/motion.h"
#include "dungeon/system.h"

#include "shared/dungeon_status.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/actor_property_flags.h"
#include "dungeon/effect.h"
#include "town/player/overlay_height_data.h"

enum {
    GROWING_ORBIT_RISE = 0,
    GROWING_ORBIT_HOLD = 1,
    GROWING_ORBIT_WAIT_LAUNCH = 2
};
#define ORBIT_TRAIL_COUNT 3
#define LEOGRAVE_PROJECTILE_COUNT 8

/* Selector entry invokes this complete native state machine. */
void (*const leograve_entry)(TargetedDamageSpell *action, ObjectPosition *motion,
                             SpriteFrameState *visual) = update_leograve_spell;

/* Eases the camera toward its tracked object, blends the vertical view offset, and damps horizontal
   view offsets. */
void interpolate_view_parameters(ViewSlotWork *tracker) {
    s16 blend_ticks;
    ObjectPosition *target_values;
    GameView *blend_state;

    blend_ticks = tracker->transition_frames_left;
    blend_state = &g_game_work.view;
    if (blend_ticks > 0) {
        blend_state->view_offset.parts.vz +=
            (tracker->target_view_offset_z - blend_state->view_offset.parts.vz) /
            blend_ticks;
    }
    tracker->transition_frames_left--;
    if (tracker->transition_frames_left < -128) {
        tracker->transition_frames_left = -128;
    }
    if (camera_transition_timer != 0) {
        camera_transition_timer--;
    }
    tracker->target_point.x = tracker->target->x.w.i;
    target_values = tracker->target;
    tracker->target_point.y = target_values->y.w.i;
    tracker->target_point.z = target_values->z.w.i;
    blend_state->camera_position.vx +=
        (tracker->target_point.x - blend_state->camera_position.vx) >> 2;
    blend_state->camera_position.vy +=
        (tracker->target_point.y - blend_state->camera_position.vy) >> 2;
    if (camera_z_ease_pending_flag[0] != 0) {
        blend_state->camera_position.vz +=
            (tracker->target_point.z - blend_state->camera_position.vz) >> 2;
    }
    camera_z_ease_pending_flag[0] = blend_state->camera_position.vz != tracker->target_point.z;
    blend_state->view_offset.parts.vx >>= 2;
    blend_state->view_offset.parts.vy >>= 2;
}

/* Sets camera tracking mode 12, its target and timing, installs the tracking callback, and returns
   change flags. */
s32 begin_view_parameter_transition(ObjectNodeHeader *unused, ObjectPosition *target_position,
                                    s32 transition_frames_left, s16 view_offset_z) {
    GameView *view = &g_game_work.view;
    ViewSlotWork *tracker = &view->slot[VIEW_SLOT_POSITION].work.tracking;
    Vec3s *target_vector = &tracker->target_point;
    s16 saved_transition_frames;
    ObjectPosition *previous_target;
    s32 change_flags;

    previous_target = tracker->target;
    tracker->target = target_position;
    tracker->unk_28 = 0;
    tracker->vector = target_vector;
    saved_transition_frames = transition_frames_left;
    change_flags = previous_target != target_position;
    if (tracker->mode != VIEW_FOLLOW_TARGET) {
        change_flags |= VIEW_WAS_NOT_FOLLOW_TARGET;
    }
    tracker->mode = VIEW_FOLLOW_LEOGRAVE;
    tracker->phase = 0;
    tracker->target_view_offset_z = view_offset_z;
    view->slot[VIEW_SLOT_POSITION].callback = interpolate_view_parameters;
    if (change_flags & VIEW_TARGET_CHANGED) {
        camera_transition_timer = saved_transition_frames;
    }
    tracker->transition_frames_left = transition_frames_left;
    return change_flags;
}

/* Rise two units per tick. The blue sprite stops moving forward on tick eight and steps back once before removal. */
void update_decelerating_sprite_effect(DeceleratingSpriteEffect *effect, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    s32 y_step;
    effect->owner->child_updates++;
    effect->elapsed_ticks++;
    advance_sprite_animation_and_textures(sprite);
    position->x.v +=
        (rcos(effect->heading) >> 4) * ((effect->initial_speed - effect->elapsed_ticks) << 8);
    y_step = (rsin(effect->heading) >> 4) * ((effect->initial_speed - effect->elapsed_ticks) << 8);
    position->z.v += -0x20000;
    position->y.v += y_step;
    if (effect->elapsed_ticks > effect->lifetime) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Copy the origin's motion and the actor's facing for a blue sprite that slows as it rises. Set both its lifetime
 * and initial speed to eight. */
void *create_blue_decelerating_sprite(TargetedDamageSpell *owner, ObjectPosition *origin, ActorRecord *actor) {
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    DeceleratingSpriteEffect *body;
    ObjectPosition *position;
    void *result;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        object->update_callback = &update_decelerating_sprite_effect;
        body->owner = owner;
        body->elapsed_ticks = 0;
        body->lifetime = 8;
        body->initial_speed = 8;
        body->heading = actor->creature.facing;
        visual = object->sprite;
        visual->color.c.r = visual->color.c.g = 0x30;
        visual->color.c.b = 0xC0;
        visual->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        visual->tpage_abr |= BLEND_ADD;
        visual->flags |= SPRITE_OWN_CLUT;
        select_sprite_source_entry(visual, &shared_sprite_entries, 0);
        visual->scale_x = visual->scale_y = ONE;
        register_node(object, project_sprite_chain);
        position = object->position;
        result = object;
        *position = *origin;
        return object;
    }
    return NULL;
}

/* Queues a translucent full-screen tile whose red and green levels depend on the countdown, and removes
   the controller when the count ends. */
void queue_screen_flash_tile(ScreenFlashBody *flash, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    GpuContext *render_state;
    TILE *prim;
    s32 step;

    flash->owner->child_updates++;
    render_state = g_game_work.draw_buffer;
    prim = render_state->packetCursor;
    render_state->packetCursor = prim + 1;
    prim->w = 320;
    prim->x0 = 0;
    prim->y0 = 0;
    prim->h = OVERLAY_BUFFER_HEIGHT;
    step = sprite->frame_ticks;
    prim->b0 = 0xC0;
    prim->r0 = prim->g0 = (-0x40 - step * 0x30);
    SetTile(prim);
    prim->code |= GPU_CODE_SEMI_TRANS;
    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], prim);
    sprite->frame_ticks--;
    if (sprite->frame_ticks == 0) {
        NODE_MARK_REMOVE(flash);
    }
}

/* Start a four-tick screen flash. Each tick counts as a child update for the spell. */
void create_translucent_screen_quad(TargetedDamageSpell *owner) {
    ObjectNodeHeader *object;
    ScreenFlashBody *flash;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = &queue_screen_flash_tile;
        object->sprite->frame_ticks = 4;
        flash = NODE_BODY(object);
        flash->owner = owner;
    }
}

/* Advances sprite animation and, when it finishes, removes the child and increments the owner's
   completion counter. */
void update_completion_counting_particle(TargetCompletionEffectBody *body, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite) {
    TargetedDamageSpell *reloaded_owner;
    TargetedDamageSpell *owner;

    owner = body->owner;
    owner->child_updates += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        u16 object_count;
        u16 node_flags;
        s32 global_flags;

        node_flags = NODE_HEADER(body)->flags;
        reloaded_owner = body->owner;
        NODE_HEADER(body)->flags = node_flags | NODE_REMOVE;
        global_flags = object_flag_block.flags;
        object_count = reloaded_owner->burst_sprites_completed;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
        reloaded_owner->burst_sprites_completed = object_count + 1;
    }
}

/* Creates a gray animated sprite with copied motion and the owner's link for completion bookkeeping. */
void *create_rotating_particle_sprite(OrbitProjectileBody *projectile, ObjectPosition *origin) {
    ObjectNodeHeader *projectile_node;
    TargetedDamageSpell *owner;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    TargetCompletionEffectBody *body;
    ObjectPosition *position;

    projectile_node = NODE_HEADER(projectile);
    object = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &projectile_node->next);
    if (object != NULL) {
        object->update_callback = &update_completion_counting_particle;
        owner = projectile->owner;
        render_state = object->sprite;
        body = NODE_BODY(object);
        body->completion_count = 0;
        body->owner = owner;
        render_state->color.word = COLOR_NEUTRAL;
        render_state->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_state->tpage_abr |= BLEND_ADD_QUARTER;
        render_state->flags |= SPRITE_OWN_CLUT;
        select_sprite_source_entry(render_state, &rotating_particle_sprite_entries, 0);
        render_state->scale_x = render_state->scale_y = ONE;
        register_node(object, project_sprite_chain);
        position = object->position;
        *position = *origin;
        return object;
    } else {
        return NULL;
    }
}

/* Advances a point along the radial direction given by two angles and increments the owner's update
   counter. */
void update_orbit_projectile_trail(OrbitTrailBody *trail, ObjectPosition *position) {
    s32 angle_scale_x;
    s32 angle_scale_y;

    trail->owner->child_updates++;
    angle_scale_x = rsin(trail->polar_angle);
    position->x.v += (angle_scale_x >> 4) * (rsin(trail->heading) >> 4) * 0x1C;
    angle_scale_y = rsin(trail->polar_angle);
    position->y.v += (angle_scale_y >> 4) * (rcos(trail->heading) >> 4) * 0x1C;
    position->z.v += (rcos(trail->polar_angle) >> 4) * 0x1C00;
}

/* Creates a randomly rotated sprite behind the source along its radial direction, with size and color
   set by step. */
ObjectNodeHeader *create_orbit_projectile_trail(OrbitProjectileBody *source, ObjectPosition *origin, s16 size_step) {
    ObjectNodeHeader *effect;
    SpriteFrameState *part;
    ObjectPosition *position;
    OrbitTrailBody *effect_state;
    s32 direction_factor;
    s32 direction_factor_2;
    s32 scaled_factor;
    s32 random_value;
    s16 part_scale;
    s32 step_word;

    effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &NODE_HEADER(source)->next);
    if (effect != NULL) {
        effect->update_callback = update_orbit_projectile_trail;
        effect_state = NODE_BODY(effect);
        effect_state->owner = source->owner;

        step_word = size_step << 16;
        part = effect->sprite;
        part->color.c.g = -0x60 - ((step_word >> 16) << 6);
        part->color.c.r = -0x60 - ((step_word >> 16) << 6);
        part->color.c.b = 0xC0;
        part->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        part->source = &orbit_projectile_trail_commands;

        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        part->tpage_abr |= BLEND_ADD;
        part->flags |= SPRITE_OWN_CLUT;

        random_value = rand();
        part->angle_z = random_value % ANGLE_FULL_TURN;

        part_scale = ((step_word >> 16) << 8) + 0x500;
        part->scale_x = part->scale_y = part_scale;
        register_node(effect, project_sprite_chain);

        position = effect->position;
        *position = *origin;

        effect_state->polar_angle = source->polar_angle;
        effect_state->heading = source->azimuth;

        direction_factor = rsin(effect_state->polar_angle);
        position->x.v -= (scaled_factor = direction_factor >> 4) *
                         (rsin(effect_state->heading) >> 4) * ((step_word >> 16) + 2) * 8;

        direction_factor_2 = rsin(effect_state->polar_angle);
        position->y.v -= (scaled_factor = direction_factor_2 >> 4) *
                         (rcos(effect_state->heading) >> 4) * ((step_word >> 16) + 2) * 8;

        position->z.v -=
            ((rcos(effect_state->polar_angle) >> 4) * ((step_word >> 16) + 2)) << 11;
        return effect;
    }

    return NULL;
}

/* Retires three child nodes, resets the sprite, scatters its position on a sphere, and creates a new
   child. */
void burst_orbit_projectile(OrbitProjectileBody *projectile, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 azimuth;
    s16 polar_angle;
    s32 radial_x;
    s32 radial_y;
    s32 node_index;

    for (node_index = 0; node_index < ORBIT_TRAIL_COUNT; node_index++) {
        if (projectile->trail_nodes[node_index] != NULL) {
            projectile->trail_nodes[node_index]->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
        }
    }
    select_sprite_source_entry(sprite, rising_sprite_entries, 0);
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xC0;
    sprite->scale_x = sprite->scale_y = ONE / 2;
    sprite->flags |= (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    sprite->tpage_abr |= BLEND_ADD;
    sprite->angle_z = rand() % ANGLE_FULL_TURN;
    polar_angle = rand() % ANGLE_FULL_TURN;
    azimuth = rand() % ANGLE_FULL_TURN;
    radial_x = rsin(polar_angle);
    position->x.v += (radial_x >> 4) * (rsin(azimuth) >> 4) * 0x10;
    radial_y = rsin(polar_angle);
    position->y.v += (radial_y >> 4) * (rcos(azimuth) >> 4) * 0x10;
    position->z.v += (rcos(polar_angle) >> 4) << 12;
    create_rotating_particle_sprite(projectile, position);
}

/* OrbitProjectileBody.phase selects flight or the impact animation. */
enum OrbitShotPhase {
    ORBIT_SHOT_FLY = 0, /* Continue only while short of the target in X and the next step reduces the X gap. */
    ORBIT_SHOT_EXPAND_FADE = 1, /* Expand and dim the burst until its animation ends */
};

/* Moves a rotating sprite along its radial direction, then scatters, expands, and fades it at its
   travel limit. */
void update_orbit_projectile(OrbitProjectileBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 direction_scale;
    s32 sin_a;
    s32 sin_b;
    s32 sin_c;
    s32 target_x;
    s32 current_x;
    s32 next_x;
    s32 next_distance;
    s16 short_of_target;
    u16 size;
    u8 intensity;
    TargetedDamageSpell *owner;
    ObjectFlagBlock *global_flags;
    s16 phase;
    s16 negative_x;

    owner = motion->owner;
    owner->child_updates++;
    phase = motion->phase;
    switch (phase) {
    case ORBIT_SHOT_FLY:
        sprite->angle_z += ANGLE_STEP;
        sin_a = rsin(motion->polar_angle);
        direction_scale = (sin_a >> 4) * (rsin(motion->azimuth) >> 4);
        position->x.v += direction_scale * 0x1C;
        sin_b = rsin(motion->polar_angle);
        direction_scale = (sin_b >> 4) * (rcos(motion->azimuth) >> 4);
        position->y.v += direction_scale * 0x1C;
        position->z.v += (rcos(motion->polar_angle) >> 4) * 0x1C00;
        sin_c = rsin(motion->polar_angle);
        direction_scale = (sin_c >> 4) * (rsin(motion->azimuth) >> 4);
        current_x = position->x.v;
        negative_x = motion->negative_x;
        next_x = current_x + direction_scale * 28;
        if (negative_x != 0) {
            target_x = position->velocity_x.v;
            short_of_target = target_x < current_x;
        } else {
            target_x = position->velocity_x.v;
            short_of_target = current_x < target_x;
        }
        if (short_of_target) {
            s32 distance;

            distance = current_x - target_x;
            distance = abs(distance);
            next_distance = next_x - target_x;
            next_distance = abs(next_distance);
            if (next_distance < distance) {
                return;
            }
        }
        burst_orbit_projectile(motion, position, sprite);
        motion->phase++;
        break;
    case ORBIT_SHOT_EXPAND_FADE:
        if (sprite->color.c.r != 0) {
            intensity = sprite->color.c.b - 0x20;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
        }
        size = sprite->scale_y + 0x400;
        sprite->scale_x = sprite->scale_y = size;
        advance_sprite_animation_and_textures(sprite);
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            owner = motion->owner;
            owner->projectiles_completed++;
            global_flags = &object_flag_block;
            NODE_HEADER(motion)->flags |= NODE_REMOVE;
            global_flags->flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}

/* Creates a sprite aimed from the supplied position toward the source's saved coordinates and tries to
   add three trail sprites. */
void *create_orbit_projectile(AttachedRandomAngleEffectBody *source, ObjectPosition *start_pos) {
    ObjectNodeHeader *source_node;
    ObjectNodeHeader *effect;
    OrbitProjectileBody *projectile;
    SpriteFrameState *render;
    ObjectPosition *endpoints;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 slot_index;
    s32 random_angle;

    source_node = NODE_HEADER(source);
    effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &source_node->next);
    if (effect != NULL) {
        effect->update_callback = update_orbit_projectile;
        projectile = NODE_BODY(effect);
        projectile->owner = source->owner;
        projectile->phase = ORBIT_SHOT_FLY;

        render = effect->sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render->source = orbit_projectile_sprite_source;
        render->flags |= SPRITE_OWN_CLUT;

        random_angle = rand();
        render->angle_z = random_angle % ANGLE_FULL_TURN;
        render->scale_x = render->scale_y = 0x400;

        register_node(effect, project_sprite_chain);

        endpoints = effect->position;
        *endpoints = *start_pos;
        endpoints->velocity_x.v = source->target_x;
        endpoints->velocity_y.v = source->target_y;
        endpoints->velocity_z.v = source->target_z;

        dx = source->target_x - start_pos->x.v;
        dy = source->target_y - start_pos->y.v;
        dz = source->target_z - start_pos->z.v;

        projectile->polar_angle =
            ratan2(SquareRoot12((((dx >> 12) * (dx >> 12)) + ((dy >> 12) * (dy >> 12))) << 4), dz >> 4);
        projectile->azimuth = ratan2(dx >> 4, dy >> 4);

        if (dx < 0) {
            projectile->negative_x = 1;
        }

        for (slot_index = 0; slot_index < ORBIT_TRAIL_COUNT; slot_index++) {
            projectile->trail_nodes[slot_index] = create_orbit_projectile_trail(projectile, endpoints, slot_index);
        }

        return effect;
    }
    return NULL;
}

/* Grow and brighten the spinning sprite as it rises and moves outward along a fixed angle. After the hold and
 * indexed delay, try to launch a projectile and remove the sprite. */
void update_growing_radial_sprite(AttachedRandomAngleEffectBody *effect, ObjectPosition *position,
                                  SpriteFrameState *sprite) {
    s32 scale;
    u8 brightness;
    u16 radius;

    effect->owner->child_updates++;
    advance_sprite_animation_and_textures(sprite);
    effect->timer++;
    sprite->angle_z += ANGLE_STEP;

    switch (effect->phase) {
    case GROWING_ORBIT_RISE:
        if (effect->timer & 1) {
            radius = effect->radius + 2;
        } else {
            radius = effect->radius + 1;
        }
        effect->radius = radius;
        brightness = sprite->color.c.b + 3;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        scale = effect->timer << 5;
        sprite->scale_x = sprite->scale_y = scale;
        position->z.w.i -= 2;
    /* fallthrough */
    case GROWING_ORBIT_HOLD:
        if (effect->timer >= 32) {
            effect->timer = 0;
            effect->phase++;
        }
        break;
    case GROWING_ORBIT_WAIT_LAUNCH:
        if (effect->timer >=
            effect->launch_delay) {
            create_orbit_projectile(effect, position);
            NODE_MARK_REMOVE(effect);
            return;
        }
        break;
    }

    position->x.w.i = position->velocity_x.w.i +
                      (((rcos(effect->orbit_angle) >> 4) * effect->radius) >>
                       8);
    position->y.w.i = position->velocity_y.w.i +
                      (((rsin(effect->orbit_angle) >> 4) * effect->radius) >>
                       8);
}

/* Give each sprite a random rotation. Set its radial angle and launch delay from
   its index. */
void *create_growing_radial_sprite(TargetedDamageSpell *owner, ObjectPosition *src_transform, s16 effect_index) {
    AttachedRandomAngleEffectBody *body;
    ObjectPosition *transform;
    ObjectNodeHeader *effect;
    effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &NODE_HEADER(owner)->next);
    if (effect != NULL) {
        SpriteFrameState *sprite;
        body = NODE_BODY(effect);
        body->owner = owner;
        effect->update_callback = &update_growing_radial_sprite;
        body->launch_delay = effect_index * 7;
        body->phase = GROWING_ORBIT_RISE;
        body->timer = 0;
        body->radius = 0;
        body->orbit_angle = effect_index * 0x600;
        body->target_x = src_transform->velocity_x.v;
        body->target_y = src_transform->velocity_y.v;
        body->target_z = src_transform->velocity_z.v;
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x20;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_sprite_source_entry(sprite, shared_effect_sprite_entries, 0);
        sprite->angle_z = rand() % ANGLE_FULL_TURN;
        sprite->scale_x = sprite->scale_y = 0x400;
        register_node(effect, project_sprite_chain);
        transform = effect->position;
        *transform = *src_transform;
        transform->velocity_x.v = transform->x.v;
        transform->velocity_y.v = transform->y.v;
        return effect;
    }
    return NULL;
}

/* spell.phase of the spell that moves the view. */
enum ViewShiftSpellPhase {
    VIEW_SHIFT_SPELL_BEGIN = 0, /* start the move of the view */
    VIEW_SHIFT_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim at its target or at a point ahead */
    VIEW_SHIFT_SPELL_LAUNCH = 2, /* Move ahead for seven ticks, pause horizontally on tick eight and step back on tick nine. Try to start eight sprites on tick five. */
    VIEW_SHIFT_SPELL_RISE = 3, /* rise; after 60 ticks cover the screen and aim */
    VIEW_SHIFT_SPELL_FLY = 4, /* fly to the target for 32 ticks */
    VIEW_SHIFT_SPELL_HIT = 5, /* wait for all eight sprites, then do the damage */
    VIEW_SHIFT_SPELL_WAIT_PARTS = 6, /* wait until no part is left, then remove */
};

/* Stages an effect's launch and particle burst, moves it to the target, and applies damage after child
   completion. */
void update_leograve_spell(TargetedDamageSpell *action, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor;
    ActorRecord *target;
    ObjectNodeHeader *node;
    ObjectPosition *aim_position;
    ObjectPosition *actor_motion;
    SpriteFrameState *actor_visual;
    SpriteFrameState *scan_visual;
    ObjectPosition destination;
    SVECTOR offset;
    s16 dest_tile_y;
    s16 tile_x, tile_y;
    s32 steps_or_index;
    s16 height;
    s16 dest_tile_x;

    action->ticks++;
    actor = action->spell.caster;
    switch (action->spell.phase) {
    case VIEW_SHIFT_SPELL_BEGIN:
        action->ticks = 0;
        action->projectiles_completed = 0;
        action->burst_sprites_completed = 0;
        action->spell.phase++;
        action->direction = FACING_DIRECTION(actor->creature.facing);
        sprite->color.word = COLOR_NEUTRAL;
        begin_view_parameter_transition(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        /* The initial movement work is shared with phase 1. */
    /* fallthrough */
    case VIEW_SHIFT_SPELL_AT_CASTER:
        node = NODE_HEADER(actor);
        actor_visual = node->sprite;
        if (!get_sprite_attachment_offset(actor_visual->source, actor_visual, &offset, 0)) {
            if (!(node->sprite->flags & SPRITE_OFFSCREEN))
                break;
        }
        actor_motion = node->position;
        position->x.w.i = actor_motion->x.w.i;
        position->y.w.i = actor_motion->y.w.i;
        position->z.w.i = actor_motion->z.w.i;
        if (!(node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += offset.vx;
            position->y.w.i += offset.vy;
            position->z.w.i += offset.vz;
        } else {
            position->z.w.i -= 64;
        }
        if (!(*action->spell.context & ACTION_SPELL_RELEASED))
            break;
        steps_or_index = 0;
        target = actor->creature.target;
        if (target) {
            aim_position = NODE_HEADER(target)->position;
            position->velocity_x.v = aim_position->x.v;
            position->velocity_y.v = aim_position->y.v;
            position->velocity_z.v =
                aim_position->z.v - (entity_height_offsets[actor->creature.target->creature.species] << 15);
        } else {
            scan_visual = node->sprite;
            tile_x = scan_visual->tile_x;
            tile_y = scan_visual->tile_y;
            dest_tile_x = tile_x;
            dest_tile_y = tile_y;
            do {
                if (is_next_tile_blocked_or_without_floor(tile_origin(tile_x), tile_origin(tile_y),
                                                          actor->creature.ground_height,
                                                          action->direction << DIRECTION_SHIFT))
                    break;
                height = sample_terrain_surface_height(tile_center(tile_x + dir_step_x[action->direction]),
                                                       tile_center(tile_y + dir_step_y[action->direction]),
                                                       actor->creature.ground_height - HEIGHT_STEP);
                if (height > TERRAIN_NO_FLOOR || (s16)(height - actor->creature.ground_height) < -SPELL_ASTRAY_MAX_RISE)
                    break;
                steps_or_index++;
                tile_x += dir_step_x[action->direction];
                tile_y += dir_step_y[action->direction];
                dest_tile_y = tile_y;
                dest_tile_x = tile_x;
            } while (steps_or_index < SPELL_ASTRAY_TILE_LIMIT);
            aim_position = &destination;
            aim_position->x.w.i = (dest_tile_x * TILE_SIZE) + ((dir_step_x[action->direction] + 1) * (TILE_SIZE / 2));
            aim_position->y.w.i = (dest_tile_y * TILE_SIZE) + ((dir_step_y[action->direction] + 1) * (TILE_SIZE / 2));
            aim_position->z.w.i = position->z.w.i;
            position->velocity_x.v = aim_position->x.v;
            position->velocity_y.v = aim_position->y.v;
            position->velocity_z.v = position->z.v - 0x200000;
        }
        create_blue_decelerating_sprite(action, position, actor);
        action->ticks = 0;
        action->spell.phase++;
        break;
    case VIEW_SHIFT_SPELL_LAUNCH:
        position->x.v += ((rcos(actor->creature.facing) >> 4) * (8 - action->ticks)) << 8;
        position->y.v += ((rsin(actor->creature.facing) >> 4) * (8 - action->ticks)) << 8;
        position->z.v -= 0x20000;
        if (action->ticks == 5) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            for (steps_or_index = 0; steps_or_index < LEOGRAVE_PROJECTILE_COUNT; steps_or_index++)
                create_growing_radial_sprite(action, position, steps_or_index);
        }
        if (action->ticks >= 9) {
            action->ticks = 0;
            action->spell.phase++;
            break;
        }
        action->child_updates = 0;
        return;
    case VIEW_SHIFT_SPELL_RISE:
        if (action->ticks < 13)
            position->z.v -= 0x20000;
        if (action->ticks < 60)
            break;
        create_translucent_screen_quad(action);
        target = actor->creature.target;
        if (target) {
            aim_position = NODE_HEADER(target)->position;
            position->velocity_x.v = (aim_position->x.v - position->x.v) / 32;
            position->velocity_y.v = (aim_position->y.v - position->y.v) / 32;
            position->velocity_z.v =
                (aim_position->z.v - (entity_height_offsets[actor->creature.target->creature.species] << 15) -
                 position->z.v) /
                32;
        } else {
            position->velocity_x.v = (position->velocity_x.v - position->x.v) / 32;
            position->velocity_y.v = (position->velocity_y.v - position->y.v) / 32;
            position->velocity_z.v = (position->velocity_z.v - position->z.v) / 32;
        }
        action->ticks = 0;
        action->spell.phase++;
        break;
    case VIEW_SHIFT_SPELL_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (action->ticks >= 32) {
            action->ticks = 0;
            action->spell.phase++;
            break;
        }
        action->child_updates = 0;
        return;
    case VIEW_SHIFT_SPELL_HIT:
        if (action->projectiles_completed < 8 || action->burst_sprites_completed < 8)
            break;
        if (actor->creature.target)
            apply_attack_power_and_element_effects(actor->creature.target, 0x18, action->spell.variant,
                                                   ACTOR_ELEMENT_WATER, action->direction << DIRECTION_SHIFT, actor, 1);
        action->ticks = 0;
        action->spell.phase++;
        break;
    case VIEW_SHIFT_SPELL_WAIT_PARTS:
        if (!action->child_updates) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(action);
        }
        break;
    }
    action->child_updates = 0;
}
