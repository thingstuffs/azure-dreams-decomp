#include "dungeon/effect/projected_quad_scratch.h"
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
void apply_status_to_nearby_actors(s32 x, s32 y, ActorRecord *caster, s32 flags) {
    ActorRecord *actor = dungeon_player_actor;
    x = (s16)x;
    y = (s16)y;
    flags = ((u8)flags >> 2) + 0x10;
    do {
        if (check_entity_interaction_compatibility(caster, actor) != 0) {
            SpriteFrameState *sprite = NODE_HEADER(actor)->sprite;
            if (abs(sprite->tile_x - x) < 3 && abs(sprite->tile_y - y) < 3 && check_actor_targetable(actor) != 0) {
                s32 amount = flags + (generate_random_value() & 3);
                s32 mode = 0x10;
                if (current_spell_effect_variant == 0xFF) mode = 0xFF;
                try_apply_poison_effect(actor, mode, amount);
            }
        }
        actor = NODE_BODY(actor->creature.next_actor_header);
    } while (actor != dungeon_player_actor);
}

/* Expands and fades a sprite while stepping its height by -8, removing it at zero intensity or
   animation completion. */
void advance_fading_effect(GrayscaleFadeSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    u16 coordinate;
    u8 intensity;

    effect->owner->child_updates++;
    coordinate = sprite->scale_y;
    intensity = sprite->color.c.b;
    coordinate += 0x400;
    intensity -= 4;
    sprite->scale_x = sprite->scale_y = coordinate;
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
        render_state->clut = CLUT_ID(176, 504);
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
    u32 owner_value;
    u16 x;
    u16 y;
    u16 z;
    ObjectNodeHeader *object;
    CoordinateSpriteObjectBody *state;
    ObjectPosition *coord_pairs;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        object->update_callback = animate_spiral_grayscale_effect;
        state = NODE_BODY(object);
        state->phase = SPIRAL_TRAIL_RISE;
        state->phase_ticks = 0;
        owner_value = owner->spell.variant;
        state->radius = 0;
        state->angle = 0;
        state->angular_speed = 0;
        state->owner = owner;
        state->brightness = 0x40;
        state->spell_variant = owner_value;
        coord_pairs = object->position;
        x = coords->x.w.i;
        coord_pairs->velocity_x.w.i = x;
        coord_pairs->x.w.i = x;
        y = coords->y.w.i;
        coord_pairs->velocity_y.w.i = y;
        coord_pairs->y.w.i = y;
        z = coords->z.w.i;
        coord_pairs->velocity_z.w.i = z;
        coord_pairs->z.w.i = z;
    }
}

/* Shrinks and brightens a sprite, then signals its owner and removes it when the animation finishes. */
void shrink_and_brighten_effect(DelayAndFadeParticleBody *state_ref, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 scale;
    u8 brightness;

    state_ref->owner->child_updates++;
    scale = sprite->scale_y - 0x400;
    brightness = sprite->color.c.b + 4;
    sprite->scale_x = sprite->scale_y = scale;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        state_ref->owner->ready = 1;
        NODE_MARK_REMOVE(state_ref);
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
        sprite->clut = CLUT_ID(176, 504);
        sprite->tpage_abr |= BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
        register_node(obj, project_sprite_chain);
        dst = obj->position;
        dst->x.w.i = origin->x.w.i;
        dst->y.w.i = origin->y.w.i;
        dst->z.w.i = origin->z.w.i;
    }
}

/* Returns the end-minus-start difference as a 32-bit value. */
static __inline__ s32 first_delta_s32_s32(s32 end, s32 start)
{
    return end - start;
}

/* Interpolate and shade a line, project its endpoints, and add it to the ordering table. */
s32 interpolate_shade_and_queue_line(LinkedPathEffectBody *line_data, SpriteFrameState *unused_sprite)
{
    s32 timer;
    s32 line_red;
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    LINE_G2 *packet;
    s32 *projection_work_a;
    s32 *projection_work_b;
    Fixed1616 coord_delta;
    s32 bit_mask;
    s32 multiplier;
    s32 coord_y;
    s32 first_z;
    s32 second_z;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    s32 end_clip_x0;
    s32 end_mask;
    s32 end_clip_y0;
    s32 end_clip_z0;
    s32 end_step_x;
    s32 end_step_y;
    s32 end_old_z;
    s32 level;
    s32 start_x0;
    s32 start_mask;
    s32 start_y0;
    s32 start_z0;
    s32 start_step_x;
    s32 start_step_y;
    s32 end_z_2;
    s32 k;
    s32 k23;

    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = render_ctx->packetCursor;
    render_ctx->packetCursor = packet + 1;

    setlen(packet, GPU_LINE_G2_LENGTH);
    packet->code = GPU_LINE_G2;

    scratch->vertices[0].vx = line_data->saved.x.w.i;
    scratch->vertices[0].vy = line_data->saved.y.w.i;
    scratch->vertices[0].vz = line_data->saved.z.w.i;
    scratch->vertices[1].vx = line_data->target[0].w.i;
    scratch->vertices[1].vy = line_data->target[1].w.i;
    scratch->vertices[1].vz = line_data->target[2].w.i;

    timer = line_data->timer;
    switch (timer) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:

        coord_delta.v = first_delta_s32_s32((u16)scratch->vertices[1].vx,
            (end_clip_x0 = (u16)scratch->vertices[0].vx)) << 16;
        coord_delta.v >>= 3;
        coord_delta.v *= line_data->timer + 1;

        end_clip_y0 = (u16)scratch->vertices[0].vy;
        end_mask = 0xFFFF0000;
        end_step_x = (coord_delta.v & end_mask) >> 16;
        coord_delta.w.i = scratch->vertices[1].vy - end_clip_y0;
        coord_delta.v &= end_mask;
        scratch->vertices[1].vx = end_clip_x0 + end_step_x;
        coord_delta.v >>= 3;
        coord_delta.v *= line_data->timer + 1;

        end_old_z = (u16)scratch->vertices[1].vz;
        end_clip_z0 = (u16)scratch->vertices[0].vz;
        end_step_y = coord_delta.w.i;
        coord_delta.w.i = end_old_z - end_clip_z0;
        coord_delta.v &= end_mask;
        scratch->vertices[1].vy = end_clip_y0 + end_step_y;
        coord_delta.v >>= 3;
        coord_delta.v *= line_data->timer + 1;
        end_clip_z0 += coord_delta.w.i;
        scratch->vertices[1].vz = end_clip_z0;

        bit_mask = line_data->timer;
        multiplier = 15;
        level = bit_mask + 1;
        line_red = (level * multiplier);
        multiplier = 23;
        coord_y = level * multiplier;
        level = 0x40;
        packet->r0 = level;
        packet->g0 = level;
        packet->b0 = level;
        level -= (7 - bit_mask) * 8;
        multiplier = line_red + 0x40;
        packet->g1 = level;
        packet->r1 = multiplier;
        multiplier = coord_y + 0x40;
        packet->b1 = multiplier;
        break;
    case 8:

        packet->r0 = 0x40;
        packet->g0 = 0x40;
        packet->b0 = 0x40;
        packet->r1 = 0x7F;
        packet->g1 = 0;
        packet->b1 = 0xFF;
        break;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:

        coord_delta.v = first_delta_s32_s32((u16)scratch->vertices[1].vx,
            (start_x0 = (u16)scratch->vertices[0].vx)) << 16;
        coord_delta.v >>= 3;
        coord_delta.v *= line_data->timer - 7;

        start_y0 = (u16)scratch->vertices[0].vy;
        start_mask = 0xFFFF0000;
        start_step_x = (coord_delta.v & start_mask) >> 16;
        coord_delta.w.i = scratch->vertices[1].vy - start_y0;
        coord_delta.v &= start_mask;
        scratch->vertices[0].vx = start_x0 + start_step_x;
        coord_delta.v >>= 3;
        coord_delta.v *= line_data->timer - 7;

        end_z_2 = (u16)scratch->vertices[1].vz;
        start_z0 = (u16)scratch->vertices[0].vz;
        start_step_y = coord_delta.w.i;
        coord_delta.w.i = end_z_2 - start_z0;
        coord_delta.v &= start_mask;
        scratch->vertices[0].vy = start_y0 + start_step_y;
        coord_delta.v >>= 3;
        coord_delta.v *= line_data->timer - 7;
        start_z0 += coord_delta.w.i;
        scratch->vertices[0].vz = start_z0;

        coord_y = line_data->timer;
        k = 15;
        bit_mask = coord_y - 7;
        line_red = (bit_mask * k);
        k23 = 23;
        bit_mask *= k23;
        packet->g1 = 0;
        packet->g0 = (k - coord_y) * 8;
        multiplier = 0x7F;
        packet->r1 = multiplier;
        multiplier = 0xFF;
        packet->b1 = multiplier;
        multiplier = line_red + 0x40;
        packet->r0 = multiplier;
        multiplier = bit_mask + 0x40;
        packet->b0 = multiplier;
        break;
    }

    projection_work_a = &scratch->depth_cue;
    projection_work_b = &scratch->gte_flag;
    /* The projector reads a short vector and writes the screen pair as one word. */
    first_z = RotTransPers(&scratch->vertices[0],
                            &scratch->screen[0].word, projection_work_a, projection_work_b);
    scratch->start_depth = first_z;
    second_z = RotTransPers(&scratch->vertices[1],
                             &scratch->screen[1].word, projection_work_a, projection_work_b);
    scratch->end_depth = second_z;

    packet->x0 = scratch->screen[0].parts.x;
    packet->y0 = scratch->screen[0].parts.y;
    packet->x1 = scratch->screen[1].parts.x;
    packet->y1 = scratch->screen[1].parts.y;

    scratch->ot_index = (scratch->start_depth + scratch->end_depth) / 2;
    if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {

        addPrim(&scratch->ordering_table[scratch->ot_index], packet);
    }

    return 0;
}

/* spell.phase of the spell. */
enum LinkedPathSpellPhase {
    LINKED_PATH_SPELL_BEGIN = 0,
    LINKED_PATH_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    LINKED_PATH_SPELL_FLY = 2, /* fly to the target for 15 ticks */
    LINKED_PATH_SPELL_BRIGHTEN = 3, /* wait until the first sprite is done, then create the second */
    LINKED_PATH_SPELL_SPREAD = 4, /* wait until the second one is done, then set the status around the tile */
    LINKED_PATH_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Moves a line effect to a linked actor or forward tile, runs two arrival effects, and applies a nearby status effect. */
void update_noapoison_spell(LinkedPathEffectBody *input_ctrl, ObjectPosition *input_motion, SpriteFrameState *sprite)
{
    ActorRecord *root;
    ObjectNodeHeader *root_prefix;
    Fixed1616 *target_2;
    /* The target sprite and direction step share one temporary. */
    void *lookup;
    SpriteFrameState *target_sprite;
    SpriteFrameState *prefix_sprite;
    ObjectPosition *source_motion;
    void *destination;
    ActorRecord *linked_root;
    ActorRecord *linked_root_3;
    SVECTOR offsets;
    u16 end_x;
    u16 end_y;
    s32 steps;
    s32 coord_diff;
    s32 origin_coord;
    s16 floor_height;
    s16 cell_x;
    s16 cell_y;
    u16 source_z;
    s32 state;

    state = input_ctrl->spell.phase;
    root = input_ctrl->spell.caster; input_ctrl->timer++;
    switch (state) {
    case LINKED_PATH_SPELL_BEGIN:
        input_ctrl->timer = 0;
        input_ctrl->spell.phase++;
        input_ctrl->direction = FACING_DIRECTION(root->creature.facing);
        input_ctrl->ready = 0;
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case LINKED_PATH_SPELL_AT_CASTER:
        root_prefix = NODE_HEADER(root);
        if (get_sprite_attachment_offset(root_prefix->sprite->source, root_prefix->sprite, &offsets, 0) == 0) {
            if (!(root_prefix->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        source_motion = root_prefix->position;
        input_motion->x.w.i = source_motion->x.w.i;
        input_motion->y.w.i = source_motion->y.w.i;
        source_z = source_motion->z.w.i;
        input_motion->z.w.i = source_z;
        if (!(root_prefix->sprite->flags & SPRITE_OFFSCREEN)) {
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
        linked_root = root->creature.target;
        if (linked_root != 0) {
            ObjectPosition *linked_motion;

            destination = NODE_HEADER(linked_root)->position;
            linked_motion = destination;

            origin_coord = input_motion->x.w.i;
            offsets.vx = abs(linked_motion->x.w.i - origin_coord);

            offsets.vy = abs(linked_motion->y.w.i - input_motion->y.w.i);

            linked_root = root->creature.target;
            origin_coord = input_motion->z.w.i;
            offsets.vz = abs(linked_root->creature.ground_height - origin_coord);

            linked_root_3 = root->creature.target;
            lookup = NODE_HEADER(linked_root_3)->sprite;
            target_sprite = lookup;
            input_ctrl->cell_x = target_sprite->tile_x;
            input_ctrl->cell_y = target_sprite->tile_y;

            input_ctrl->target[0].v = linked_motion->x.v;
            input_ctrl->target[1].v = linked_motion->y.v;
            linked_root = root->creature.target;
            coord_diff = (u16)linked_root->creature.ground_height;
            input_ctrl->target[2].w.frac = 0;
            input_ctrl->target[2].w.i = coord_diff;

            input_motion->velocity_x.v = (input_ctrl->target[0].v - input_motion->x.v) / 15;
            input_motion->velocity_y.v = (input_ctrl->target[1].v - input_motion->y.v) / 15;
            input_motion->velocity_z.v = (input_ctrl->target[2].v - input_motion->z.v) / 15;
            input_ctrl->timer = 0;
            input_ctrl->spell.phase++;
            break;
        }

        steps = 0;
        prefix_sprite = root_prefix->sprite;
        cell_x = prefix_sprite->tile_x;
        cell_y = prefix_sprite->tile_y;
        end_x = cell_x;
        end_y = cell_y;

        do {
            s16 *step_x;
            s32 height;
            s32 direction;
            u16 root_z;
            s32 direction_2;

            if (is_next_tile_blocked_or_without_floor(tile_origin(cell_x), tile_origin(cell_y),
                root->creature.ground_height,
                input_ctrl->direction << 9) != 0) {
                break;
            }

            direction = input_ctrl->direction;
            root_z = root->creature.ground_height;
            lookup = &dir_step_x[direction];
            step_x = lookup;
            height = root_z - 32;
            floor_height = sample_terrain_surface_height(tile_center(cell_x + *step_x),
                tile_center(cell_y + *(&dir_step_y[direction])),
                height);
            if (floor_height > TERRAIN_NO_FLOOR) {
                break;
            }
            if ((s16)(floor_height - root->creature.ground_height) < -63) {
                break;
            }

            direction_2 = input_ctrl->direction;
            steps++;
            cell_x += dir_step_x[direction_2];
            cell_y += dir_step_y[direction_2];
            end_x = cell_x;
            end_y = cell_y;
        } while (steps < 8);

        destination = input_ctrl->target;
        target_2 = destination;
        target_2[2].v = 0;
        target_2[1].v = 0;
        input_ctrl->target[0].v = 0;
        target_2[0].w.i = ((end_x << 16) >> 10) + TILE_SIZE / 2;
        target_2[1].w.i = ((end_y << 16) >> 10) + TILE_SIZE / 2;
        target_2[2].w.i = TERRAIN_FROM_TOP;
        target_2[2].w.i = sample_terrain_surface_height(target_2[0].w.i, target_2[1].w.i, TERRAIN_FROM_TOP);
        if (target_2[2].w.i > TERRAIN_NO_FLOOR) {
            target_2[2].w.i = input_motion->z.w.i + 32;
        }

        input_motion->velocity_x.v = (input_ctrl->target[0].v - input_motion->x.v) / 15;
        input_motion->velocity_y.v = (input_ctrl->target[1].v - input_motion->y.v) / 15;
        input_motion->velocity_z.v = (input_ctrl->target[2].v - input_motion->z.v) / 15;
        input_ctrl->cell_x = end_x;
        input_ctrl->cell_y = end_y;
        goto advance;

    case LINKED_PATH_SPELL_FLY:
        input_motion->x.v += input_motion->velocity_x.v;
        input_motion->y.v += input_motion->velocity_y.v;
        input_motion->z.v += input_motion->velocity_z.v;
        interpolate_shade_and_queue_line(input_ctrl, sprite);
        if (input_ctrl->timer < 15) {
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
        apply_status_to_nearby_actors(input_ctrl->cell_x, input_ctrl->cell_y, root, input_ctrl->spell.variant);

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
