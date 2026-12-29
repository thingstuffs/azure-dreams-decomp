#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/flight_line.h"
#include "dungeon/level/tile_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
/* Linked line travel, expanding spiral particles, sprite fades, and nearby status effects. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/effect/shade/fading_effect_set.h"
#include "dungeon/effect.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect/shade.h"
#include "dungeon/level/movement_limits.h"
#include "shared/dungeon_height_query.h"
void (*const dungeon_ovl_188898c_entry)(LinkedPathEffectBody *input_ctrl, ObjectPosition *input_motion, SpriteFrameState *render_data) = update_noapoison_spell;

/* Attempts a status effect on compatible, eligible actors within two tiles of the supplied center. */
void apply_status_to_nearby_actors(s32 x, s32 y, ActorRecord *caster, s32 variant_or_duration) {
    ActorRecord *actor = &dungeon_player_actor->actor;
    x = (s16)x;
    y = (s16)y;
    variant_or_duration = ((u8)variant_or_duration >> 2) + 0x10;
    do {
        if (check_entity_interaction_compatibility(caster, actor) != 0) {
            SpriteFrameState *sprite = NODE_HEADER(actor)->sprite;
            if (abs(sprite->tile_x - x) < 3 && abs(sprite->tile_y - y) < 3 && check_actor_targetable(actor) != 0) {
                s32 duration = variant_or_duration + (generate_random_value() & 3);
                s32 chance = POISON_AREA_THRESHOLD;
                if (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) chance = POISON_BYPASS_LUCK;
                try_apply_poison_effect(actor, chance, duration);
            }
        }
        actor = NODE_BODY(actor->creature.next_actor_header);
    } while (actor != &dungeon_player_actor->actor);
}

/* Expands and fades a sprite while stepping its height by -8, removing it at zero intensity or
   animation completion. */
void advance_fading_effect(GrayscaleFadeSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    u16 scale;
    u8 intensity;

    effect->owner->child_updates++;
    scale = sprite->scale_y;
    intensity = sprite->color.c.b;
    scale += 0x400;
    intensity -= 4;
    sprite->scale_x = sprite->scale_y = scale;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    if (intensity == 0) {
        NODE_MARK_REMOVE(effect);
    }
    position->z.w.i -= 8;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a gray sprite with the supplied intensity at the source coordinates and a small randomized
   height offset. */
void create_randomized_grayscale_effect(LinkedPathEffectBody *owner, ObjectPosition *source_pos, u8 intensity) {
    SpriteFrameState *render_state;
    ObjectPosition *effect_pos;
    ObjectNodeHeader *effect;
    GrayscaleFadeSpriteBody *body;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        render_state = effect->sprite;
        effect->update_callback = advance_fading_effect;
        body = NODE_BODY(effect);
        body->owner = owner;
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = intensity;
        select_record_entry_and_value(render_state, &rising_sprite_entries, 0);
        render_state->scale_x = render_state->scale_y = ONE * 3 / 2;
        render_state->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
        render_state->tpage_abr |= BLEND_ADD_QUARTER;
        render_state->flags = render_state->flags | (SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT);
        register_node(effect, project_sprite_chain);
        effect_pos = effect->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = (source_pos->z.w.i + (rand() % 17)) - 8;
    }
}

/* Emits grayscale particles along three expanding spirals, fades the emission color, and signals
   completion. */
void animate_spiral_grayscale_effect(CoordinateSpriteObjectBody *effect, ObjectPosition *position) {
    s32 radial_product;
    s32 fade_angle;
    s32 grow_angle;
    s32 grow_point;
    s32 fade_angle_fixed;
    s32 grow_angle_fixed;
    u16 angular_speed;
    ObjectFlagBlock *global_flags;

    effect->owner->child_updates++;
    effect->phase_ticks++;
    switch (effect->phase) {
    case SPIRAL_TRAIL_RISE:
        position->z.w.i -= 4;
        create_randomized_grayscale_effect(effect->owner, position, effect->brightness);
        if (effect->phase_ticks < 8) {
            return;
        }
        effect->phase_ticks = 0; effect->phase++;
        return;
    case SPIRAL_TRAIL_WIDEN:
        grow_point = 0;
        grow_angle_fixed = grow_point;
        effect->radius += 6;
        angular_speed = effect->angular_speed + 0x10;
        effect->angular_speed = angular_speed;
        effect->angle += angular_speed;
        do {
            grow_angle = grow_angle_fixed >> 0x10;
            radial_product = (rsin(effect->angle + grow_angle)
                >> 4) * effect->radius;
            position->x.w.i =
                (position->velocity_x.w.i + (radial_product >> 8));
            radial_product = (rcos(effect->angle + grow_angle)
                >> 4) * effect->radius;
            position->y.w.i =
                (position->velocity_y.w.i + (radial_product >> 8));
            if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
                position->z.w.i) == 0) {
                create_randomized_grayscale_effect(effect->owner, position, effect->brightness);
            }
            grow_angle_fixed += 0x05550000;
            grow_point += 1;
        } while (grow_point < 3);
        if (effect->phase_ticks < 0x20) {
            return;
        }
        effect->phase_ticks = 0; effect->phase++;
        return;
    case SPIRAL_TRAIL_DARKEN:
        grow_point = 0;
        fade_angle_fixed = grow_point;
        effect->radius += 6;
        effect->angle = (effect->angle + effect->angular_speed);
        while (grow_point < 3) {
            fade_angle = fade_angle_fixed >> 0x10;
            radial_product = (rsin(effect->angle + fade_angle)
                >> 4) * effect->radius;
            position->x.w.i =
                (position->velocity_x.w.i + (radial_product >> 8));
            radial_product = (rcos(effect->angle + fade_angle)
                >> 4) * effect->radius;
            position->y.w.i =
                (position->velocity_y.w.i + (radial_product >> 8));
            if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
                position->z.w.i) == 0) {
                create_randomized_grayscale_effect(effect->owner, position, effect->brightness);
            }
            fade_angle_fixed += 0x05550000;
            grow_point += 1;
        }
        effect->brightness -= 8;
        if (effect->phase_ticks < 8) {
            return;
        }
        effect->phase_ticks = 0; effect->phase++;
        return;
    case SPIRAL_TRAIL_END:

        effect->owner->ready = 1;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags = &object_flag_block;
        global_flags->flags |= OBJECT_REMOVE_PENDING;
        return;
    default:
        effect->phase = SPIRAL_TRAIL_END;
    }
}

/* Creates a controller for three expanding particle spirals, saving the owner and a copy of the origin
   coordinates. */
void create_grayscale_spiral_effect(LinkedPathEffectBody *owner, ObjectPosition *coords) {
    u32 spell_variant;
    u16 x;
    u16 y;
    u16 z;
    ObjectNodeHeader *object;
    CoordinateSpriteObjectBody *body;
    ObjectPosition *position;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        object->update_callback = animate_spiral_grayscale_effect;
        body = NODE_BODY(object);
        body->phase = SPIRAL_TRAIL_RISE;
        body->phase_ticks = 0;
        spell_variant = owner->spell.variant;
        body->radius = 0;
        body->angle = 0;
        body->angular_speed = 0;
        body->owner = owner;
        body->brightness = 0x40;
        body->spell_variant = spell_variant;
        position = object->position;
        x = coords->x.w.i;
        position->velocity_x.w.i = x;
        position->x.w.i = x;
        y = coords->y.w.i;
        position->velocity_y.w.i = y;
        position->y.w.i = y;
        z = coords->z.w.i;
        position->velocity_z.w.i = z;
        position->z.w.i = z;
    }
}

/* Shrinks and brightens a sprite, then signals its owner and removes it when the animation finishes. */
void shrink_and_brighten_effect(DelayAndFadeParticleBody *particle, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 scale;
    u8 brightness;

    particle->owner->child_updates++;
    scale = sprite->scale_y - 0x400;
    brightness = sprite->color.c.b + 4;
    sprite->scale_x = sprite->scale_y = scale;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        particle->owner->ready = 1;
        NODE_MARK_REMOVE(particle);
    }
}

/* Creates a large gray sprite at the supplied coordinates with a shrinking and brightening callback. */
void create_shrinking_brightening_gray_sprite(LinkedPathEffectBody *owner, ObjectPosition *origin) {
    ObjectNodeHeader *obj;
    DelayAndFadeParticleBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *dst;

    obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != 0) {
        obj->update_callback = shrink_and_brighten_effect;
        sprite = obj->sprite;
        body = NODE_BODY(obj);
        body->owner = owner;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, shrinking_gray_sprite_animation_list, 0);
        sprite->scale_x = sprite->scale_y = ONE * 4;
        sprite->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
        sprite->tpage_abr |= BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
        register_node(obj, project_sprite_chain);
        dst = obj->position;
        dst->x.w.i = origin->x.w.i;
        dst->y.w.i = origin->y.w.i;
        dst->z.w.i = origin->z.w.i;
    }
}

/* Draw Noapoison's line. The tip travels to the target, then the tail follows. */
s32 interpolate_shade_and_queue_line(LinkedPathEffectBody *line_data, SpriteFrameState *unused_sprite)
{
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    LINE_G2 *packet;

    /* Reserve the packet even if its depth later keeps it out of the ordering table. */
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = render_ctx->packetCursor;
    render_ctx->packetCursor = packet + 1;
    setlen(packet, GPU_LINE_G2_LENGTH);
    packet->code = GPU_LINE_G2;

    /* Rebuild the full path from the saved release point and the chosen target. */
    scratch->vertices[LINE_TAIL].vx = line_data->saved.x.w.i;
    scratch->vertices[LINE_TAIL].vy = line_data->saved.y.w.i;
    scratch->vertices[LINE_TAIL].vz = line_data->saved.z.w.i;
    scratch->vertices[LINE_TIP].vx = line_data->target[0].w.i;
    scratch->vertices[LINE_TIP].vy = line_data->target[1].w.i;
    scratch->vertices[LINE_TIP].vz = line_data->target[2].w.i;

    /* The caller advances the spell over 15 ticks. Each end follows its own seven-tick pass. */
    {
        s32 timer = line_data->timer;
        Fixed1616 coord_delta;

        /* Ticks outside 1 through 15 leave both colors untouched and still project the full path. */
        switch (timer) {
        case FLIGHT_LINE_EXTEND_FIRST ... FLIGHT_LINE_EXTEND_LAST:
            /* Hold the gray tail at the release point while the tip advances. */
            ADVANCE_LINE_ENDPOINT(scratch->vertices, LINE_TIP, line_data->timer, coord_delta);
            shade_moving_tip(packet, line_data->timer);
            break;

        case FLIGHT_LINE_FULL:
            /* The tip reached the target on tick 7. Now it turns violet. */
            set_gray_tail(packet);
            set_violet_tip(packet, LINE_VIOLET_RED);
            break;

        case FLIGHT_LINE_RETRACT_FIRST ... FLIGHT_LINE_RETRACT_LAST:
            /* Hold the violet tip at the target until the tail catches up. */
            ADVANCE_LINE_ENDPOINT(scratch->vertices, LINE_TAIL, line_data->timer, coord_delta);
            shade_moving_tail(packet, line_data->timer, LINE_VIOLET_RED);
            break;
        }
    }

    queue_flight_line(scratch, packet);
    return 0;
}

/* spell.phase of the spell. */
enum LinkedPathSpellPhase {
    LINKED_PATH_SPELL_BEGIN = 0,
    LINKED_PATH_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    LINKED_PATH_SPELL_FLY = 2, /* fly to the target for 15 ticks */
    LINKED_PATH_SPELL_BRIGHTEN = 3, /* wait for the shrinking sprite, then create the spirals */
    LINKED_PATH_SPELL_SPREAD = 4, /* wait for the spirals, then try to poison the actors within two tiles */
    LINKED_PATH_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Flies a line to the caster's target or up to 8 tiles ahead, runs two arrival effects there, then tries to poison
 * the actors around that tile. */
void update_noapoison_spell(LinkedPathEffectBody *input_ctrl, ObjectPosition *input_motion, SpriteFrameState *sprite)
{
    ActorRecord *caster;
    ObjectNodeHeader *caster_node;
    Fixed1616 *fallback_xyz;
    SpriteFrameState *target_sprite;
    SpriteFrameState *caster_sprite;
    ObjectPosition *source_motion;
    void *position_or_coord_array;
    ActorRecord *target_actor;
    SVECTOR offsets;
    u16 end_x;
    u16 end_y;
    s32 steps;
    s32 ground_height;
    s32 origin_coord;
    s16 floor_height;
    s16 cell_x;
    s16 cell_y;
    u16 source_z;
    s32 state;

    state = input_ctrl->spell.phase;
    caster = input_ctrl->spell.caster; input_ctrl->timer++;
    switch (state) {
    case LINKED_PATH_SPELL_BEGIN:
        input_ctrl->timer = 0;
        input_ctrl->spell.phase++;
        input_ctrl->direction = FACING_DIRECTION(caster->creature.facing);
        input_ctrl->ready = 0;
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case LINKED_PATH_SPELL_AT_CASTER:
        caster_node = NODE_HEADER(caster);
        if (get_sprite_attachment_offset(caster_node->sprite->source, caster_node->sprite, &offsets, 0) == 0) {
            if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        source_motion = caster_node->position;
        input_motion->x.w.i = source_motion->x.w.i;
        input_motion->y.w.i = source_motion->y.w.i;
        source_z = source_motion->z.w.i;
        input_motion->z.w.i = source_z;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            input_motion->x.w.i += offsets.vx;
            input_motion->y.w.i += offsets.vy;
            input_motion->z.w.i += offsets.vz;
        } else {
            input_motion->z.w.i = source_z - 64;
        }
        if (!(*input_ctrl->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        input_ctrl->saved = *input_motion;
        target_actor = caster->creature.target;
        if (target_actor != 0) {
            ObjectPosition *linked_motion;

            position_or_coord_array = NODE_HEADER(target_actor)->position;
            linked_motion = position_or_coord_array;

            origin_coord = input_motion->x.w.i;
            offsets.vx = abs(linked_motion->x.w.i - origin_coord);

            offsets.vy = abs(linked_motion->y.w.i - input_motion->y.w.i);

            target_actor = caster->creature.target;
            origin_coord = input_motion->z.w.i;
            offsets.vz = abs(target_actor->creature.ground_height - origin_coord);

            target_sprite = NODE_HEADER(caster->creature.target)->sprite;
            input_ctrl->cell_x = target_sprite->tile_x;
            input_ctrl->cell_y = target_sprite->tile_y;

            input_ctrl->target[0].v = linked_motion->x.v;
            input_ctrl->target[1].v = linked_motion->y.v;
            target_actor = caster->creature.target;
            ground_height = (u16)target_actor->creature.ground_height;
            input_ctrl->target[2].w.frac = 0;
            input_ctrl->target[2].w.i = ground_height;

            input_motion->velocity_x.v = (input_ctrl->target[0].v - input_motion->x.v) / FLIGHT_LINE_TICKS;
            input_motion->velocity_y.v = (input_ctrl->target[1].v - input_motion->y.v) / FLIGHT_LINE_TICKS;
            input_motion->velocity_z.v = (input_ctrl->target[2].v - input_motion->z.v) / FLIGHT_LINE_TICKS;
            input_ctrl->timer = 0;
            input_ctrl->spell.phase++;
            break;
        }

        steps = 0;
        caster_sprite = caster_node->sprite;
        cell_x = caster_sprite->tile_x;
        cell_y = caster_sprite->tile_y;
        end_x = cell_x;
        end_y = cell_y;

        do {
            s16 *step_x;
            s32 probe_z;
            s32 direction;
            u16 root_z;
            s32 advance_direction;

            if (is_next_tile_blocked_or_without_floor(tile_origin(cell_x), tile_origin(cell_y),
                caster->creature.ground_height,
                input_ctrl->direction << DIRECTION_SHIFT) != 0) {
                break;
            }

            direction = input_ctrl->direction;
            root_z = caster->creature.ground_height;
            step_x = &dir_step_x[direction];
            probe_z = root_z - HEIGHT_STEP;
            floor_height = sample_terrain_surface_height(tile_center(cell_x + *step_x),
                tile_center(cell_y + dir_step_y[direction]),
                probe_z);
            if (floor_height > TERRAIN_NO_FLOOR) {
                break;
            }
            if ((s16)(floor_height - caster->creature.ground_height) < -SPELL_ASTRAY_MAX_RISE) {
                break;
            }

            advance_direction = input_ctrl->direction;
            steps++;
            cell_x += dir_step_x[advance_direction];
            cell_y += dir_step_y[advance_direction];
            end_x = cell_x;
            end_y = cell_y;
        } while (steps < SPELL_ASTRAY_TILE_LIMIT);

        position_or_coord_array = input_ctrl->target;
        fallback_xyz = position_or_coord_array;
        fallback_xyz[2].v = 0;
        fallback_xyz[1].v = 0;
        input_ctrl->target[0].v = 0;
        fallback_xyz[0].w.i = ((end_x << 16) >> 10) + TILE_SIZE / 2;
        fallback_xyz[1].w.i = ((end_y << 16) >> 10) + TILE_SIZE / 2;
        fallback_xyz[2].w.i = TERRAIN_FROM_TOP;
        fallback_xyz[2].w.i = sample_terrain_surface_height(fallback_xyz[0].w.i, fallback_xyz[1].w.i, TERRAIN_FROM_TOP);
        if (fallback_xyz[2].w.i > TERRAIN_NO_FLOOR) {
            fallback_xyz[2].w.i = input_motion->z.w.i + 32;
        }

        input_motion->velocity_x.v = (input_ctrl->target[0].v - input_motion->x.v) / FLIGHT_LINE_TICKS;
        input_motion->velocity_y.v = (input_ctrl->target[1].v - input_motion->y.v) / FLIGHT_LINE_TICKS;
        input_motion->velocity_z.v = (input_ctrl->target[2].v - input_motion->z.v) / FLIGHT_LINE_TICKS;
        input_ctrl->cell_x = end_x;
        input_ctrl->cell_y = end_y;
        goto advance;

    case LINKED_PATH_SPELL_FLY:
        input_motion->x.v += input_motion->velocity_x.v;
        input_motion->y.v += input_motion->velocity_y.v;
        input_motion->z.v += input_motion->velocity_z.v;
        interpolate_shade_and_queue_line(input_ctrl, sprite);
        if (input_ctrl->timer < FLIGHT_LINE_TICKS) {
            break;
        }
        input_ctrl->timer = 0;
        input_ctrl->spell.phase++;
        create_shrinking_brightening_gray_sprite(input_ctrl, input_motion);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case LINKED_PATH_SPELL_BRIGHTEN:
        if (input_ctrl->ready == 0) {
            break;
        }
        input_ctrl->timer = 0;
        input_ctrl->ready = 0;
        input_ctrl->spell.phase++;
        create_grayscale_spiral_effect(input_ctrl, input_motion);
        break;

    case LINKED_PATH_SPELL_SPREAD:
        if (input_ctrl->ready == 0) {
            break;
        }
        apply_status_to_nearby_actors(input_ctrl->cell_x, input_ctrl->cell_y, caster, input_ctrl->spell.variant);

advance:
        input_ctrl->timer = 0;
        input_ctrl->spell.phase++;
        break;

    case LINKED_PATH_SPELL_WAIT_PARTS:
        if (input_ctrl->child_updates == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(input_ctrl);
        }

    /* fallthrough */
    default:
        break;
    }

    input_ctrl->child_updates = 0;
}
