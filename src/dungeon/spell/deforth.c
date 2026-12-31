#include "common.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "engine/scene.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/flash_entries.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/travel.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/spell/deaforth.h"
#include "dungeon/system.h"

/* The spell Deforth: a sprite flies to the target and fills up its HP. The other routines are the glow, the flashes and
 * the sparks around it. */

#define BLACK_GLOW_CORNER(poly, n) {                                         \
    (poly)->r##n = 0;                                                        \
    (poly)->g##n = 0;                                                        \
    (poly)->b##n = 0;                                                        \
}

#define SET_GLOW_QUADRANT(v, centre, outer_x, outer_y, outer_z) {            \
    u16 coord;                                                               \
                                                                             \
    coord = (centre)->x.w.i;                                                 \
    (v)[0].vx = (v)[2].vx = coord;                                           \
    coord = (outer_x);                                                       \
    (v)[1].vx = (v)[3].vx = coord;                                           \
    coord = (centre)->y.w.i;                                                 \
    (v)[0].vy = (v)[2].vy = coord;                                           \
    coord = (outer_y);                                                       \
    (v)[1].vy = (v)[3].vy = coord;                                           \
    coord = (centre)->z.w.i;                                                 \
    (v)[0].vz = (v)[1].vz = coord;                                           \
    coord = (outer_z);                                                       \
    (v)[2].vz = (v)[3].vz = coord;                                           \
}

#define COPY_GLOW_POINT(poly, points, n) {                                   \
    (poly)->x##n = (points)[n].parts.x;                                      \
    (poly)->y##n = (points)[n].parts.y;                                      \
}

#define BUILD_GLOW_MODE(state, mode, window, size, depth, blend) {                \
    GpuContext *buffer = (state)->draw_buffer;                                    \
                                                                                  \
    (window).h = (size);                                                          \
    (window).w = (size);                                                          \
    (mode) = buffer->packetCursor;                                                \
    buffer->packetCursor = (mode) + 1;                                            \
    SetDrawMode(mode, 0, GPU_DITHER_OFF,                                          \
                GetTPage((depth), (blend), GLOW_PAGE_X, GLOW_PAGE_Y), &(window)); \
}

#define SET_DEFORTH_DURATION(spell, offset, axis) \
    { \
        (spell)->duration = (offset).vx; \
        for ((axis) = 1; (axis) < 3; (axis)++) { \
            if ((&(offset).vx)[axis] > (spell)->duration) { \
                (spell)->duration = (&(offset).vx)[axis]; \
            } \
        } \
        (spell)->duration >>= 4; \
        if ((spell)->duration == 0) { \
            (spell)->duration = 1; \
        } \
    }

enum {
    CYCLING_SPRITE_FLY = 0,
    CYCLING_SPRITE_SHRINK = 1,
    CYCLING_SPRITE_EMIT = 2
};

/* spell.phase of the healing spell. */
enum FacingTravelSpellPhase {
    FACING_TRAVEL_BEGIN = 0, /* set the ticks */
    FACING_TRAVEL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim and create the sprite that flies */
    FACING_TRAVEL_FLY = 2, /* fly to the target */
    FACING_TRAVEL_ARRIVE = 3, /* wait 16 ticks */
    FACING_TRAVEL_HEAL = 4, /* wait 48 ticks, then raise the HP of the target */
    FACING_TRAVEL_WAIT_PARTS = 5, /* wait until no part was updated, then remove */
    FACING_TRAVEL_FLY_ASTRAY = 6, /* without a target, fly ahead */
};

/* The entry pointer, the first word of the bank. */
void (*const deforth_entry)(FacingTravelSpell *, ObjectPosition *, SpriteFrameState *) = update_deforth_spell;

/* Heals the target completely (the cap brings the 512 HP down to what is missing) and shows the amount, unless a
 * mirror status or shield of the target catches the spell. */
static void add_hp_delta_and_show_popup(ActorRecord *target, s32 unused, ActorRecord *source) {
    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WATER, source) == 0) {
        target->creature.hp_delta += 0x200;
        cap_hp_delta_at_max_hp(target);
        create_actor_value_popup(POPUP_FLASHING | POPUP_PALETTE_HEAL_OR_EGG, target, target->creature.hp_delta,
                                 POPUP_SHRINK_OUT);
        apply_actor_hp_delta(target);
    }
}

/* Grow the glow for 32 ticks, then shrink it for 32. Fade it in and out while cycling four palettes. */
static void update_ramping_color_effect(OffsetColorEffectBody *effect, ObjectPosition *unused_position,
                                        SpriteFrameState *unused_sprite) {
    s16 elapsed_ticks;
    s16 clut_phase;
    s32 clut;
    s32 scaled_step;
    s16 tick;
    s32 ticks;
    u32 extent;
    u32 product;

    effect->owner->child_updates++;
    tick = ++effect->elapsed_ticks;
    ticks = tick;
    scaled_step = effect->max_extent << 11;
    if (ticks >= 32) {
        product = (64 - ticks) * scaled_step;
        extent = product >> 16;
    } else {
        product = ticks * scaled_step;
        extent = product >> 16;
    }

    effect->extent = extent;
    elapsed_ticks = effect->elapsed_ticks;
    if (elapsed_ticks >= 64) {
        NODE_MARK_REMOVE(effect);
        return;
    }
    if (elapsed_ticks < 16) {
        effect->brightness = effect->elapsed_ticks << 3;
    } else if (elapsed_ticks < 48) {
        effect->brightness = COLOR_NEUTRAL_LEVEL;
    } else {
        effect->brightness = -0x80 - ((elapsed_ticks - 48) * 8);
    }

    clut_phase = effect->elapsed_ticks % RAMP_CLUT_PALETTE_COUNT;
    switch (clut_phase) {
    case 0:
        clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        break;
    case 1:
        clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        break;
    case 2:
        clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
        break;
    case 3:
        clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
        break;
    default:
        return;
    }
    effect->clut = clut;
}

/* Draw the glow, while it grows and shrinks, as four camera-facing quads lit at their shared centre. */
static s32 draw_four_shaded_quads(OffsetColorEffectBody *effect, ObjectPosition *position,
                                  SpriteFrameState *unused_sprite) {
    ProjectedQuadScratch *scratch;
    POLY_GT4 *packet;
    DR_MODE *restore_mode;
    DR_MODE *tile_mode;
    GpuContext *render_ctx;
    GameWork *render_state;
    u32 y_extent;
    u32 x_extent;
    u32 depth;
    s32 quad_index;
    s32 angle;
    u16 texture_v;
    RECT tile_window;
    RECT full_window;

    render_state = &g_game_work;
    scratch = PROJECTED_QUAD_SCRATCH;
    angle = render_state->view.camera_rotation.parts.viewAngle;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    x_extent = (u32)((rcos(angle) >> 4) * (s16)effect->extent) >> 8;
    y_extent = (u32)((rsin(angle) >> 4) * (s16)effect->extent) >> 8;
    texture_v = (effect->elapsed_ticks % GLOW_FRAMES) << GLOW_V_SHIFT;

    quad_index = GLOW_LOWER_RIGHT;
    do {
        render_ctx = render_state->draw_buffer;
        packet = render_ctx->packetCursor;
        render_ctx->packetCursor = packet + 1;

        setlen(packet, GPU_POLY_GT4_LENGTH);
        packet->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
        packet->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, GLOW_PAGE_X, GLOW_PAGE_Y);
        packet->clut = effect->clut;
        packet->u0 = 0;
        packet->v0 = texture_v;
        packet->u1 = GLOW_LAST_TEXEL;
        packet->v1 = texture_v;
        packet->u2 = GLOW_LAST_TEXEL;
        packet->v2 = texture_v + GLOW_LAST_TEXEL;
        packet->v3 = texture_v + GLOW_LAST_TEXEL;
        packet->u3 = 0;

        packet->r0 = effect->brightness;
        packet->g0 = effect->brightness;
        packet->b0 = effect->brightness;
        BLACK_GLOW_CORNER(packet, 1);
        BLACK_GLOW_CORNER(packet, 2);
        BLACK_GLOW_CORNER(packet, 3);

        switch (quad_index) {
        case GLOW_LOWER_RIGHT:
            SET_GLOW_QUADRANT(scratch->vertices, position,
                              position->x.w.i + x_extent,
                              position->y.w.i - y_extent,
                              position->z.w.i + effect->extent);
            break;
        case GLOW_LOWER_LEFT:
            SET_GLOW_QUADRANT(scratch->vertices, position,
                              position->x.w.i - x_extent,
                              position->y.w.i + y_extent,
                              position->z.w.i + effect->extent);
            break;
        case GLOW_UPPER_RIGHT:
            SET_GLOW_QUADRANT(scratch->vertices, position,
                              position->x.w.i + x_extent,
                              position->y.w.i - y_extent,
                              position->z.w.i - effect->extent);
            break;
        case GLOW_UPPER_LEFT:
            SET_GLOW_QUADRANT(scratch->vertices, position,
                              position->x.w.i - x_extent,
                              position->y.w.i + y_extent,
                              position->z.w.i - effect->extent);
            break;
        }

        depth = RotAverage4(
            &scratch->vertices[0], &scratch->vertices[1],
            &scratch->vertices[2], &scratch->vertices[3],
            &scratch->screen[0].word, &scratch->screen[1].word,
            &scratch->screen[2].word, &scratch->screen[3].word,
            &scratch->depth_cue, &scratch->gte_flag);
        scratch->ot_index = depth;
        COPY_GLOW_POINT(packet, scratch->screen, 0);
        COPY_GLOW_POINT(packet, scratch->screen, 1);
        COPY_GLOW_POINT(packet, scratch->screen, 2);
        COPY_GLOW_POINT(packet, scratch->screen, 3);

        if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
            /* Links prepend, so the GPU sees the tile window, quad, then reset. */
            full_window.x = full_window.y = 0;
            BUILD_GLOW_MODE(render_state, restore_mode, full_window, GLOW_FULL_WINDOW,
                            TEXTURE_4BIT, BLEND_RATE_ADD);

            addPrim(&scratch->ordering_table[scratch->ot_index], restore_mode);
            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            tile_window.x = 0;
            tile_window.y = GLOW_WINDOW_Y;
            BUILD_GLOW_MODE(render_state, tile_mode, tile_window, GLOW_TILE_SIZE,
                            TEXTURE_4BIT, BLEND_RATE_ADD);

            addPrim(&scratch->ordering_table[scratch->ot_index], tile_mode);
        }

        quad_index++;
    } while (quad_index < GLOW_QUADRANTS);

    return 0;
}

/* Creates a ramping color effect at the origin, shifted in Z by three quarters of the offset, that grows up to that
 * offset. */
static ObjectNodeHeader *create_offset_color_effect(ColorCyclingShrinkEffect *source_effect, ObjectPosition *origin,
                                                    s16 offset) {
    ObjectPosition *position;
    ObjectNodeHeader *obj;
    SpriteFrameState *scale_state;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        OffsetColorEffectBody *init_state;

        obj->update_callback = update_ramping_color_effect;
        register_node(obj, draw_four_shaded_quads);

        init_state = NODE_BODY(obj);
        init_state->owner = source_effect->owner;
        init_state->elapsed_ticks = 0;
        init_state->reserved_06 = 0;
        init_state->extent = 0;
        init_state->max_extent = offset;
        init_state->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        init_state->brightness = 0;

        scale_state = obj->sprite;
        scale_state->scale_x = scale_state->scale_y = ONE;

        position = obj->position;
        *position = *origin;

        position->z.w.i += offset * 3 / 4;
        return obj;
    }
    return NULL;
}

/* Restarts the flash in the next of red, green and blue each time its animation ends; removes it after the third. */
static void update_triple_flash_effect(ChannelTintedFlashBody *body, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite) {
    body->owner->child_updates++;
    body->ticks++;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & SPRITE_ANIM_DONE) {
        body->flash_count++;
        if (body->flash_count >= 3) {
            NODE_MARK_REMOVE(body);
            return;
        }

        select_record_entry_and_value(sprite, flash_sprite_entries, 0);
        if (sprite->color.c.r != 0) {
            sprite->color.c.r = 0;
            sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
            return;
        }
        if (sprite->color.c.g != 0) {
            sprite->color.c.g = 0;
            sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            return;
        }
        sprite->color.c.b = 0;
        sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
    }
}

/* Creates a colored object, copies its transform, and applies a vertical offset. */
static ObjectNodeHeader *create_channel_tinted_effect(ColorCyclingShrinkEffect *source, ObjectPosition *transform,
                                                      s16 color_index, s32 z_offset) {
    s16 color_channel;
    u16 pos_z;
    SpriteFrameState *sprite;
    ObjectPosition *transform_ptr;
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    ChannelTintedFlashBody *body;
    s32 saved_z_offset;

    saved_z_offset = z_offset;
    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = &update_triple_flash_effect;
        body = NODE_BODY(object);
        body->owner = source->owner;
        body->ticks = 0;
        body->unk_08 = 0;
        visual = object->sprite;
        color_channel = color_index % 3;
        switch (color_channel) {
        case 0:
            visual->color.c.r = COLOR_NEUTRAL_LEVEL;
            visual->color.c.g = visual->color.c.b = 0;
            break;
        case 1:
            visual->color.c.g = COLOR_NEUTRAL_LEVEL;
            visual->color.c.r = visual->color.c.b = 0;
            break;
        case 2:
            visual->color.c.b = COLOR_NEUTRAL_LEVEL;
            visual->color.c.r = visual->color.c.g = 0;
            break;
        }
        sprite = visual;
        visual->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        visual->tpage_abr |= BLEND_ADD_QUARTER;
        visual->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, &flash_sprite_entries, 0);
        visual->angle_z = rand() % 4096;
        visual->scale_x = visual->scale_y = ONE * 2;
        register_node(object, project_sprite_chain);
        transform_ptr = object->position;
        *transform_ptr = *transform;
        pos_z = transform_ptr->z.w.i;
        pos_z -= saved_z_offset;
        transform_ptr->z.w.i = pos_z;
        return object;
    }
    return NULL;
}

/* The creator saves the orbit center in the three velocity slots. */
static void update_orbital_motion_effect(PhaseColoredOrbitBody *motion, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    s16 angle;
    s32 radius_product;
    s32 height_offset;
    s16 tick;

    motion->owner->child_updates++;
    tick = ++motion->elapsed_ticks;
    if (motion->lifetime < tick) {
        NODE_MARK_REMOVE(motion);
        return;
    }
    height_offset = ((rcos(tick << 7) >> 4) * motion->orbit_scale) >> 8;
    motion->wave_offset = height_offset;
    position->z.v = position->velocity_z.v - (height_offset << 16);
    radius_product = (rsin(motion->elapsed_ticks << 7) >> 4) * motion->orbit_scale;
    angle = motion->angle + 0x80;
    motion->angle = angle;
    motion->wave_offset = radius_product >> 8;
    position->x.v = position->velocity_x.v + (((rcos(angle) >> 4) * motion->wave_offset) << 8);
    position->y.v = position->velocity_y.v + (((rsin(motion->angle) >> 4) * motion->wave_offset) << 8);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, &shared_sprite_entries, 0);
    }
}

/* Creates a sprite colored by phase, with random rotation, and stores the center it orbits, offset on Z from the
 * source. */
static void *create_phase_colored_effect(ColorCyclingShrinkEffect *owner, ObjectPosition *source_coords,
                                         s16 phase_index, s32 angle) {
    s32 orbit_scale;
    s16 phase_half;
    s16 channel_bit;
    s32 random_angle;
    s32 phase;
    SpriteFrameState *sprite;
    PhaseColoredOrbitBody *body;
    ObjectPosition *coords;
    ObjectNodeHeader *node;
    s32 center_z;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = update_orbital_motion_effect;
        body = NODE_BODY(node);
        body->owner = owner->owner;
        body->elapsed_ticks = 0;
        body->lifetime = 16;

        orbit_scale = entity_height_offsets[owner->target->creature.species] * 3 / 4;
        phase = (s16)(phase_index + 1);
        body->orbit_scale = orbit_scale;
        body->wave_offset = orbit_scale;
        body->angle = angle;

        sprite = node->sprite;
        sprite->color.c.r = (phase / 4) * 0x80;
        phase_half = phase / 2;
        channel_bit = phase_half % 2;
        sprite->color.c.g = channel_bit * 128;
        channel_bit = phase % 2;
        sprite->color.c.b = channel_bit * 128;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);

        random_angle = rand();
        sprite->angle_z = random_angle % 0x1000;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
        register_node(node, project_sprite_chain);

        coords = node->position;
        *coords = *source_coords;
        coords->velocity_x.v = coords->x.v;
        coords->velocity_y.v = coords->y.v;
        coords->velocity_z.v = coords->z.v;
        center_z = coords->velocity_z.v + (body->orbit_scale << 16);
        coords->velocity_z.v = center_z;
        return node;
    }
    return node;
}

/* Animate a moving effect through color cycling, shrinking, and radial emission. */
static void update_color_cycling_shrink_effect(ColorCyclingShrinkEffect *effect_arg, ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    s16 color_step;
    s32 color_index;
    s16 color_bits;
    s32 color_quarter_bias;
    s32 color_half;
    u32 color_shifted;
    s32 scale;
    s32 pos_x;
    s32 vel_x;
    s32 vel_y;
    s32 vel_z;
    s32 pos_y;
    s32 pos_z;
    u16 color_ticks;
    s32 triple_height;
    ColorCyclingShrinkEffect *effect;
    u8 *height_offsets;
    s32 global_flags;

    effect = effect_arg;
    effect->owner->child_updates++;
    color_ticks = effect->color_step;
    effect->elapsed_ticks++;
    effect->color_step = color_ticks + 1;
    effect->orbit_angle += 0x140;
    if (effect->phase != CYCLING_SPRITE_FLY) {
        color_step = effect->color_step;
        color_step %= 7;
        color_step += 1;
        color_shifted = color_step << 16;
        color_bits = color_shifted >> 16;
        color_quarter_bias = color_bits;
        if (color_bits < 0) {
            color_quarter_bias += 3;
        }
        color_half = (s32)(color_bits + (color_shifted >> 31)) >> 1;
        sprite->color.c.r = ((color_quarter_bias >> 2) << 7) + 0x40;
        sprite->color.c.g =
            ((((s16)color_half - (((s32)((s16)color_half + ((u32)(color_half << 16) >> 31)) >> 1) * 2)) << 16) >> 9) +
            0x40;
        sprite->color.c.b = (((color_bits - (color_half * 2)) << 16) >> 9) + 0x40;
    }
    sprite->angle_z += 0x300;
    switch (effect->phase) {
    case CYCLING_SPRITE_FLY:
        pos_x = position->x.v;
        vel_x = position->velocity_x.v;
        vel_y = position->velocity_y.v;
        vel_z = position->velocity_z.v;
        position->x.v = pos_x + vel_x;
        pos_y = position->y.v;
        pos_z = position->z.v;
        position->y.v = pos_y + vel_y;
        position->z.v = pos_z + vel_z;
        if (effect->elapsed_ticks < effect->duration) {
            return;
        }
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;

    case CYCLING_SPRITE_SHRINK:
        sprite->clut = 0;
        sprite->flags &= ~SPRITE_OWN_CLUT;
        scale = (25 - effect->elapsed_ticks) << 8;
        sprite->scale_x = sprite->scale_y = scale;
        if (effect->elapsed_ticks < 16) {
            return;
        }
        color_index = rand();
        height_offsets = entity_height_offsets;
        triple_height = height_offsets[effect->target->creature.species] * 3;
        create_channel_tinted_effect(effect, position, color_index, 0 - (triple_height / 4));
        create_offset_color_effect(effect, position, height_offsets[effect->target->creature.species]);
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;

    case CYCLING_SPRITE_EMIT:
        create_phase_colored_effect(effect, position, rand() % 7, effect->orbit_angle);
        create_phase_colored_effect(effect, position, rand() % 7, (s16)(effect->orbit_angle + ANGLE_QUARTER_TURN));
        create_phase_colored_effect(effect, position, rand() % 7, (s16)(effect->orbit_angle + ANGLE_HALF_TURN));
        create_phase_colored_effect(effect, position, rand() % 7, (s16)(effect->orbit_angle + 0xC00));
        if (effect->elapsed_ticks < 48) {
            return;
        }
        effect->elapsed_ticks = 0;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags = object_flag_block.flags;
        effect->phase++;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
    }
}

/* Create a quarter-size sprite at the origin with the spell's target and duration and random starting color step,
 * orbit angle and rotation. */
static ObjectNodeHeader *create_random_spin_effect(FacingTravelSpell *spell, ObjectPosition *origin) {
    ObjectNodeHeader *object;
    ColorCyclingShrinkEffect *body;
    SpriteFrameState *sprite;
    s32 variant_random;
    s32 roll;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {

        body = NODE_BODY(object);
        object->update_callback = update_color_cycling_shrink_effect;
        body->owner = spell;
        body->phase = 0;
        body->elapsed_ticks = 0;

        variant_random = rand();
        body->color_step = variant_random % 7;
        body->duration = spell->duration;

        roll = rand();
        body->orbit_angle = roll % 0x1000;
        body->target = spell->target;

        sprite = object->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
        sprite->source = tinted_sprite_entries;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;

        roll = rand();

        sprite->angle_z = roll % 0x1000;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        register_node(object, project_sprite_chain);

        *object->position = *origin;
        return object;
    }
    return NULL;
}

/* Advance effect counters, motion, and rotation, and flag expiry when its timer exceeds the limit. */
static void update_timed_spinning_sprite(OwnerTintedEffectBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    FacingTravelSpell *counter_state;

    counter_state = effect->owner;
    counter_state->child_updates++;
    effect->elapsed_ticks++;
    sprite->angle_z += 0x300;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;

    if (effect->elapsed_ticks > effect->lifetime) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Create a quarter-size additive sprite at the origin or return NULL. It spins until its elapsed ticks exceed the
 * owner's duration. */
static void *create_timed_spinning_sprite(FacingTravelSpell *owner, ObjectPosition *origin) {
    SpriteFrameState *render;
    ObjectNodeHeader *object;
    OwnerTintedEffectBody *body;
    ObjectPosition *position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        ObjectNodeHeader *node;

        body = NODE_BODY(object);
        object->update_callback = update_timed_spinning_sprite;
        body->owner = owner;
        body->elapsed_ticks = 0;
        body->lifetime = owner->duration;
        render = object->sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
        render->source = tinted_sprite_entries;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr |= BLEND_ADD;
        render->flags |= SPRITE_OWN_CLUT;

        render->angle_z = rand() % 0x1000;
        node = object;
        render->scale_x = render->scale_y = ONE / 4;
        register_node(node, project_sprite_chain);
        position = object->position;
        *position = *origin;
        return object;
    }
    return NULL;
}

/* Advance an effect toward its target or along its facing direction, then handle its timed states. */
void update_deforth_spell(FacingTravelSpell *travel, ObjectPosition *motion, register SpriteFrameState *spell_sprite) {
    ActorRecord *owner;
    ObjectNodeHeader *owner_meta;
    SpriteFrameState *owner_sprite;
    ObjectPosition *source_motion;
    ObjectPosition *target_pos;
    ReachableTileWork work;
    s32 index;
    s32 state_index;
    s32 z_distance;
    s32 next_state;
    s32 x_distance;
    s16 source_z;
    s16 ground_z;
    u16 tile_x;
    u16 tile_y;
    s16 grid_x;
    s16 grid_y;
    s32 dest_x;
    s32 dest_y;
    u16 end_tile_x;
    u16 end_tile_y;
    state_index = travel->spell.phase;
    owner = travel->spell.caster;
    travel->timer++;

    switch (state_index) {
    case FACING_TRAVEL_BEGIN:
        travel->timer = 0;
        travel->spell.phase++;
        travel->direction = FACING_DIRECTION(owner->creature.facing);
        spell_sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case FACING_TRAVEL_AT_CASTER:
        owner_meta = NODE_HEADER(owner);
        owner_sprite = owner_meta->sprite;
        if (!get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &work.offset, 0)) {
            if (!(owner_meta->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        source_motion = owner_meta->position;
        motion->x.w.i = source_motion->x.w.i;
        motion->y.w.i = source_motion->y.w.i;
        source_z = source_motion->z.w.i;
        motion->z.w.i = source_z;

        if (!(owner_meta->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += work.offset.vx;
            motion->y.w.i += work.offset.vy;
            motion->z.w.i += work.offset.vz;
        } else {
            motion->z.w.i = source_z - 64;
        }
        if (!(*travel->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        if (owner->creature.target != NULL) {
            s32 y_delta;

            travel->target = owner->creature.target;
            target_pos = NODE_HEADER(owner->creature.target)->position;

            x_distance = target_pos->x.w.i - motion->x.w.i;
            x_distance = abs(x_distance);
            work.offset.vx = x_distance;

            y_delta = target_pos->y.w.i;
            y_delta -= motion->y.w.i;
            y_delta = abs(y_delta);
            work.offset.vy = y_delta;

            z_distance = target_pos->z.w.i -
                         entity_height_offsets[travel->target->creature.species] - motion->z.w.i;
            z_distance = abs(z_distance);
            work.offset.vz = z_distance;

            SET_DEFORTH_DURATION(travel, work.offset, index);

            motion->velocity_x.v = (target_pos->x.v - motion->x.v) / travel->duration;
            motion->velocity_y.v = (target_pos->y.v - motion->y.v) / travel->duration;
            motion->velocity_z.v =
                (target_pos->z.v - (((entity_height_offsets[travel->target->creature.species] >> 1) * 3) << 16) -
                 motion->z.v) /
                travel->duration;
            create_random_spin_effect(travel, motion);
            next_state = (u16)travel->spell.phase + 1;
        } else {
            SpriteFrameState *tile_sprite;

            index = 0;
            tile_sprite = owner_meta->sprite;
            tile_x = tile_sprite->tile_x;
            tile_y = tile_sprite->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;

            while (index < SPELL_ASTRAY_TILE_LIMIT) {
                grid_x = tile_x;
                grid_y = tile_y;
                if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y),
                                                          owner->creature.ground_height,
                                                          travel->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }
                ground_z = sample_terrain_surface_height(tile_center(grid_x + dir_step_x[travel->direction]),
                                                         tile_center(grid_y + dir_step_y[travel->direction]),
                                                         owner->creature.ground_height - HEIGHT_STEP);
                if (ground_z > TERRAIN_NO_FLOOR || (s16)(ground_z - owner->creature.ground_height) <
                                                       -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }
                index++;
                tile_x += dir_step_x[travel->direction];
                tile_y += dir_step_y[travel->direction];
                end_tile_y = tile_y;
                end_tile_x = tile_x;
            }

            target_pos = &work.destination;
            dest_x = ((end_tile_x << 16) >> 10) + ((dir_step_x[travel->direction] + 1) << 5);
            target_pos->x.w.i = dest_x;
            dest_y = ((end_tile_y << 16) >> 10) + ((dir_step_y[travel->direction] + 1) << 5);
            target_pos->y.w.i = dest_y;
            target_pos->z.w.i = motion->z.w.i + 32;
            work.offset.vx = abs(target_pos->x.w.i - motion->x.w.i);
            work.offset.vy = abs(target_pos->y.w.i - motion->y.w.i);
            work.offset.vz = abs(target_pos->z.w.i - motion->z.w.i);

            SET_DEFORTH_DURATION(travel, work.offset, index);

            motion->velocity_x.v = (target_pos->x.v - motion->x.v) / travel->duration;
            motion->velocity_y.v = (target_pos->y.v - motion->y.v) / travel->duration;
            motion->velocity_z.v = (target_pos->z.v - motion->z.v) / travel->duration;
            create_timed_spinning_sprite(travel, motion);
            next_state = FACING_TRAVEL_FLY_ASTRAY;
        }
        travel->spell.phase = next_state;
        travel->timer = 0;
        break;

    case FACING_TRAVEL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (travel->timer < travel->duration) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        travel->spell.phase++;
        travel->timer = 0;
        break;

    case FACING_TRAVEL_ARRIVE:
        if (travel->timer < 16) {
            break;
        }
        travel->spell.phase++;
        travel->timer = 0;
        break;

    case FACING_TRAVEL_HEAL:
        if (travel->timer < 48) {
            break;
        }
        add_hp_delta_and_show_popup(owner->creature.target, travel->spell.variant, owner);
        travel->spell.phase++;
        travel->timer = 0;
        break;

    case FACING_TRAVEL_WAIT_PARTS:
        if (travel->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(travel);
        break;

    case FACING_TRAVEL_FLY_ASTRAY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (travel->timer >= travel->duration) {
            travel->spell.phase = FACING_TRAVEL_WAIT_PARTS;
            travel->timer = 0;
        }
        break;

    default:
        break;
    }
    travel->child_updates = 0;
}
