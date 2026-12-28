#include "dungeon/level/tile_flags.h"
#include "shared/audio_commands.h"
/* Rotating linked particles and their travel toward an actor or terrain endpoint. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/travel/update_rotating_fading_effect.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/travel.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_property_flags.h"
#include "dungeon/actor.h"

void (*const dungeon_ovl_18ca83c_entry)(TargetTravelStatusBody *effect, ObjectPosition *motion, SpriteFrameState *appearance) = update_deheal_spell;

/* Adds a random actor value delta with an optional eighth bonus, clamps it, displays a popup, and
   applies it. */
void apply_large_random_water_hp_gain(ActorRecord *target, s32 amount_input, ActorRecord *owner) {
    s32 base_amount;
    s32 adjusted_amount;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WATER, owner) == 0) {
        base_amount = get_random_scaled_value(amount_input & 0xFF) + 16;
        adjusted_amount = base_amount;
        if (target->creature.hp & 2) {
            adjusted_amount = base_amount + ((s16)base_amount >> 3);
        }
        target->creature.hp_delta += adjusted_amount;
        cap_hp_delta_at_max_hp(target);
        base_amount = POPUP_FLASHING | 4;
        create_actor_value_popup(base_amount, target, target->creature.hp_delta, 1);
        apply_actor_hp_delta(target);
    }
}

/* Delays a rotating sprite, eases it to its destination, expands and fades it, then plays its final
   animation. */
void update_rotating_fading_effect(RandomizedTargetEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 quarter_turn;
    s32 rot;
    s32 rand_value;
    s32 rounded_random;
    s32 z_upper;
    u16 scale;
    s32 brightness;
    effect->owner->active_children++;
    effect->elapsed_ticks++;
    sprite->angle_z += 0x10;
    rot = sprite->angle_z;
    sprite->angle_z = rot & ANGLE_MASK;
    switch (effect->phase) {
    case 0:
        if (effect->elapsed_ticks < effect->delay_ticks) {
            break;
        }
        effect->elapsed_ticks = 0; effect->phase++;
        register_node(NODE_HEADER(effect), project_sprite_chain);
        return;

    case 1:
        quarter_turn = 0x400;
        position->x.v =
            effect->start_x
        + ((rsin((quarter_turn / effect->quarter_turn_ticks)
            * effect->elapsed_ticks) >> 4)
            * (effect->offset_x >> 8));
        position->y.v =
            effect->start_y
        + ((rsin((quarter_turn / effect->quarter_turn_ticks)
            * effect->elapsed_ticks) >> 4)
            * (effect->offset_y >> 8));
        position->z.v =
            effect->start_z
        + ((rsin((quarter_turn / effect->quarter_turn_ticks)
            * effect->elapsed_ticks) >> 4)
            * (effect->offset_z >> 8));
        if (effect->elapsed_ticks < effect->quarter_turn_ticks) {
            break;
        }
        effect->elapsed_ticks = 0; effect->phase++;
        return;

    case 2:
        rand_value = rand();
        z_upper = (u16)position->z.w.i - 1;
        rounded_random = rand_value;
        position->z.w.i = z_upper - (rand_value % 4);

        sprite->color.c.b = brightness = sprite->color.c.b - 8;
        scale = sprite->scale_y + 0x100;
        sprite->scale_x = sprite->scale_y = scale;
        sprite->color.c.r = sprite->color.c.g = brightness;
        if (scale < 0x1801) {
            break;
        }
        effect->phase++;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tpage_abr |= BLEND_ADD;
        select_record_entry_and_value(sprite, &fading_sprite_entries, 0);
        return;

    case 3:
        advance_sprite_animation_and_textures(sprite);
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }

    /* fallthrough */
    case 4:
    default:
        NODE_MARK_REMOVE(effect);
        break;
    }
}

/* Creates a small white sprite with a random rotation and a destination scattered around the given center. */
ObjectNodeHeader *create_randomized_target_effect(TargetTravelStatusBody *owner, ObjectPosition *start, ObjectPosition *center, s16 index)
{
    s16 amplitude;
    s32 angle_x;
    s32 angle_y;
    ObjectNodeHeader *obj;
    RandomizedTargetEffectBody *data;
    SpriteFrameState *sprite;
    ObjectPosition *position;

    obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        s32 trig_x_2;

        data = NODE_BODY(obj);
        obj->update_callback = update_rotating_fading_effect;
        data->owner = owner;
        data->phase = 0;
        data->elapsed_ticks = 0;
        data->quarter_turn_ticks = owner->travel_ticks;

        amplitude = rand() % 48;
        angle_x = rand() % 0x1000;
        angle_y = rand() % 0x1000;

        data->start_x = start->x.v;
        data->start_y = start->y.v;
        data->start_z = start->z.v;

        {
            s32 trig_x, trig_y;
            s32 raw_trig_x;
            s32 sample_angle;
            raw_trig_x = rsin(angle_x);
            sample_angle = angle_y;
            trig_x = raw_trig_x;
            trig_y = rsin(sample_angle);
            trig_x >>= 4;
            trig_y >>= 4;
            data->target_x = center->x.v +
                (trig_x * trig_y * amplitude);
        }

        {
            s32 trig_x, trig_y;
            s32 raw_trig_x;
            s32 sample_angle;
            raw_trig_x = rsin(angle_x);
            sample_angle = angle_y;
            trig_x = raw_trig_x;
            trig_y = rcos(sample_angle);
            trig_x >>= 4;
            trig_y >>= 4;
            data->target_y = center->y.v +
                (trig_x * trig_y * amplitude);
        }

        trig_x_2 = rcos(angle_x);
        data->target_z = center->z.v +
            (((trig_x_2 >> 4) * amplitude) << 8);

        data->offset_x = data->target_x - start->x.v;
        data->offset_y = data->target_y - start->y.v;
        data->offset_z = data->target_z - start->z.v;

        sprite = obj->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xFF;
        sprite->scale_x = sprite->scale_y = 0x300;
        sprite->angle_z = rand() % 0x1000;
        sprite->clut = CLUT_ID(96, 504);
        sprite->source = randomized_target_effect_sprite_source;
        sprite->flags |= SPRITE_OWN_CLUT;
        sprite->tpage_abr |= BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = obj->position;
        position->x.v = start->x.v;
        position->y.v = start->y.v;
        position->z.v = start->z.v;
        return obj;
    }
    return NULL;
}

/* spell.phase of the spell that raises a value of its target. */
enum TargetTravelSpellPhase {
    TARGET_TRAVEL_BEGIN = 0, /* set the ticks */
    TARGET_TRAVEL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim and create the parts */
    TARGET_TRAVEL_FLY = 2, /* fly to the target */
    TARGET_TRAVEL_RAISE = 3, /* wait 40 ticks, then raise the value of the target */
    TARGET_TRAVEL_WAIT_PARTS = 4, /* wait until no part was updated, then remove */
    TARGET_TRAVEL_FLY_ASTRAY = 5, /* without a target, fly ahead */
    TARGET_TRAVEL_WAIT_ASTRAY = 6, /* wait 40 ticks, then go to WAIT_PARTS */
};

/* Runs a healing spell: 32 particles fly from the caster to the target, then restore its HP; with no target they fly
 * ahead. */
void update_deheal_spell(TargetTravelStatusBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    ObjectPosition fallback;
    SVECTOR offset;
    ObjectPosition *destination;
    s32 target_x_dist;
    s32 index;
    s32 axis_dist;
    s32 origin_coord;
    SpriteFrameState *source_info;
    ObjectNodeHeader *source_record;
    ActorRecord *source;
    ActorRecord *target;
    ObjectPosition *source_pos;

    source = effect->spell.caster;
    effect->phase_ticks++;
    switch (effect->spell.phase) {
    case TARGET_TRAVEL_BEGIN:
        effect->phase_ticks = 0;
        effect->spell.phase++;
        effect->direction = FACING_DIRECTION(source->creature.facing);
        sprite->color.word = COLOR_NEUTRAL;
    /* fallthrough */
    case TARGET_TRAVEL_AT_CASTER:
        source_record = NODE_HEADER(source);
        source_info = source_record->sprite;
        if (get_sprite_attachment_offset(source_info->source, source_info, &offset, 0) == 0) {
            if (!(source_record->sprite->flags & SPRITE_OFFSCREEN)) {
                effect->active_children = 0;
                return;
            }
        }
        source_pos = source_record->position;
        motion->x.w.i = source_pos->x.w.i;
        motion->y.w.i = source_pos->y.w.i;
        motion->z.w.i = source_pos->z.w.i;
        if (!(source_record->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += offset.vx;
            motion->y.w.i += offset.vy;
            motion->z.w.i += offset.vz;
        } else {
            motion->z.w.i -= 0x40;
        }
        if (!(*effect->spell.context & ACTION_SPELL_RELEASED)) {
            effect->active_children = 0;
            return;
        }
        target = source->creature.target;
        index = 1;
        if (target != 0) {
            destination = NODE_HEADER(target)->position;
            target_x_dist = destination->x.w.i;
            target_x_dist -= motion->x.w.i;
            if (target_x_dist < 0) {
                target_x_dist = 0 - target_x_dist;
            }
            offset.vx = target_x_dist;
            axis_dist = destination->y.w.i;
            origin_coord = motion->y.w.i;
            axis_dist -= origin_coord;
            axis_dist = abs(axis_dist);
            offset.vy = axis_dist;
            origin_coord = motion->z.w.i;
            origin_coord += 0x20;
            axis_dist = destination->z.w.i - origin_coord;
            axis_dist = abs(axis_dist);
            offset.vz = axis_dist;
            effect->travel_ticks = target_x_dist;
            do {
                if ((&offset.vx)[index] > effect->travel_ticks) {
                    effect->travel_ticks = (&offset.vx)[index];
                }
                index++;
            } while (index < 3);
            effect->travel_ticks = (effect->travel_ticks >> 4) + (effect->travel_ticks >> 5);
            if (effect->travel_ticks == 0) {
                effect->travel_ticks = 1;
            }
            motion->velocity_x.v = (destination->x.v - motion->x.v) / effect->travel_ticks;
            motion->velocity_y.v = (destination->y.v - motion->y.v) / effect->travel_ticks;
            motion->velocity_z.v = (destination->z.v - motion->z.v) / effect->travel_ticks;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            effect->spell.phase++;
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
            path_y = source_record->sprite->tile_y;
            path_x = source_record->sprite->tile_x;
            saved_y = path_y;
            last_x = path_x;
            while (index < 8) {
                grid_x = path_x;
                grid_y = path_y;
                if (is_next_tile_blocked_or_without_floor(tile_origin(grid_x), tile_origin(grid_y),
                        source->creature.ground_height,
                        effect->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }
                floor_height = sample_terrain_surface_height(tile_center(grid_x
                    + dir_step_x[effect->direction]), tile_center(grid_y
                    + dir_step_y[effect->direction]), source->creature.ground_height - HEIGHT_STEP);
                if (floor_height > TERRAIN_NO_FLOOR ||
                    (s16)(floor_height - source->creature.ground_height) < -63) {
                    break;
                }
                index++;
                path_x += dir_step_x[effect->direction];
                path_y += dir_step_y[effect->direction];
                saved_y = path_y;
                last_x = path_x;
            }
            destination = &fallback;
            dest_x = ((last_x << 16) >> 10) + ((dir_step_x[effect->direction] + 1) << 5);
            destination->x.w.i = dest_x;
            dest_y = ((saved_y << 16) >> 10) + ((dir_step_y[effect->direction] + 1) << 5);
            destination->y.w.i = dest_y;
            destination->z.w.i = motion->z.w.i + 32;
            offset.vx = abs(destination->x.w.i - motion->x.w.i);
            offset.vy = abs(destination->y.w.i - motion->y.w.i);
            offset.vz = abs(destination->z.w.i - motion->z.w.i);
            effect->travel_ticks = offset.vx;
            for (index = 1; index < 3; index++) {
                if ((&offset.vx)[index] > effect->travel_ticks) {
                    effect->travel_ticks = (&offset.vx)[index];
                }
            }
            effect->travel_ticks = (effect->travel_ticks >> 4) + (effect->travel_ticks >> 5);
            if (effect->travel_ticks == 0) {
                effect->travel_ticks = 1;
            }
            motion->velocity_x.v = (destination->x.v - motion->x.v) / effect->travel_ticks;
            motion->velocity_y.v = (destination->y.v - motion->y.v) / effect->travel_ticks;
            motion->velocity_z.v = (destination->z.v - motion->z.v) / effect->travel_ticks;
            effect->spell.phase = TARGET_TRAVEL_FLY_ASTRAY;
        }
        for (index = 0x1F; index >= 0; index--) {
            effect->children[index] = create_randomized_target_effect(effect, motion, destination, index);
        }
        effect->phase_ticks = 0;
        break;
    case TARGET_TRAVEL_RAISE:
        if (effect->phase_ticks < 0x28) {
            break;
        }
        apply_large_random_water_hp_gain(source->creature.target, effect->spell.variant, source);
        effect->phase_ticks = 0;
        effect->spell.phase++;
        break;
    case TARGET_TRAVEL_WAIT_PARTS:
        if (effect->active_children != 0) {
            break;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(effect);
        break;
    case TARGET_TRAVEL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (effect->phase_ticks < effect->travel_ticks) {
            break;
        }
        effect->phase_ticks = 0;
        effect->spell.phase++;
        break;
    case TARGET_TRAVEL_FLY_ASTRAY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if (effect->phase_ticks < effect->travel_ticks) {
            break;
        }
        effect->phase_ticks = 0;
        effect->spell.phase++;
        break;
    case TARGET_TRAVEL_WAIT_ASTRAY:
        if (effect->phase_ticks < 0x28) {
            break;
        }
        effect->spell.phase = TARGET_TRAVEL_WAIT_PARTS;
        effect->phase_ticks = 0;
    /* fallthrough */
    default:
        break;
    }
    effect->active_children = 0;
}
