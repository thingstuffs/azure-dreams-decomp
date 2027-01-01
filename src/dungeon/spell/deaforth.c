#include "engine/graphics/sprite_list.h"
#include "dungeon/level/tile_flags.h"
#include "shared/audio_commands.h"
/* Color-cycling radial bands, rotating spark effects, and movement toward reachable tiles. */
#include "dungeon/spell/deaforth.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "dungeon/effect/travel.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_status_flags.h"
#include "shared/dir_step.h"

enum {
    HEAL_SPARK_TRAVEL = 0,
    HEAL_SPARK_SHRINK_AND_TINT = 1,
    HEAL_SPARK_CYCLE = 2,
    HEAL_SPARK_WAIT_ANIMATION = 3
};
#define HEAL_BAND_SEGMENTS 8

void (*const deaforth_entry)(FacingTravelSpell *, ObjectPosition *, SpriteFrameState *) = update_deaforth_spell;

/* Adds a random gain to the target actor's pending HP delta (doubled when its HP is odd), then caps and applies it. */
void apply_random_hp_gain(ActorRecord *target, s32 variant, ActorRecord *owner) {
    s32 hp_gain_or_popup_flags;
    s32 gain;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_FIRE, owner) == 0) {
        hp_gain_or_popup_flags = get_random_scaled_value(variant & 0xFF) + 8;
        gain = hp_gain_or_popup_flags;
        if (target->creature.hp & 1) {
            gain = hp_gain_or_popup_flags << 1;
        }
        target->creature.hp_delta += gain;
        cap_hp_delta_at_max_hp(target);
        hp_gain_or_popup_flags = POPUP_FLASHING | POPUP_PALETTE_HEAL_OR_EGG;
        create_actor_value_popup(hp_gain_or_popup_flags, target, target->creature.hp_delta, POPUP_SHRINK_OUT);
        apply_actor_hp_delta(target);
    }
}

   /* Count the update, raise the sprite by ten units and remove it when its animation ends. */
void raise_counted_animated_sprite(ColoredOffsetSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    FacingTravelSpell *owner;

    owner = body->owner_context;
    owner->child_updates++;
    body->update_count++;
    position->z.v += WORLD_UNITS(-10);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* Create an object with randomized rotation and a radial position offset. */
ObjectNodeHeader *create_colored_offset_sprite(FacingTravelSpell *owner, ObjectPosition *origin, s32 color,
                                               RadialBandBody *ignored_context) {
    s16 offset_angle;
    SpriteFrameState *render_state;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ColoredOffsetSpriteBody *body;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = raise_counted_animated_sprite;
        body = NODE_BODY(object);
        body->owner_context = owner;
        body->update_count = 0;
        body->state = 0;
        render_state = object->sprite;
        render_state->color.word = color;
        render_state->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_state->tpage_abr |= BLEND_ADD;
        render_state->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render_state, shared_sprite_entries, 0);
        render_state->angle_z = rand() % ANGLE_FULL_TURN;
        render_state->scale_x = render_state->scale_y = ONE * 3 / 4;
        register_node(object, project_sprite_chain);
        position = object->position;
        *position = *origin;
        offset_angle = rand() % ANGLE_FULL_TURN;
        position->x.v += (rcos(offset_angle) >> 4) * 0x1200;
        position->y.v += (rsin(offset_angle) >> 4) * 0x1200;
        return object;
    }
    return NULL;
}
   /* Cycle through seven colors with fade-in and fade-out, then mark the effect finished. */
void cycle_seven_color_fade(RadialBandBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 cycle_or_end;
    s16 in_green;
    s32 out_color;
    s16 out_green;
    s32 in_blue;
    s32 red_or_blue;
    s16 cycle;
    s16 red;
    s16 green;
    s16 blue;
    s32 in_half;
    s32 out_half;
    s32 blue_bits;
    s16 in_cycle;
    s16 out_cycle;
    SpriteFrameState *target_sprite;

    effect->owner->child_updates++;
    effect->frame++;
    effect->tick++;
    effect->tip_band_angle += 0x80;
    effect->ring_band_angle += 0x80;
    if (effect->frame < 8) {
        effect->target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        target_sprite = NODE_HEADER(effect->target)->sprite;
        in_cycle = effect->tick % 7 + 1;
        cycle_or_end = in_cycle;
        red_or_blue = cycle_or_end / 4;
        in_half = cycle_or_end / 2;
        target_sprite->color.c.r = red_or_blue * (effect->frame << 3) - COLOR_NEUTRAL_LEVEL;
        in_green = (s16)in_half % 2;
        blue_bits = in_half * 2;
        blue_bits = cycle_or_end - blue_bits;
        blue_bits <<= 16;
        target_sprite->color.c.g = in_green * (effect->frame << 3) - COLOR_NEUTRAL_LEVEL;
        in_blue = blue_bits >> 16;
        target_sprite->color.c.b = in_blue * (effect->frame << 3) - COLOR_NEUTRAL_LEVEL;
        sprite->color.c.r = red_or_blue * ((effect->frame * 3) << 3);
        sprite->color.c.g = in_green * ((effect->frame * 3) << 3);
        sprite->color.c.b = in_blue * ((effect->frame * 3) << 3);
    } else if (effect->frame < 0x28) {
        effect->target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        cycle = effect->tick % 7 + 1;
        target_sprite = NODE_HEADER(effect->target)->sprite;
        red = cycle / 4;
        green = (cycle / 2) % 2;
        blue = cycle % 2;
        target_sprite->color.c.r = sprite->color.c.r = red * 0xC0;
        target_sprite->color.c.g = sprite->color.c.g = green * 0xC0;
        target_sprite->color.c.b = sprite->color.c.b = blue * 0xC0;
        create_colored_offset_sprite(effect->owner, position, sprite->color.word, effect);
    } else {
        /* UNION: The initialized fade_out_red local supplies both fade products. */
        union { s32 v; } fade_out_red = {0};

        if (effect->frame < 0x30) {
            effect->target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            target_sprite = NODE_HEADER(effect->target)->sprite;
            out_cycle = effect->tick % 7 + 1;
            out_color = out_cycle;
            fade_out_red.v = out_color / 4;
            cycle_or_end = 0x30;
            out_half = out_color / 2;
            target_sprite->color.c.r = fade_out_red.v * ((cycle_or_end - effect->frame) << 3) - COLOR_NEUTRAL_LEVEL;
            out_green = (s16)out_half % 2;
            blue_bits = (out_color - out_half * 2) << 16;
            target_sprite->color.c.g = out_green * ((cycle_or_end - effect->frame) << 3) - COLOR_NEUTRAL_LEVEL;
            red_or_blue = blue_bits >> 16;
            target_sprite->color.c.b = red_or_blue * ((cycle_or_end - effect->frame) << 3) - COLOR_NEUTRAL_LEVEL;
            sprite->color.c.r = fade_out_red.v * (((cycle_or_end - effect->frame) * 3) << 3);
            sprite->color.c.g = out_green * (((cycle_or_end - effect->frame) * 3) << 3);
            sprite->color.c.b = red_or_blue * (((cycle_or_end - effect->frame) * 3) << 3);
        } else {
            effect->target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
            NODE_MARK_REMOVE(effect);
        }
    }
}

/* Projects a textured color-gradient quad and links it into the ordering table if its depth is in range. */
s32 draw_indexed_shaded_quad(s16 texture_index, SpriteFrameState *sprite) {
    GpuContext *render_buffer;
    POLY_GT4 *packet;
    RadialBandQuadScratch *scratch;
    s32 texture_u;
    s16 texture_page;
    ScratchPair *screen_xy0;
    ScratchPair *screen_xy1;
    ScratchPair *screen_xy2;
    ScratchPair *screen_xy3;
    s32 *depth_cue;
    s32 *transform_flags;

    scratch = RADIAL_BAND_SCRATCH;
    render_buffer = g_game_work.draw_buffer;
    scratch->ordering_table = &render_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = render_buffer->packetCursor;
    render_buffer->packetCursor = packet + 1;
    setlen(packet, GPU_POLY_GT4_LENGTH);
    packet->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;

    texture_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, MESH_BAND_PAGE_X, MESH_BAND_PAGE_Y);
    texture_u = (texture_index << 16) >> 13;
    texture_u += 128;
    screen_xy0 = &scratch->screen[0];
    screen_xy1 = &scratch->screen[1];
    screen_xy2 = &scratch->screen[2];
    screen_xy3 = &scratch->screen[3];
    depth_cue = &scratch->depth_cue;
    transform_flags = &scratch->gte_flag;

    packet->tpage = texture_page;
    packet->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
    packet->u0 = texture_u;
    packet->v0 = BAND_V_TOP;
    packet->u1 = texture_u | 7;
    packet->v1 = BAND_V_TOP;
    packet->u2 = texture_u | 7;
    packet->v2 = BAND_V_BOTTOM;
    packet->u3 = texture_u;
    packet->v3 = BAND_V_BOTTOM;
    packet->r0 = 0;
    packet->g0 = 0;
    packet->b0 = 0;
    packet->r1 = 0;
    packet->g1 = 0;
    packet->b1 = 0;

    packet->r2 = sprite->color.c.r;
    packet->g2 = sprite->color.c.g;
    packet->b2 = sprite->color.c.b;
    packet->r3 = sprite->color.c.r;
    packet->g3 = sprite->color.c.g;
    packet->b3 = sprite->color.c.b;

    scratch->vertices[0].vx = scratch->positions[0].vx >> 16;
    scratch->vertices[1].vx = scratch->positions[1].vx >> 16;
    scratch->vertices[2].vx = scratch->positions[2].vx >> 16;
    scratch->vertices[3].vx = scratch->positions[3].vx >> 16;

    scratch->vertices[0].vy = scratch->positions[0].vy >> 16;
    scratch->vertices[1].vy = scratch->positions[1].vy >> 16;
    scratch->vertices[2].vy = scratch->positions[2].vy >> 16;
    scratch->vertices[3].vy = scratch->positions[3].vy >> 16;

    scratch->vertices[0].vz = scratch->positions[0].vz >> 16;
    scratch->vertices[1].vz = scratch->positions[1].vz >> 16;
    scratch->vertices[2].vz = scratch->positions[2].vz >> 16;
    scratch->vertices[3].vz = scratch->positions[3].vz >> 16;

    scratch->ot_index = RotAverage4(
        &scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
        &screen_xy0->word, &screen_xy1->word, &screen_xy2->word, &screen_xy3->word,
        depth_cue, transform_flags);

    packet->x0 = scratch->screen[0].parts.x;
    packet->y0 = scratch->screen[0].parts.y;
    packet->x1 = scratch->screen[1].parts.x;
    packet->y1 = scratch->screen[1].parts.y;
    packet->x2 = scratch->screen[2].parts.x;
    packet->y2 = scratch->screen[2].parts.y;
    packet->x3 = scratch->screen[3].parts.x;
    packet->y3 = scratch->screen[3].parts.y;

    if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {
        addPrim(&scratch->ordering_table[scratch->ot_index], packet);
    }

    return 0;
}

/* Builds and draws two eight-segment radial bands around the effect center. */
s32 draw_two_radial_effect_bands(RadialBandBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 first_outer_sin;
    s32 outer_x;
    s32 outer_y;
    s32 first_inner_sin;
    s32 inner_x;
    s32 inner_y;
    RadialBandQuadScratch *scratch;
    s32 first_outer_x;
    s32 first_outer_y;
    s32 first_inner_x;
    s32 first_inner_y;
    u16 outer_radius;
    s16 inner_radius;
    s32 jitter_count;
    s32 fade_scale;
    s16 tip_radius;
    s32 segment;
    s32 angle_offset;
    s32 jittered_outer;
    s32 first_outer_radius;
    s32 arm_offset;
    s32 arm_radius;
    s32 radial_offset;
    s32 next_segment;
    s32 next_angle;
    s32 jittered_inner;
    s32 jitter_limit;
    s32 arm_component;

    scratch = RADIAL_BAND_SCRATCH;
    if (effect->frame < 8) {
        s32 phase_scale;
        s32 inner_scale;
        s32 outer_scale;
        s32 growing_z;
        growing_z = position->z.v - (effect->frame * 0x180000);
        scratch->positions[0].vz = scratch->positions[1].vz = growing_z;
        phase_scale = effect->frame;
        inner_scale = phase_scale * 2;
        outer_scale = (inner_scale + phase_scale) * 2;
        outer_radius = outer_scale;
        inner_radius = inner_scale;
        tip_radius = effect->frame / 2;
        jitter_count = tip_radius + 1;
    } else if (effect->frame < 40) {
        s32 plateau_z = position->z.v - (8 * 0x180000);
        scratch->positions[0].vz = scratch->positions[1].vz = plateau_z;
        outer_radius = 8 * 6;
        inner_radius = 8 * 2;
        tip_radius = 8 / 2;
        jitter_count = tip_radius + 1;
    } else if (effect->frame < 48) {
        s32 inner_scale;
        s32 fading_tip_radius;
        s32 fading_z;
        fade_scale = 48;
        fading_z = position->z.v - ((fade_scale - effect->frame) * 0x180000);
        scratch->positions[0].vz = scratch->positions[1].vz = fading_z;
        fade_scale -= effect->frame;
        inner_scale = fade_scale * 2;
        fade_scale = inner_scale - -fade_scale;
        fade_scale *= 2;
        inner_radius = inner_scale;
        fading_tip_radius = (47 - effect->frame) / 2;
        outer_radius = fade_scale;
        tip_radius = fading_tip_radius;
        jitter_count = fading_tip_radius + 1;
    } else {
        jitter_count = 0;
        tip_radius = 0;
        inner_radius = 0;
        outer_radius = 0;
    }

    segment = 0;
    jitter_limit = (s16)jitter_count;
    scratch->positions[2].vz = scratch->positions[3].vz = position->z.v;
    do {
        s32 outer_wave;
        s32 inner_wave;

        angle_offset = segment * ANGLE_STEP;
        radial_offset = rand() % jitter_limit;
        outer_wave = rsin(effect->tip_band_angle + angle_offset);
        radial_offset = (s16)radial_offset;
        jittered_outer = (s16)outer_radius + radial_offset;
        scratch->positions[1].vx = position->x.v +
                                   (((outer_wave >> 4) * jittered_outer) << 8);
        scratch->positions[1].vy = position->y.v +
                                   (((rcos(effect->tip_band_angle + angle_offset) >> 4) * jittered_outer) << 8);
        inner_wave = rsin(effect->tip_band_angle + angle_offset);
        jittered_inner = inner_radius + radial_offset;
        scratch->positions[2].vx = position->x.v +
                                   (((inner_wave >> 4) * jittered_inner) << 8);
        scratch->positions[2].vy = position->y.v +
                                   (((rcos(effect->tip_band_angle + angle_offset) >> 4) * jittered_inner) << 8);
        next_segment = segment + 1;
        next_angle = next_segment * ANGLE_STEP;
        scratch->positions[0].vx = scratch->positions[3].vx =
            position->x.v + (((rsin(effect->tip_band_angle + next_angle) >> 4) * tip_radius) << 8);
        scratch->positions[0].vy = scratch->positions[3].vy =
            position->y.v + (((rcos(effect->tip_band_angle + next_angle) >> 4) * tip_radius) << 8);
        draw_indexed_shaded_quad(segment, sprite);
        segment = next_segment;
    } while (segment < HEAL_BAND_SEGMENTS);

    segment = 0;
    first_outer_radius = rand();
    first_outer_radius %= 5;
    first_outer_sin = rsin(effect->ring_band_angle);
    outer_x = position->x.v +
              (((first_outer_sin >> 4) * ((s16)outer_radius + (s16)first_outer_radius)) << 8);
    first_outer_radius = (s16)outer_radius + (s16)first_outer_radius;
    scratch->positions[0].vx = outer_x;
    first_outer_x = outer_x;
    outer_y = position->y.v +
              (((rcos(effect->ring_band_angle) >> 4) * first_outer_radius) << 8);
    scratch->positions[0].vy = outer_y;
    first_outer_y = outer_y;
    first_inner_sin = rsin(effect->ring_band_angle + ANGLE_STEP);
    inner_x = position->x.v +
              (((first_inner_sin >> 4) * inner_radius) << 8);
    scratch->positions[3].vx = inner_x;
    first_inner_x = inner_x;
    inner_y = position->y.v +
              (((rcos(effect->ring_band_angle + ANGLE_STEP) >> 4) * inner_radius) << 8);
    scratch->positions[3].vy = inner_y;
    first_inner_y = inner_y;
    angle_offset = ANGLE_STEP;
    do {
        scratch->positions[1].vx = scratch->positions[0].vx;
        scratch->positions[1].vy = scratch->positions[0].vy;
        scratch->positions[2].vx = scratch->positions[3].vx;
        scratch->positions[2].vy = scratch->positions[3].vy;
        if (segment == 7) {
            scratch->positions[0].vx = first_outer_x;
            scratch->positions[0].vy = first_outer_y;
            scratch->positions[3].vx = first_inner_x;
            scratch->positions[3].vy = first_inner_y;
        } else {
            arm_offset = rand();
            arm_offset %= 5;
            arm_component = rsin(effect->ring_band_angle + (segment * ANGLE_STEP)) >> 4;
            arm_radius = (s16)outer_radius + (s16)arm_offset;
            scratch->positions[0].vx = position->x.v +
                                       ((arm_component * arm_radius) << 8);
            arm_component = rcos(effect->ring_band_angle + (segment * ANGLE_STEP)) >> 4;
            scratch->positions[0].vy = position->y.v +
                                       ((arm_component * arm_radius) << 8);
            scratch->positions[3].vx = position->x.v +
                                       (((rsin(effect->ring_band_angle + angle_offset) >> 4) * inner_radius) << 8);
            scratch->positions[3].vy = position->y.v +
                                       (((rcos(effect->ring_band_angle + angle_offset) >> 4) * inner_radius) << 8);
        }
        draw_indexed_shaded_quad(segment, sprite);
        segment++;
        angle_offset += ANGLE_STEP;
    } while (segment < HEAL_BAND_SEGMENTS);
    return 0;
}

/* Creates a radial band effect at origin with the spark's owner and target and two random band angles. */
void create_randomized_radial_band_effect(SevenColorSparkBody *source, ObjectPosition *origin) {
    ObjectNodeHeader *obj;
    RadialBandBody *body;
    u16 variant;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        obj->update_callback = cycle_seven_color_fade;
        body = NODE_BODY(obj);
        body->owner = source->owner;
        body->frame = 0;
        variant = source->color_tick;
        body->duration = 48;
        body->tick = variant;
        body->tip_band_angle = rand() % 0x1000;
        body->ring_band_angle = rand() % 0x1000;
        body->target = source->target;
        *obj->position = *origin;
        register_node(obj, draw_two_radial_effect_bands);
    }
}

/* Per-frame update for the four-phase spark effect: drift, tint ramp, hold, then flag itself for removal once its animation ends. */
void update_seven_color_spark_effect(SevenColorSparkBody *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 variant_index;
    s16 next_tick;
    s32 red_phase;
    s32 red;
    s32 fade_offset;
    s32 elapsed_now;
    s32 variant_s16;
    s32 half_variant_b;
    s32 half_variant;
    s32 variant;

    obj->owner->child_updates++;
    next_tick = obj->color_tick + 1;
    obj->elapsed_ticks++;
    obj->color_tick = next_tick;
    variant = next_tick;
    variant %= 7;
    variant_index = variant + 1;
    advance_sprite_animation_and_textures(sprite);
    sprite->angle_z += 0x300;
    switch (obj->phase) {
    case HEAL_SPARK_TRAVEL:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (obj->elapsed_ticks >= obj->duration) {
            obj->elapsed_ticks = 0;
            obj->phase++;
        }
        break;

    case HEAL_SPARK_SHRINK_AND_TINT:
        variant_s16 = variant_index;
        red = variant_s16;
        sprite->clut = 0;
        sprite->flags &= ~SPRITE_OWN_CLUT;
        if (variant_s16 < 0) {
            red = variant_s16 + 3;
        }
        half_variant = variant_s16 / 2;
        red >>= 2;
        red <<= 7;
        fade_offset = (obj->elapsed_ticks * 8) - COLOR_NEUTRAL_LEVEL;

        red -= fade_offset;
        sprite->color.c.r = red;
        sprite->color.c.g =
            ((((s16)half_variant - (((s32)((s16)half_variant + ((u32)(half_variant << 16) >> 31)) >> 1) * 2)) << 16) >>
             9) -
            ((obj->elapsed_ticks * 8) - 0x80);
        sprite->color.c.b = (s8)((((variant_s16 - (half_variant * 2)) << 16) >> 9) -
                                 (s16)((obj->elapsed_ticks * 8) - COLOR_NEUTRAL_LEVEL));
        elapsed_now = obj->elapsed_ticks;

        sprite->scale_x = sprite->scale_y = (0x19 - elapsed_now) << 8;
        if (obj->elapsed_ticks >= 16) {
            create_randomized_radial_band_effect(obj, position);
            obj->elapsed_ticks = 0;
            obj->phase++;
        }
        break;

    case HEAL_SPARK_CYCLE:
        variant_s16 = variant_index;
        red_phase = variant_s16;
        if (variant_s16 < 0) {
            red_phase = variant_s16 + 3;
        }
        half_variant_b = variant_s16 / 2;
        sprite->color.c.r = (red_phase >> 2) << 7;
        sprite->color.c.g =
            ((((s16)half_variant_b - (((s32)((s16)half_variant_b + ((u32)(half_variant_b << 16) >> 31)) >> 1) * 2))
              << 16) >>
             9);
        sprite->color.c.b = ((variant_s16 - (half_variant_b * 2)) << 16) >> 9;
        if (obj->elapsed_ticks >= 32) {
            obj->elapsed_ticks = 0;
            obj->phase++;
        }
        break;

    case HEAL_SPARK_WAIT_ANIMATION:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            NODE_MARK_REMOVE(obj);
        }
    }
}

/* Spawn a seven-color spark for owner at the given position, with a random variant and starting angle. Returns it, or
 * NULL. */
ObjectNodeHeader *spawn_owner_random_variant_effect(FacingTravelSpell *owner, ObjectPosition *transform) {
    s32 roll;
    u8(*sprite_entries)[];
    void *update_handler;
    SpriteFrameState *render;
    SevenColorSparkBody *part;
    ObjectNodeHeader *obj;
    ObjectPosition *dst;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        update_handler = update_seven_color_spark_effect;
        part = NODE_BODY(obj);
        obj->update_callback = update_handler;
        part->owner = owner;
        part->phase = HEAL_SPARK_TRAVEL;
        part->elapsed_ticks = 0;
        roll = rand();
        sprite_entries = &seven_color_sprite_data;
        part->color_tick = roll % 7;
        part->duration = owner->duration;
        part->target = owner->target;
        render = obj->sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        render->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render, sprite_entries, 0);
        render->angle_z = rand() % ANGLE_FULL_TURN;
        render->scale_x = render->scale_y = ONE / 4;
        register_node(obj, draw_linked_sprites_clipped);
        dst = obj->position;
        *dst = *transform;
        return obj;
    }
    return NULL;
}

/* Advance counters, rotation, and position, and set flags when the counter exceeds its limit. */
void update_spinning_effect_motion(TravelSpinBody *particle, ObjectPosition *position, SpriteFrameState *sprite) {
    particle->owner->child_updates++;
    particle->elapsed_ticks++;
    advance_sprite_animation_and_textures(sprite);
    sprite->angle_z += 0x300;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;

    if (particle->elapsed_ticks > particle->duration) {
        NODE_MARK_REMOVE(particle);
    }
}

/* Spawn a spinning sprite for owner at origin, with the owner's travel time as its duration and a random starting
 * angle. Returns it, or 0. */
ObjectNodeHeader *spawn_owned_spinning_effect(FacingTravelSpell *owner, ObjectPosition *origin) {
    s32 random;
    s32 roll_copy;
    ObjectNodeHeader *obj;
    SpriteFrameState *render;
    TravelSpinBody *body;
    ObjectPosition *dst;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        body = NODE_BODY(obj);
        obj->update_callback = update_spinning_effect_motion;
        body->owner = owner;
        body->elapsed_ticks = 0;
        body->duration = owner->duration;
        render = obj->sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        render->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render, seven_color_sprite_data, 0);
        random = rand();
        roll_copy = random;
        render->angle_z = (random % ANGLE_FULL_TURN);
        render->scale_x = render->scale_y = ONE / 4;
        register_node(obj, draw_linked_sprites_clipped);
        dst = obj->position;

        *dst = *origin;
        return obj;
    }
    return NULL;
}

/* spell.phase of the healing spell. */
enum SevenColorSpellPhase {
    SEVEN_COLOR_BEGIN = 0, /* set the ticks */
    SEVEN_COLOR_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim and create the sprite that flies */
    SEVEN_COLOR_FLY = 2, /* fly to the target */
    SEVEN_COLOR_ARRIVE = 3, /* wait 16 ticks */
    SEVEN_COLOR_HEAL = 4, /* wait 48 ticks, then raise the HP of the target */
    SEVEN_COLOR_WAIT_PARTS = 5, /* wait until no part was updated, then remove */
    SEVEN_COLOR_FLY_ASTRAY = 6, /* without a target, fly ahead */
};

#define SET_SEVEN_COLOR_TRAVEL_TICKS(spell_body, delta, axis) { \
    (spell_body)->duration = (delta).vx; \
    for (axis = 1; axis < 3; axis++) { \
        if ((&(delta).vx)[axis] > (spell_body)->duration) { \
            (spell_body)->duration = (&(delta).vx)[axis]; \
        } \
    } \
    (spell_body)->duration >>= 4; \
    if ((spell_body)->duration == 0) { \
        (spell_body)->duration = 1; \
    } \
}

/* Runs a healing spell: a spark flies to the target and restores its HP after a wait; with no target it flies ahead
 * and ends. */
void update_deaforth_spell(FacingTravelSpell *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ReachableTileWork frame;
    s16 floor_z;
    s32 target_dx;
    s16 next_phase;
    s32 world_y;
    s32 world_x;
    s16 *step_y;
    s32 index;
    u16 source_z;
    s16 end_x;
    s16 end_y;
    u16 tile_x;
    u16 tile_y;
    s16 grid_x;
    s16 grid_y;
    SpriteFrameState *caster_sprite;
    ObjectPosition *destination;
    ObjectNodeHeader *source_header;
    ActorRecord *owner;
    ActorRecord *target;
    /* Position and direction entries occupy this register at different times. */
    void *position_or_step;
    ObjectPosition *source_position;
    s16 *step_x;
    SpriteFrameState *scan_sprite;

    owner = body->spell.caster;
    body->timer++;
    switch (body->spell.phase) {
    case SEVEN_COLOR_BEGIN:
        body->timer = 0;
        body->spell.phase++;
        body->direction = FACING_DIRECTION(owner->creature.facing);
        sprite->color.word = COLOR_NEUTRAL;
    /* fallthrough */
    case SEVEN_COLOR_AT_CASTER:
        source_header = NODE_HEADER(owner);
        caster_sprite = source_header->sprite;
        if (get_sprite_attachment_offset(caster_sprite->source, caster_sprite, &frame.offset, 0) != NULL) {
            source_position = source_header->position;
            position->x.w.i = source_position->x.w.i;
            position->y.w.i = source_position->y.w.i;
        } else {
            if (!(source_header->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
            position_or_step = source_header->position;
            source_position = position_or_step;
            position->x.w.i = source_position->x.w.i;
            position->y.w.i = source_position->y.w.i;
        }
        source_z = source_position->z.w.i;
        position->z.w.i = source_z;
        if (!(source_header->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += frame.offset.vx;
            position->y.w.i += frame.offset.vy;
            position->z.w.i += frame.offset.vz;
            if (!(*body->spell.context & ACTION_SPELL_RELEASED)) {
                break;
            }
            target = owner->creature.target;
        } else {
            position->z.w.i = source_z - 64;
            if (!(*body->spell.context & ACTION_SPELL_RELEASED)) {
                break;
            }
            target = owner->creature.target;
        }
        if (target != NULL) {
            body->target = target;
            destination = NODE_HEADER(owner->creature.target)->position;
            target_dx = abs(destination->x.w.i - position->x.w.i);
            frame.offset.vx = target_dx;
            frame.offset.vy = abs(destination->y.w.i - position->y.w.i);
            frame.offset.vz = abs(owner->creature.target->creature.ground_height - position->z.w.i);
            SET_SEVEN_COLOR_TRAVEL_TICKS(body, frame.offset, index);
            position->velocity_x.v = (destination->x.v - position->x.v) / body->duration;
            position->velocity_y.v = (destination->y.v - position->y.v) / body->duration;
            position->velocity_z.v =
                ((owner->creature.target->creature.ground_height << 16) - position->z.v) / body->duration;
            spawn_owner_random_variant_effect(body, position);
            next_phase = body->spell.phase + 1;
        } else {
            index = 0;
            scan_sprite = source_header->sprite;
            tile_x = scan_sprite->tile_x;
            tile_y = scan_sprite->tile_y;
            end_x = tile_x;
            end_y = tile_y;
            while (index < SPELL_ASTRAY_TILE_LIMIT) {
                grid_x = tile_x;
                grid_y = tile_y;
                if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y),
                                                          owner->creature.ground_height,
                                                          body->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }
                position_or_step = &dir_step_x[body->direction];
                step_x = position_or_step;
                step_y = &dir_step_y[body->direction];
                floor_z = sample_terrain_surface_height(tile_center(grid_x + *step_x), tile_center(grid_y + *step_y),
                                                        owner->creature.ground_height - HEIGHT_STEP);
                if (floor_z > TERRAIN_NO_FLOOR || (s16)(floor_z - owner->creature.ground_height) <
                                                      -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }
                index++;
                tile_x += dir_step_x[body->direction];
                tile_y += dir_step_y[body->direction];
                end_y = tile_y;
                end_x = tile_x;
            }
            destination = &frame.destination;
            world_x = end_x * TILE_SIZE + ((dir_step_x[body->direction] + 1) << 5);
            destination->x.w.i = world_x;
            world_y = end_y * TILE_SIZE + ((dir_step_y[body->direction] + 1) << 5);
            destination->y.w.i = world_y;
            destination->z.w.i = position->z.w.i + 32;
            frame.offset.vx = abs(destination->x.w.i - position->x.w.i);
            frame.offset.vy = abs(destination->y.w.i - position->y.w.i);
            frame.offset.vz = abs(destination->z.w.i - position->z.w.i);
            SET_SEVEN_COLOR_TRAVEL_TICKS(body, frame.offset, index);
            position->velocity_x.v = (destination->x.v - position->x.v) / body->duration;
            position->velocity_y.v = (destination->y.v - position->y.v) / body->duration;
            position->velocity_z.v = (destination->z.v - position->z.v) / body->duration;
            spawn_owned_spinning_effect(body, position);
            next_phase = SEVEN_COLOR_FLY_ASTRAY;
        }
        body->spell.phase = next_phase;
        body->timer = 0;
        break;
    case SEVEN_COLOR_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (body->timer >= body->duration) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            body->timer = 0;
            body->spell.phase++;
        }
        break;
    case SEVEN_COLOR_ARRIVE:
        if (body->timer >= 16) {
            body->timer = 0;
            body->spell.phase++;
        }
        break;
    case SEVEN_COLOR_HEAL:
        if (body->timer >= 48) {
            apply_random_hp_gain(owner->creature.target, body->spell.variant, owner);
            body->timer = 0;
            body->spell.phase++;
        }
        break;
    case SEVEN_COLOR_WAIT_PARTS:
        if (body->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(body);
        break;
    case SEVEN_COLOR_FLY_ASTRAY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (body->timer < body->duration) {
            break;
        }
        body->spell.phase = SEVEN_COLOR_WAIT_PARTS;
        body->timer = 0;
    }
    body->child_updates = 0;
}
