#include "common.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_status.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/travel.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/system.h"

/* The spell Deoforth: a sprite flies to the target and gives it a random amount of HP. The other routines are the
 * copies and the sprites it leaves on its way. */

#define BURST_PALETTE_COUNT 4

#define SET_DEOFORTH_DURATION(ticks, delta, axis) { \
    (ticks) = (delta).vx; \
    for ((axis) = 1; (axis) < 3; (axis)++) { \
        if ((&(delta).vx)[(axis)] > (ticks)) { \
            (ticks) = (&(delta).vx)[(axis)]; \
        } \
    } \
    (ticks) = (ticks) >> 4; \
    if ((ticks) == 0) { \
        (ticks) = 1; \
    } \
}

enum {
    MOTION_COPY_USE_BASE = 0,
    MOTION_COPY_USE_LEFT = 1,
    MOTION_COPY_USE_MIDDLE = 2,
    MOTION_COPY_USE_RIGHT = 3
};

enum {
    COLOR_BURST_GROW_AND_MOVE = 0,
    COLOR_BURST_PAUSE = 1,
    COLOR_BURST_EMIT = 2,
    COLOR_BURST_FINISH_ANIMATION = 3
};

/* spell.phase of the spell that gives its target HP. */
enum HealSpellPhase {
    HEAL_SPELL_BEGIN = 0, /* set colour and direction */
    HEAL_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim and create the sprite that flies */
    HEAL_SPELL_FLY = 2, /* fly to the target */
    HEAL_SPELL_ARRIVE = 3, /* wait twelve ticks, then create the copy */
    HEAL_SPELL_HEAL = 4, /* wait 49 ticks, then give HP */
    HEAL_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
    HEAL_SPELL_FLY_ASTRAY = 6, /* without a target, fly up to eight tiles ahead */
};

/* The entry pointer, the first word of the bank. */
void (*const deoforth_entry)(DirectedMovementSpell *, ObjectPosition *, SpriteFrameState *) = update_deoforth_spell;

/* Heals the target by a random amount from the given value, half more when its HP is odd, unless a mirror or shield
 * catches the spell. */
static void apply_large_random_wind_hp_gain(ActorRecord *target, s32 variant, ActorRecord *source) {
    s32 gain_or_flags;
    s32 adjusted_amount;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WIND, source) == 0) {
        gain_or_flags = get_random_scaled_value(variant & 0xFF) + 0x10;
        adjusted_amount = gain_or_flags;
        if (target->creature.hp & 1) {
            adjusted_amount = gain_or_flags + ((s16)gain_or_flags >> 1);
        }
        target->creature.hp_delta += adjusted_amount;
        cap_hp_delta_at_max_hp(target);
        gain_or_flags = POPUP_FLASHING | POPUP_PALETTE_HEAL_OR_EGG;
        create_actor_value_popup(gain_or_flags, target, target->creature.hp_delta, POPUP_SHRINK_OUT);
        apply_actor_hp_delta(target);
    }
}

/* Advance the object timer, update intensity and cycling values, and mark completion at 48 ticks. */
static void update_fading_intensity_effect(MotionCopyQuadBody *obj) {
    s16 timer;

    obj->owner->child_updates++;
    obj->timer++;
    timer = obj->timer;

    if (timer >= 48) {
        NODE_MARK_REMOVE(obj);
        return;
    }

    if (timer < 16) {
        obj->intensity = (u8)obj->timer * 8;
    } else if (timer < 32) {
        obj->intensity = COLOR_NEUTRAL_LEVEL;
    } else {
        obj->intensity = -0x80 - ((timer - 32) * 8);
    }

    switch (obj->timer % RAMP_CLUT_PALETTE_COUNT) {
    case MOTION_COPY_USE_BASE:
        obj->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        break;
    case MOTION_COPY_USE_LEFT:
        obj->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        break;
    case MOTION_COPY_USE_MIDDLE:
        obj->clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
        break;
    case MOTION_COPY_USE_RIGHT:
        obj->clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
        break;
    }
}

/* Builds and queues a shaded textured quad with texture-window commands. */
static s32 draw_shaded_textured_quad(MotionCopyQuadBody *quad, ObjectPosition *position,
                                     struct SpriteFrameState *unused_sprite) {
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    s32 angle;
    s32 axis_offset;
    s16 texture_v;
    s32 vertex_coord;
    POLY_GT4 *poly;
    RECT texture_window;
    u32 ot_index;
    s32 tex_depth;
    s32 blend_mode;
    s32 page_x;

    angle = g_game_work.view.camera_rotation.parts.viewAngle;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    axis_offset = ((rcos(angle) >> 4) * 36) >> 8;
    vertex_coord = (u16)position->x.w.i - axis_offset;
    scratch->vertices[0].vx = scratch->vertices[2].vx = vertex_coord;
    vertex_coord = (u16)position->x.w.i + axis_offset;
    scratch->vertices[1].vx = scratch->vertices[3].vx = vertex_coord;
    axis_offset = ((rsin(angle) >> 4) * 36) >> 8;
    vertex_coord = (u16)position->y.w.i + axis_offset;
    scratch->vertices[0].vy = scratch->vertices[2].vy = vertex_coord;
    vertex_coord = (u16)position->y.w.i - axis_offset;
    scratch->vertices[1].vy = scratch->vertices[3].vy = vertex_coord;
    vertex_coord = (u16)position->z.w.i - 128;
    scratch->vertices[0].vz = scratch->vertices[1].vz = vertex_coord;
    vertex_coord = (u16)position->z.w.i;
    scratch->vertices[2].vz = vertex_coord;
    scratch->vertices[3].vz = vertex_coord;
    poly = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = poly + 1;
    setlen(poly, GPU_POLY_GT4_LENGTH);
    poly->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
    poly->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 640, 256);
    poly->clut = quad->clut;
    poly->r0 = 0;
    poly->g0 = 0;
    poly->b0 = 0;
    poly->r1 = 0;
    poly->g1 = 0;
    poly->b1 = 0;
    poly->r2 = quad->intensity;
    poly->g2 = quad->intensity;
    poly->b2 = quad->intensity;
    poly->r3 = quad->intensity;
    poly->g3 = quad->intensity;
    poly->b3 = quad->intensity;
    texture_v = (quad->timer % 4) << 3;
    poly->u0 = 0;
    poly->v0 = texture_v;
    poly->u1 = 63;
    poly->v1 = texture_v;
    poly->u2 = 63;
    poly->v2 = texture_v + 63;
    poly->u3 = 0;
    poly->v3 = texture_v + 63;
    ot_index = RotAverage4(
        &scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
        &scratch->screen[0].word, &scratch->screen[1].word,
        &scratch->screen[2].word, &scratch->screen[3].word,
        &scratch->depth_cue, &scratch->gte_flag);
    scratch->ot_index = ot_index;
    poly->x0 = scratch->screen[0].parts.x;
    poly->y0 = scratch->screen[0].parts.y;
    poly->x1 = scratch->screen[1].parts.x;
    poly->y1 = scratch->screen[1].parts.y;
    poly->x2 = scratch->screen[2].parts.x;
    poly->y2 = scratch->screen[2].parts.y;
    poly->x3 = scratch->screen[3].parts.x;
    poly->y3 = scratch->screen[3].parts.y;
    if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
        DR_MODE *draw_mode;
        DR_MODE *draw_mode_2;
        s32 reset_depth;
        s32 reset_blend;
        s32 reset_page_y;
        reset_depth = TEXTURE_4BIT;
        reset_blend = BLEND_RATE_ADD;
        reset_page_y = 256;
        texture_window.x = texture_window.y = 0;
        texture_window.h = 255;
        texture_window.w = 255;
        draw_mode = g_game_work.draw_buffer->packetCursor;
        g_game_work.draw_buffer->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 0, GPU_DITHER_OFF,
                    GetTPage(reset_depth, reset_blend, 640, reset_page_y) & 0xFFFF,
                    &texture_window);
        tex_depth = TEXTURE_4BIT;
        blend_mode = BLEND_RATE_ADD;
        page_x = 640;
        addPrim(&scratch->ordering_table[scratch->ot_index], draw_mode);
        addPrim(&scratch->ordering_table[scratch->ot_index], poly);
        texture_window.y = 128;
        texture_window.x = 0;
        texture_window.h = 64;
        texture_window.w = 64;
        draw_mode_2 = g_game_work.draw_buffer->packetCursor;
        g_game_work.draw_buffer->packetCursor = draw_mode_2 + 1;
        SetDrawMode(draw_mode_2, 0, GPU_DITHER_OFF,
                    GetTPage(tex_depth, blend_mode, page_x, 256) & 0xFFFF, &texture_window);
        addPrim(&scratch->ordering_table[scratch->ot_index], draw_mode_2);
    }
    return 0;
}

/* Allocate and initialize a node with the directed spell and its motion. */
static void *create_motion_copy_sprite(DirectedMovementSpell *owner, ObjectPosition *origin) {
    ObjectNodeHeader *node;
    MotionCopyQuadBody *quad;
    SpriteFrameState *display;
    ObjectPosition *position;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {

        node->update_callback = update_fading_intensity_effect;
        register_node(node, draw_shaded_textured_quad);
        quad = NODE_BODY(node);
        quad->owner = owner;
        quad->timer = 0;
        quad->unk_06 = 0;
        quad->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        quad->intensity = 0;

        display = node->sprite;
        display->scale_x = display->scale_y = ONE;

        position = node->position;
        *position = *origin;
        return node;
    }
    return NULL;
}

/* Advance the rising sprite until its animation finishes. */
static void update_vertical_drift_effect(VerticalDriftBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    body->owner->child_updates++;
    body->age++;
    position->z.v += WORLD_UNITS(-10);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates an effect with a selected appearance, random rotation, and a directional offset. */
static void *create_random_rotation_effect(ColorCyclingBurstEffect *source, ObjectPosition *origin, s16 angle) {
    s16 variant;
    s16 offset_angle;
    ObjectNodeHeader *effect;
    SpriteFrameState *sprite;
    s16 radius;
    VerticalDriftBody *effect_state;
    ObjectPosition *position;

    offset_angle = angle;
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = update_vertical_drift_effect;
        effect_state = NODE_BODY(effect);
        effect_state->owner = source->owner;
        effect_state->age = 0;
        effect_state->unk_06 = 0;

        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_OWN_CLUT;

        variant = source->color_step % BURST_PALETTE_COUNT;

        switch (variant) {
        case 0:
            sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
            break;
        case 1:
            sprite->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
            break;
        case 2:
            sprite->clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
            break;
        case 3:
            sprite->clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
            break;
        }
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
        sprite->angle_z = rand() % ANGLE_FULL_TURN;
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(effect, project_sprite_chain);

        position = effect->position;
        *position = *origin;

        radius = rand() % 17 + 32;
        position->x.v += ((rsin(offset_angle) >> 4) * radius) << 8;
        position->y.v += ((rcos(offset_angle) >> 4) * radius) << 8;
        return effect;
    }
    return NULL;
}

/* Updates effect motion and fading, marking completion when the timer expires. */
static void update_fading_drift_effect(DimmedCopyBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 color;

    body->owner->child_updates += 1;
    body->elapsed_ticks += 1;
    sprite->angle_z += 0x480;
    position->z.v += WORLD_UNITS(-10);
    advance_sprite_animation_and_textures(sprite);

    if (body->elapsed_ticks < 17) {
        color = sprite->color.c.r;
        if (color != 0) {
            sprite->color.c.r = color - 0xC;
        }
        color = sprite->color.c.g;
        if (color != 0) {
            sprite->color.c.g = color - 0xC;
        }
        color = sprite->color.c.b;
        if (color != 0) {
            sprite->color.c.b = color - 0xC;
            return;
        }
        return;
    }

    NODE_MARK_REMOVE(body);
}

/* Creates a see-through quad at the given position, at 5/4 scale, with a sprite's angle and each lit colour channel
 * set to 0xC0. Returns it, or null. */
static ObjectNodeHeader *create_dimmed_copy_effect(ColorCyclingBurstEffect *source, ObjectPosition *origin,
                                                   SpriteFrameState *visual_template) {
    u16 angle;
    s32 (*draw_callback)(void *, struct ObjectPosition *, SpriteFrameState *);
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    DimmedCopyBody *object_state;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = update_fading_drift_effect;
        object_state = NODE_BODY(object);
        object_state->owner = source->owner;
        object_state->elapsed_ticks = 0;
        object_state->unk_06 = 0;
        visual = object->sprite;
        visual->color.word = visual_template->color.word;
        if ((u8)visual->color.word != 0) {
            visual->color.c.r = 0xC0;
        }
        if (visual->color.c.g != 0) {
            visual->color.c.g = 0xC0;
        }
        if (visual->color.c.b != 0) {
            visual->color.c.b = 0xC0;
        }
        visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        visual->tpage_abr |= BLEND_ADD_QUARTER;
        select_record_entry_and_value(visual, item_projectile_frames, 0);
        draw_callback = draw_linked_sprites_clipped;
        angle = visual_template->angle_z;
        visual->scale_x = visual->scale_y = ONE * 5 / 4;
        visual->angle_z = angle;
        register_node(object, draw_callback);
        *object->position = *origin;
        return object;
    }
    return NULL;
}

/* Update the effect's color, rotation, growth, motion, and phase transitions. */
static void animate_color_cycling_sprite_burst(ColorCyclingBurstEffect *effect, struct ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    s16 scale;
    s32 color_bits;
    s16 color_cycle;
    s16 angle;
    s16 next_color_step;
    s16 phase;
    s32 color_bias;
    s16 half_color;
    s16 channel_bit;
    s32 velocity_y;
    s32 velocity_z;
    s32 opposite_angle;
    s32 position_x;
    s32 velocity_x;
    s32 opposite_bias;
    s32 roll;
    u16 wait_phase;

    effect->owner->child_updates++;
    next_color_step = effect->color_step + 1;
    color_cycle = next_color_step;
    effect->elapsed_ticks++;
    effect->color_step = next_color_step;
    color_cycle = (color_cycle % 7) + 1;
    advance_sprite_animation_and_textures(sprite);
    color_bits = color_cycle;
    color_bias = color_bits;
    sprite->angle_z += 0x300;
    if (color_bits < 0) {
        color_bias = color_bits + 3;
    }
    half_color = color_bits / 2;
    sprite->color.c.r = (color_bias >> 2) << 7;
    channel_bit = half_color % 2;
    sprite->color.c.g = channel_bit * COLOR_NEUTRAL_LEVEL;
    channel_bit = color_bits % 2;
    sprite->color.c.b = channel_bit * COLOR_NEUTRAL_LEVEL;
    phase = effect->phase;
    wait_phase = effect->phase;
    switch (phase) {
    case COLOR_BURST_GROW_AND_MOVE:
        scale = (0x1400 / effect->duration) * effect->elapsed_ticks;
        sprite->scale_x = sprite->scale_y = scale;
        position_x = position->x.v;
        velocity_x = position->velocity_x.v;
        velocity_y = position->velocity_y.v;
        velocity_z = position->velocity_z.v;
        position->x.v = position_x + velocity_x;
        position->y.v += velocity_y;
        position->z.v += velocity_z;
        if (effect->elapsed_ticks < effect->duration) {
            return;
        }
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;
    case COLOR_BURST_PAUSE:
        if (effect->elapsed_ticks < 12) {
            return;
        }
        effect->phase = wait_phase + 1;
        effect->elapsed_ticks = 0;
        return;
    case COLOR_BURST_EMIT:
        create_dimmed_copy_effect(effect, position, sprite);
        roll = rand();
        angle = roll % ANGLE_FULL_TURN;
        create_random_rotation_effect(effect, position, angle);
        opposite_angle = angle + ANGLE_HALF_TURN;
        opposite_bias = opposite_angle;
        if (opposite_angle < 0) {
            opposite_bias = angle + 0x17FF;
        }
        create_random_rotation_effect(effect, position, opposite_angle - ((opposite_bias >> 12) << 12));
        if (effect->elapsed_ticks < 33) {
            return;
        }
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;
    case COLOR_BURST_FINISH_ANIMATION:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            NODE_MARK_REMOVE(effect);
        }
        return;
    }
}

/* Creates an additive burst sprite for a spell at the origin, with a random color step and rotation and a size set by
 * the spell's duration. */
static ObjectNodeHeader *create_random_variant_effect(DirectedMovementSpell *owner, ObjectPosition *origin) {
    s32 scale;
    s32 variant_random;
    s32 angle_random;
    SpriteFrameState *render_data;
    ColorCyclingBurstEffect *burst;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        burst = NODE_BODY(object);
        object->update_callback = animate_color_cycling_sprite_burst;
        burst->owner = owner;
        burst->phase = 0;
        burst->elapsed_ticks = 0;
        variant_random = rand();
        burst->color_step = variant_random % 7;
        burst->duration = owner->duration;
        render_data = object->sprite;
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_data->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_data->tpage_abr |= BLEND_ADD;
        render_data->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render_data, &random_variant_sprite_entries, 0);
        angle_random = rand();
        render_data->angle_z = angle_random % 0x1000;
        scale = 0x1400 / burst->duration;
        render_data->scale_x = render_data->scale_y = scale;
        register_node(object, draw_linked_sprites_clipped);
        *object->position = *origin;
        return object;
    }
    return NULL;
}

/* Advance effect motion, color, rotation, and size, and flag lifetime expiration. */
static void update_color_cycling_spinning_sprite(ScaledRotationEffectBody *effect, ObjectPosition *position,
                                                 SpriteFrameState *sprite) {
    s16 size;
    s32 color_step;
    s32 color_index;
    s32 quarter_bias;
    s32 half_color;
    s16 frame;
    ObjectFlagBlock *global_flags;

    effect->owner->child_updates++;
    frame = effect->elapsed_ticks;
    frame++;
    color_step = frame;
    effect->elapsed_ticks = frame;
    color_step %= 7;
    color_step += 1;
    advance_sprite_animation_and_textures(sprite);
    color_index = (s16)color_step;
    sprite->angle_z += 0x300;
    quarter_bias = color_index;
    if (color_index < 0) {
        quarter_bias = color_index + 3;
    }
    half_color = (s32)(color_index + ((u32)(color_step << 16) >> 31)) >> 1;
    sprite->color.c.r = (quarter_bias >> 2) << 7;
    sprite->color.c.g =
        (((s16)half_color - (((s32)((s16)half_color + ((u32)(half_color << 16) >> 31)) >> 1) * 2)) << 16) >> 9;
    sprite->color.c.b = ((color_index - (half_color * 2)) << 16) >> 9;
    size = (0x1400 / effect->lifetime) * effect->elapsed_ticks;
    sprite->scale_x = sprite->scale_y = size;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    if (effect->elapsed_ticks > effect->lifetime) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags = &object_flag_block;
        global_flags->flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates an effect with randomized rotation, owner-dependent scale, and copied instance data. */
static ObjectNodeHeader *create_scaled_rotation_effect(DirectedMovementSpell *owner, ObjectPosition *origin) {
    s32 entry_index;
    s32 scale;
    SpriteFrameState *sprite;
    ScaledRotationEffectBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteSourceEntry *sprite_entries;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        sprite_entries = random_variant_sprite_entries;
        effect->update_callback = update_color_cycling_spinning_sprite;
        effect_state->owner = owner;
        effect_state->elapsed_ticks = 0;
        entry_index = 0;
        effect_state->lifetime = owner->duration;

        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, sprite_entries, entry_index);

        sprite->angle_z = rand() % 4096;

        scale = 0x1400 / effect_state->lifetime;
        sprite->scale_x = sprite->scale_y = scale;
        register_node(effect, draw_linked_sprites_clipped);

        position = effect->position;
        *position = *origin;
        return effect;
    }
    return NULL;
}

/* Send Deoforth to the target, create a copy after 12 ticks and attempt to heal 49 ticks later. Without a target,
 * fly ahead and skip healing. */
void update_deoforth_spell(DirectedMovementSpell *action, ObjectPosition *motion, SpriteFrameState *spell_sprite) {
    ObjectNodeHeader *owner_node;
    ActorRecord *owner;
    s32 dispatch_state;
    s32 index;
    s32 next_state;
    ObjectPosition destination;
    SVECTOR offset;
    /* Position and direction entries occupy this register at different times. */
    ObjectPosition *owner_position;
    s16 *step_entry;
    ObjectPosition *position;
    s16 *step_x;
    dispatch_state = action->spell.phase;
    owner = action->spell.caster;
    action->timer++;
    switch (dispatch_state) {
    case HEAL_SPELL_BEGIN:
        action->timer = 0;
        action->spell.phase++;
        action->direction = FACING_DIRECTION(owner->creature.facing);
        spell_sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case HEAL_SPELL_AT_CASTER:
        owner_node = NODE_HEADER(owner);
        if (get_sprite_attachment_offset(owner_node->sprite->source, owner_node->sprite, &offset, 0) == NULL &&
            !(owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }

        owner_position = owner_node->position;
        position = owner_position;
        motion->x.w.i = position->x.w.i;
        motion->y.w.i = position->y.w.i;
        motion->z.w.i = position->z.w.i;

        if (!(owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += offset.vx;
            motion->y.w.i += offset.vy;
            motion->z.w.i += offset.vz;
        } else {
            motion->z.w.i -= 64;
        }

        if (*action->spell.context & ACTION_SPELL_RELEASED) {
            ObjectPosition *target;
            if (owner->creature.target != NULL) {
                s32 x_delta;

                target = NODE_HEADER(owner->creature.target)->position;
                offset.vx = x_delta = abs(target->x.w.i - motion->x.w.i);
                offset.vy = abs(target->y.w.i - motion->y.w.i);
                offset.vz = abs(owner->creature.target->creature.ground_height - motion->z.w.i);

                SET_DEOFORTH_DURATION(action->duration, offset, index);

                motion->velocity_x.v = (target->x.v - motion->x.v) / action->duration;
                motion->velocity_y.v = (target->y.v - motion->y.v) / action->duration;
                motion->velocity_z.v =
                    ((owner->creature.target->creature.ground_height << 16) - motion->z.v) /
                    action->duration;
                create_random_variant_effect(action, motion);
                next_state = (u16)action->spell.phase + 1;
            } else {
                u16 path_x;
                u16 path_y;
                s16 grid_x;
                s16 grid_y;
                u16 last_x;
                u16 saved_y;
                s16 floor_height;
                s32 dest_x;
                s32 dest_y;

                index = 0;
                path_x = owner_node->sprite->tile_x;
                path_y = owner_node->sprite->tile_y;
                last_x = path_x;
                saved_y = path_y;
                while (index < SPELL_ASTRAY_TILE_LIMIT) {
                    grid_x = path_x;
                    grid_y = path_y;
                    if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y),
                                                              owner->creature.ground_height,
                                                              action->direction << DIRECTION_SHIFT) != 0) {
                        break;
                    }
                    step_entry = &dir_step_x[action->direction];
                    step_x = step_entry;
                    floor_height = sample_terrain_surface_height(
                        tile_center(grid_x + *step_x), tile_center(grid_y + *(&dir_step_y[action->direction])),
                        owner->creature.ground_height - HEIGHT_STEP);
                    if (floor_height > TERRAIN_NO_FLOOR ||
                        (s16)(floor_height - owner->creature.ground_height) < -SPELL_ASTRAY_MAX_RISE) {
                        break;
                    }
                    index++;
                    path_x += dir_step_x[action->direction];
                    path_y += dir_step_y[action->direction];
                    saved_y = path_y;
                    last_x = path_x;
                }

                target = &destination;
                dest_x = ((last_x << 16) >> 10) + ((dir_step_x[action->direction] + 1) << 5);
                target->x.w.i = dest_x;
                dest_y = ((saved_y << 16) >> 10) + ((dir_step_y[action->direction] + 1) << 5);
                target->y.w.i = dest_y;
                target->z.w.i = motion->z.w.i + 32;
                offset.vx = abs(target->x.w.i - motion->x.w.i);
                offset.vy = abs(target->y.w.i - motion->y.w.i);
                offset.vz = abs(target->z.w.i - motion->z.w.i);

                SET_DEOFORTH_DURATION(action->duration, offset, index);

                motion->velocity_x.v = (target->x.v - motion->x.v) / action->duration;
                motion->velocity_y.v = (target->y.v - motion->y.v) / action->duration;
                motion->velocity_z.v = (target->z.v - motion->z.v) / action->duration;
                create_scaled_rotation_effect(action, motion);
                next_state = HEAL_SPELL_FLY_ASTRAY;
            }
            action->spell.phase = next_state;
            action->timer = 0;
        }
        break;

    case HEAL_SPELL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (action->timer >= action->duration) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case HEAL_SPELL_ARRIVE:
        if (action->timer >= 12) {
            create_motion_copy_sprite(action, motion);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case HEAL_SPELL_HEAL:
        if (action->timer >= 49) {
            apply_large_random_wind_hp_gain(owner->creature.target, action->spell.variant, owner);
            action->timer = 0;
            action->spell.phase++;
        }
        break;

    case HEAL_SPELL_WAIT_PARTS:
        if (action->child_updates == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(action);
        }
        break;

    case HEAL_SPELL_FLY_ASTRAY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (action->timer >= action->duration) {
            action->spell.phase = HEAL_SPELL_WAIT_PARTS;
            action->timer = 0;
        }
    }
    action->child_updates = 0;
}
