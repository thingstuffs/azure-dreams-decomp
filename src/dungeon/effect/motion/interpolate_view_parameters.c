#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "dungeon/level/tile_flags.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
/* Moving attack visuals, linked particle creation, and timed view parameter updates. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion/interpolate_view_parameters.h"
#include "shared/object_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/motion.h"
#include "dungeon/system.h"

#include "shared/dungeon_status.h"
/* Selector entry invokes this complete native state machine. */
void (*const targeted_damage_spell_entry_pointer)(TargetedDamageSpell *action, ObjectPosition *motion, SpriteFrameState *visual) = launch_effect_to_target_and_apply_damage;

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
    if (tracker->transition_frames_left < -0x80) {
        tracker->transition_frames_left = -0x80;
    }
    if (camera_transition_timer != 0) {
        camera_transition_timer--;
    }
    tracker->target_x = tracker->target->x.w.i;
    target_values = tracker->target;
    tracker->target_y = target_values->y.w.i;
    tracker->target_z = target_values->z.w.i;
    blend_state->camera_position.vx +=
        (tracker->target_x - blend_state->camera_position.vx) >> 2;
    blend_state->camera_position.vy +=
        (tracker->target_y - blend_state->camera_position.vy) >> 2;
    if (camera_z_ease_pending_flag[0] != 0) {
        blend_state->camera_position.vz +=
            (tracker->target_z - blend_state->camera_position.vz) >> 2;
    }
    camera_z_ease_pending_flag[0] = blend_state->camera_position.vz != tracker->target_z;
    blend_state->view_offset.parts.vx >>= 2;
    blend_state->view_offset.parts.vy >>= 2;
}

/* Sets camera tracking mode 12, its target and timing, installs the tracking callback, and returns
   change flags. */
s32 begin_view_parameter_transition(ObjectNodeHeader *unused, ObjectPosition *target_position, s32 request_value, s16 request_param) {
    GameView *state = &g_game_work.view;
    ViewSlotWork *dispatch = &state->slot[0].work;
    void *payload_start = &dispatch->target_x;
    s16 saved_value;
    ObjectPosition *prev_request_id;
    s32 change_flags;

    prev_request_id = dispatch->target;
    dispatch->target = target_position;
    dispatch->unk_28 = 0;
    dispatch->output = payload_start;
    saved_value = request_value;
    change_flags = prev_request_id != target_position;
    if (dispatch->mode != 9) {
        change_flags |= 2;
    }
    dispatch->mode = 0xC;
    dispatch->phase = 0;
    dispatch->target_view_offset_z = request_param;
    state->slot[0].callback = interpolate_view_parameters;
    if (change_flags & 1) {
        camera_transition_timer = saved_value;
    }
    dispatch->transition_frames_left = request_value;
    return change_flags;
}

/* Moves an animated sprite along its heading with decreasing speed and a fixed vertical step until its
   duration ends. */
void update_decelerating_sprite_effect(DeceleratingSpriteEffect *effect, ObjectPosition *transform, SpriteFrameState *sprite)
{
    s32 y_step;
    effect->owner->active_child_count++;
    effect->elapsed_ticks++;
    advance_sprite_animation_and_textures(sprite);
    transform->x.v +=
        (rcos(effect->heading) >> 4) * ((effect->initial_speed - effect->elapsed_ticks) << 8);
    y_step = (rsin(effect->heading) >> 4) * ((effect->initial_speed
        - effect->elapsed_ticks) << 8);
    transform->z.v += -0x20000;
    transform->y.v += y_step;
    if (effect->elapsed_ticks > effect->lifetime) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a blue-tinted sprite with copied motion, two eight-step counters, and facing copied from the
   source. */
void *create_blue_decelerating_sprite(TargetedDamageSpell *owner, ObjectPosition *origin, ActorRecord *actor)
{
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    DeceleratingSpriteEffect *state;
    ObjectPosition *object_data;
    void *result;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        state = NODE_BODY(object);
        object->update_callback = &update_decelerating_sprite_effect;
        state->owner = owner;
        state->elapsed_ticks = 0;
        state->lifetime = 8;
        state->initial_speed = 8;
        state->heading = actor->facing;
        visual = object->sprite;
        visual->color.c.r = visual->color.c.g = 0x30;
        visual->color.c.b = 0xC0;
        visual->clut = CLUT_ID(240, 503);
        visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        visual->tpage_abr |= BLEND_ADD;
        visual->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(visual, &shared_sprite_entries, 0);
        visual->scale_x = visual->scale_y = ONE;
        register_node(object, project_sprite_chain);
        object_data = object->position;
        result = object;
        *object_data = *origin;
        return object;
    }
    return NULL;
}

/* Queues a translucent full-screen tile whose red and green levels depend on the countdown, and removes
   the controller when the count ends. */
void queue_screen_flash_tile(ScreenFlashBody *flash, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GpuContext *render_state;
    TILE *prim;
    s32 step;

    flash->owner->active_child_count++;
    render_state = g_game_work.draw_buffer;
    prim = render_state->packetCursor;
    render_state->packetCursor = prim + 1;
    prim->w = 0x140;
    prim->x0 = 0;
    prim->y0 = 0;
    prim->h = 0xE0;
    step = sprite->frame_ticks;
    prim->b0 = 0xC0;
    prim->r0 = prim->g0 = (-0x40 - step * 0x30);
    SetTile(prim);
    prim->code |= 2;
    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], prim);
    sprite->frame_ticks--;
    if (sprite->frame_ticks == 0) {
        NODE_MARK_REMOVE(flash);
    }
}

void create_translucent_screen_quad(TargetedDamageSpell *owner) {
    ObjectNodeHeader *object;
    ScreenFlashBody *flash;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = &queue_screen_flash_tile;
        object->sprite->frame_ticks = 4;
        flash = NODE_BODY(object);
        flash->owner = owner;
    }
}

/* Advances sprite animation and, when it finishes, removes the child and increments the owner's
   completion counter. */
void update_completion_counting_particle(TargetCompletionEffectBody *object_slot, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    TargetedDamageSpell *post_object;
    TargetedDamageSpell *pre_object;

    pre_object = object_slot->owner;
    pre_object->active_child_count += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        u16 object_count;
        u16 slot_flags;
        s32 global_flags;

        slot_flags = NODE_HEADER(object_slot)->flags;
        post_object = object_slot->owner;
        NODE_HEADER(object_slot)->flags = slot_flags | NODE_REMOVE;
        global_flags = object_flag_block.flags;
        object_count = post_object->completed_b;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
        post_object->completed_b = object_count + 1;
    }
}

/* Creates a gray animated sprite with copied motion and the owner's link for completion bookkeeping. */
void *create_rotating_particle_sprite(OrbitProjectileBody *projectile, ObjectPosition *origin) {
    ObjectNodeHeader *owner_node;
    TargetedDamageSpell *owner;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    TargetCompletionEffectBody *body;
    ObjectPosition *object_data;

    owner_node = NODE_HEADER(projectile);
    object = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner_node->next);
    if (object != NULL) {
        object->update_callback = &update_completion_counting_particle;
        owner = projectile->owner;
        render_state = object->sprite;
        body = NODE_BODY(object);
        body->completion_count = 0;
        body->owner = owner;
        render_state->color.word = COLOR_NEUTRAL;
        render_state->clut = CLUT_ID(240, 503);
        render_state->flags = render_state->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        render_state->tpage_abr |= BLEND_ADD_QUARTER;
        render_state->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render_state, &rotating_particle_sprite_entries, 0);
        render_state->scale_x = render_state->scale_y = ONE;
        register_node(object, project_sprite_chain);
        object_data = object->position;
        *object_data = *origin;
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

    trail->owner->active_child_count++;
    angle_scale_x = rsin(trail->polar_angle);
    position->x.v += (angle_scale_x >> 4) * (rsin(trail->heading) >> 4) * 0x1C;
    angle_scale_y = rsin(trail->polar_angle);
    position->y.v += (angle_scale_y >> 4) * (rcos(trail->heading) >> 4) * 0x1C;
    position->z.v += (rcos(trail->polar_angle) >> 4) * 0x1C00;
}

/* Creates a randomly rotated sprite behind the source along its radial direction, with size and color
   set by step. */
ObjectNodeHeader *create_orbit_projectile_trail(OrbitProjectileBody *source, ObjectPosition *origin, s16 size_step)
{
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

    effect = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &NODE_HEADER(source)->next);
    if (effect != NULL) {
        effect->update_callback = update_orbit_projectile_trail;
        effect_state = NODE_BODY(effect);
        effect_state->owner = source->owner;

        step_word = size_step << 16;
        part = effect->sprite;
        part->color.c.g = -0x60 - ((step_word >> 16) << 6);
        part->color.c.r = -0x60 - ((step_word >> 16) << 6);
        part->color.c.b = 0xC0;
        part->clut = CLUT_ID(240, 503);
        part->source = &orbit_projectile_trail_commands;

        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        part->tpage_abr |= BLEND_ADD;
        part->flags |= SPRITE_OWN_CLUT;

        random_value = rand();
        part->angle_z = random_value % 0x1000;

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
void burst_orbit_projectile(OrbitProjectileBody *projectile, ObjectPosition *position, SpriteFrameState *visual) {
    s16 azimuth;
    s16 polar_angle;
    s32 radial_x;
    s32 radial_y;
    s32 rotation_rand;
    s32 polar_rand;
    s32 azimuth_rand;
    s32 node_index;
    s32 azimuth_biased;
    s32 rotation_quotient;
    s32 polar_quotient;
    ObjectNodeHeader *node;

    for (node_index = 0; node_index < 3; node_index++) {
        node = projectile->slots[node_index];
        if (node != NULL) {
            /* BYTES: |= on both flag words in turn reads the shared word only after the node word is stored. */
            s32 pending = object_flag_block.flags;

            node->flags |= NODE_REMOVE;
            object_flag_block.flags = pending | OBJECT_REMOVE_PENDING;
        }
    }
    select_record_entry_and_value(visual, rising_sprite_entries, 0);
    visual->color.c.r = visual->color.c.g = visual->color.c.b = 0xC0;
    visual->scale_x = visual->scale_y = ONE / 2;
    visual->flags = visual->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    visual->tpage_abr |= BLEND_ADD;
    rotation_quotient = rand();
    rotation_rand = rotation_quotient;
    if (rotation_rand < 0) {
        rotation_quotient = rotation_rand + 0xFFF;
    }
    rotation_quotient >>= 0xC;
    visual->angle_z = rotation_rand - (rotation_quotient << 0xC);
    polar_rand = rand();
    polar_quotient = polar_rand;
    polar_quotient = polar_rand / 4096;
    polar_angle = (polar_rand % 4096);
    azimuth_rand = rand();
    azimuth_biased = azimuth_rand;
    azimuth = (azimuth_rand % 4096);
    radial_x = rsin(polar_angle);
    position->x.v += (radial_x >> 4) * (rsin(azimuth) >> 4) * 0x10;
    radial_y = rsin(polar_angle);
    position->y.v += (radial_y >> 4) * (rcos(azimuth) >> 4) * 0x10;
    position->z.v += (rcos(polar_angle) >> 4) << 0xC;
    create_rotating_particle_sprite(projectile, position);
}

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
    s16 past_target;
    u16 size;
    u8 intensity;
    TargetedDamageSpell *object;
    ObjectFlagBlock *global_flags;
    s16 state;

    object = motion->owner;
    object->active_child_count++;
    state = motion->phase;
    switch (state) {
    case 0:
        sprite->angle_z += 0x200;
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
        state = motion->negative_x;
        next_x = current_x + direction_scale * 0x1C;
        if (state != 0) {
            target_x = position->velocity_x.v;
            past_target = target_x < current_x;
        } else {
            target_x = position->velocity_x.v;
            past_target = current_x < target_x;
        }
        if (past_target) {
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
    case 1:
        if (sprite->color.c.r != 0) {
            intensity = sprite->color.c.b - 0x20;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
        }
        size = sprite->scale_y + 0x400;
        sprite->scale_x = sprite->scale_y = size;
        advance_sprite_animation_and_textures(sprite);
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            object = motion->owner;
            object->completed_a++;
            global_flags = &object_flag_block;
            NODE_HEADER(motion)->flags |= NODE_REMOVE;
            global_flags->flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}

/* Creates a sprite aimed from the supplied position toward the owner's saved coordinates and adds
   three trail sprites. */
void *create_orbit_projectile(AttachedRandomAngleEffectBody *owner, ObjectPosition *start_pos) {
    ObjectNodeHeader *owner_node;
    ObjectNodeHeader *effect;
    OrbitProjectileBody *state;
    SpriteFrameState *render;
    ObjectPosition *endpoints;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 slot_index;
    s32 random_angle;

    owner_node = NODE_HEADER(owner);
    effect = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner_node->next);
    if (effect != 0) {
        effect->update_callback = update_orbit_projectile;
        state = NODE_BODY(effect);
        state->owner = owner->owner;
        state->phase = 0;

        render = effect->sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->clut = CLUT_ID(240, 503);
        render->source = orbit_projectile_sprite_source;
        render->flags |= SPRITE_OWN_CLUT;

        random_angle = rand();
        render->angle_z = random_angle % 0x1000;
        render->scale_x = render->scale_y = 0x400;

        register_node(effect, project_sprite_chain);

        endpoints = effect->position;
        *endpoints = *start_pos;
        endpoints->velocity_x.v = owner->target_x;
        endpoints->velocity_y.v = owner->target_y;
        endpoints->velocity_z.v = owner->target_z;

        dx = owner->target_x - start_pos->x.v;
        dy = owner->target_y - start_pos->y.v;
        dz = owner->target_z - start_pos->z.v;

        state->polar_angle = ratan2(
            SquareRoot12((((dx >> 12) * (dx >> 12)) +
                           ((dy >> 12) * (dy >> 12))) << 4),
            dz >> 4);
        state->azimuth = ratan2(dx >> 4, dy >> 4);

        if (dx < 0) {
            state->negative_x = 1;
        }

        for (slot_index = 0; slot_index < 3; slot_index++) {
            state->slots[slot_index] = create_orbit_projectile_trail(state, endpoints, slot_index);
        }

        return effect;
    }
    return 0;
}

/* Grows and brightens an orbiting sprite, waits for its indexed delay, then replaces it with a
   directed effect. */
void update_growing_orbit_sprite(AttachedRandomAngleEffectBody *effect, ObjectPosition *transform, SpriteFrameState *visual) {
    s32 scale;
    u8 brightness;
    u16 radius;

    effect->owner->active_child_count++;
    advance_sprite_animation_and_textures(visual);
    effect->timer++;
    visual->angle_z += 0x200;

    switch (effect->phase) {
    case 0:
        if (effect->timer & 1) {
            radius = effect->radius + 2;
        } else {
            radius = effect->radius + 1;
        }
        effect->radius = radius;
        brightness = visual->color.c.b + 3;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = brightness;
        scale = effect->timer << 5;
        visual->scale_x = visual->scale_y = scale;
        transform->z.w.i -= 2;
    /* fallthrough */
    case 1:
        if (effect->timer >= 0x20) {
            effect->timer = 0;
            effect->phase++;
        }
        break;
    case 2:
        if (effect->timer >=
            effect->launch_delay) {
            create_orbit_projectile(effect, transform);
            NODE_MARK_REMOVE(effect);
            return;
        }
        break;
    }

    transform->x.w.i = transform->velocity_x.w.i
        + (((rcos(effect->orbit_angle) >> 4) * effect->radius)
           >> 8);
    transform->y.w.i = transform->velocity_y.w.i
        + (((rsin(effect->orbit_angle) >> 4) * effect->radius)
           >> 8);
}

/* Creates a randomly rotated attached sprite with copied motion and staggered phase and timing from
   its index. */
void * create_growing_orbit_sprite(void *object, ObjectPosition *src_transform, s16 effect_index) {
    ObjectNodeHeader *owner_node;
    s32 first_word;
    s32 second_word;
    s32 random_value;
    s32 adjusted_random;
    AttachedRandomAngleEffectBody *state;
    ObjectPosition *transform;
    ObjectNodeHeader *effect;
    owner_node = NODE_HEADER(object);
    effect = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner_node->next);
    if (effect != NULL) {
        SpriteFrameState *animated;
        SpriteFrameState *sprite;
        state = NODE_BODY(effect);
        effect->update_callback = &update_growing_orbit_sprite;
        state->owner = object;
        state->launch_delay = effect_index * 7;
        state->phase = 0;
        state->timer = 0;
        state->radius = 0;
        state->orbit_angle = effect_index * 0x600;
        state->target_x = src_transform->velocity_x.v;
        state->target_y = src_transform->velocity_y.v;
        state->target_z = src_transform->velocity_z.v;
        /* The local object is used again for the sprite on purpose, to match the original. */
        object = effect->sprite;
        sprite = object;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x20;
        sprite->clut = CLUT_ID(240, 503);
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, shared_effect_sprite_entries, 0);
        adjusted_random = rand();
        random_value = adjusted_random;
        if (random_value < 0) {
            adjusted_random = random_value + 0xFFF;
        }
        animated = object;
        animated->angle_z = random_value % 4096;
        animated->scale_x = animated->scale_y = 0x400;
        register_node(effect, project_sprite_chain);
        transform = effect->position;
        *transform = *src_transform;
        first_word = transform->x.v;
        second_word = transform->y.v;
        transform->velocity_x.v = first_word;
        transform->velocity_y.v = second_word;
        return effect;
    }
    return 0;
}

/* spell.phase of the spell that moves the view. */
enum ViewShiftSpellPhase {
    VIEW_SHIFT_SPELL_BEGIN = 0, /* start the move of the view */
    VIEW_SHIFT_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then look for the target */
    VIEW_SHIFT_SPELL_LAUNCH = 2, /* move ahead for nine ticks, slower and slower; create eight sprites at tick 5 */
    VIEW_SHIFT_SPELL_RISE = 3, /* rise; after 60 ticks cover the screen and aim */
    VIEW_SHIFT_SPELL_FLY = 4, /* fly to the target for 32 ticks */
    VIEW_SHIFT_SPELL_HIT = 5, /* wait for all eight sprites, then do the damage */
    VIEW_SHIFT_SPELL_WAIT_PARTS = 6, /* wait until no part is left, then remove */
};

/* Stages an effect's launch and particle burst, moves it to the target, and applies damage after child
   completion. */
void launch_effect_to_target_and_apply_damage(TargetedDamageSpell *action, ObjectPosition *motion, SpriteFrameState *visual)
{
    ActorRecord *actor;
    ActorRecord *target;
    ObjectNodeHeader *node;
    ObjectPosition *target_motion;
    ObjectPosition *actor_motion;
    SpriteFrameState *actor_visual;
    SpriteFrameState *scan_visual;
    ObjectPosition destination;
    SVECTOR offset;
    s16 dest_tile_y;
    s16 tile_x, tile_y;
    s32 steps;
    s16 height;
    s16 dest_tile_x;

    action->ticks++;
    actor = action->spell.caster;
    switch (action->spell.phase) {
    case VIEW_SHIFT_SPELL_BEGIN:
        action->ticks = 0;
        action->completed_a = 0;
        action->completed_b = 0;
        action->spell.phase++;
        action->direction = FACING_DIRECTION(actor->facing);
        visual->color.word = COLOR_NEUTRAL;
        begin_view_parameter_transition(NODE_HEADER(actor), motion, 8, 0x300);
        /* The initial movement work is shared with phase 1. */
    /* fallthrough */
    case VIEW_SHIFT_SPELL_AT_CASTER:
        node = NODE_HEADER(actor);
        actor_visual = node->sprite;
        if (!resolve_record_orientation_or_fallback(actor_visual->source, actor_visual, &offset, 0)) {
            if (!( node->sprite->flags & SPRITE_OFFSCREEN))
                break;
        }
        actor_motion = node->position;
        motion->x.w.i = actor_motion->x.w.i;
        motion->y.w.i = actor_motion->y.w.i;
        motion->z.w.i = actor_motion->z.w.i;
        if (!(node->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += offset.vx;
            motion->y.w.i += offset.vy;
            motion->z.w.i += offset.vz;
        } else {
            motion->z.w.i -= 0x40;
        }
        if (!(*action->spell.context & 0x80))
            break;
        steps = 0;
        target = actor->target;
        if (target) {
            target_motion = NODE_HEADER(target)->position;
            motion->velocity_x.v = target_motion->x.v;
            motion->velocity_y.v = target_motion->y.v;
            motion->velocity_z.v = target_motion->z.v - (entity_height_offsets[actor->target->species] << 15);
        } else {
            scan_visual = node->sprite;
            tile_x = scan_visual->tile_x;
            tile_y = scan_visual->tile_y;
            dest_tile_x = tile_x;
            dest_tile_y = tile_y;
            do {
                if (check_layer_offset_height(tile_origin(tile_x), tile_origin(tile_y),
                    actor->ground_height, action->direction << DIRECTION_SHIFT))
                    break;
                height = sample_terrain_surface_height(tile_center(tile_x + dir_step_x[action->direction]),
                    tile_center(tile_y + dir_step_y[action->direction]),
                                     actor->ground_height - HEIGHT_STEP);
                if (height > TERRAIN_NO_FLOOR || (s16)(height - actor->ground_height) < -0x3F)
                    break;
                steps++;
                tile_x += dir_step_x[action->direction];
                tile_y += dir_step_y[action->direction];
                dest_tile_y = tile_y;
                dest_tile_x = tile_x;
            } while (steps < 8);
            target_motion = &destination;
            target_motion->x.w.i = (dest_tile_x * TILE_SIZE) + ((dir_step_x[action->direction] + 1) * (TILE_SIZE / 2));
            target_motion->y.w.i = (dest_tile_y * TILE_SIZE) + ((dir_step_y[action->direction] + 1) * (TILE_SIZE / 2));
            target_motion->z.w.i = motion->z.w.i;
            motion->velocity_x.v = target_motion->x.v;
            motion->velocity_y.v = target_motion->y.v;
            motion->velocity_z.v = motion->z.v - 0x200000;
        }
        create_blue_decelerating_sprite(action, motion, actor);
        action->ticks = 0;
        action->spell.phase++;
        break;
    case VIEW_SHIFT_SPELL_LAUNCH:
        motion->x.v += ((rcos(actor->facing) >> 4) * (8 - action->ticks)) << 8;
        motion->y.v += ((rsin(actor->facing) >> 4) * (8 - action->ticks)) << 8;
        motion->z.v -= 0x20000;
        if (action->ticks == 5) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            for (steps = 0; steps < 8; steps++)
                create_growing_orbit_sprite(action, motion, steps);
        }
        if (action->ticks >= 9) {
            action->ticks = 0;
            action->spell.phase++;
            break;
        }
        action->active_child_count = 0;
        return;
    case VIEW_SHIFT_SPELL_RISE:
        if (action->ticks < 0xD)
            motion->z.v -= 0x20000;
        if (action->ticks < 0x3C)
            break;
        create_translucent_screen_quad(action);
        target = actor->target;
        if (target) {
            target_motion = NODE_HEADER(target)->position;
            motion->velocity_x.v = (target_motion->x.v - motion->x.v) / 32;
            motion->velocity_y.v = (target_motion->y.v - motion->y.v) / 32;
            motion->velocity_z.v = (target_motion->z.v -
                (entity_height_offsets[actor->target->species] << 15) - motion->z.v) / 32;
        } else {
            motion->velocity_x.v = (motion->velocity_x.v - motion->x.v) / 32;
            motion->velocity_y.v = (motion->velocity_y.v - motion->y.v) / 32;
            motion->velocity_z.v = (motion->velocity_z.v - motion->z.v) / 32;
        }
        action->ticks = 0;
        action->spell.phase++;
        break;
    case VIEW_SHIFT_SPELL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (action->ticks >= 0x20) {
            action->ticks = 0;
            action->spell.phase++;
            break;
        }
        action->active_child_count = 0;
        return;
    case VIEW_SHIFT_SPELL_HIT:
        if (action->completed_a < 8 || action->completed_b < 8)
            break;
        if (actor->target)
            apply_attack_power_and_element_effects(actor->target, 0x18, action->spell.variant, 2,
                         action->direction << DIRECTION_SHIFT, actor, 1);
        action->ticks = 0;
        action->spell.phase++;
        break;
    case VIEW_SHIFT_SPELL_WAIT_PARTS:
        if (!action->active_child_count) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(action);
        }
        break;
    }
    action->active_child_count = 0;
}
