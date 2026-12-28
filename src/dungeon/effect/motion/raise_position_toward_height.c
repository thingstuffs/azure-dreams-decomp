#include "shared/sprite_part_command.h"
#include "shared/object_node_flags.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/audio_commands.h"
/* Level reduction attempts, terrain-seeking particles, randomized drawing, and target effects. */
#include "dungeon/effect/motion/lodown_sprite_source.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_effect_views.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "modules/dungeon_native_abi.h"
#include "shared/entity_height_offsets.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "dungeon/effect.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/motion/shuffled_sprite_clear.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"
#include "dungeon/system.h"

void (*const dungeon_192a800_entry)(struct LoDownSpell *, struct ObjectPosition *, struct SpriteFrameState *) = update_lodown_spell;

/* Place in video memory of the copy of the target. The child effect that clears the copy starts from it too. */
const Rect lodown_copy_rect = {832,256,96,88};
const Rect rising_clear_cell_rect = {832,256,2,2};

#include "dungeon/effect/screen.h"
#include "dungeon/system/random_range.h"

/* Runs action 0x53 on the target after state and threshold checks. */
/* Attempts to lower the target's level after a random threshold check and displays the fallback result
   on failure. */
void try_lower_actor_level(ActorRecord *target, s32 threshold_arg, ActorRecord *owner_context) {
    s32 value_index;
    s32 threshold;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WIND, owner_context) != 0) {
        return;
    }

    value_index = (s16)(random_dungeon_range_16(0, target->creature.luck) - 16);
    threshold = threshold_arg & 0xFF;
    if (value_index < threshold) {
        if (lower_entity_level(target, 1) != 0) {
            return;
        }
    } else if (threshold == 0xFF) {
        if (lower_entity_level(target, 1) != 0) {
            return;
        }
    }

    display_message_after_actor_name(target, level_not_decreased_suffix);
    create_actor_value_popup(0x53, target, POPUP_LABEL_MISS, 1); /* with a label only the palette, 3, is used */
}

/* Projects each linked point and queues a brightness-scaled shaded tile followed by a draw-mode packet for it. */
s32 draw_dimmed_height_effect_points(PointRecord *first_point, ObjectPosition *first_position, SpriteFrameState *unused_sprite)
{
    PointRecord *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    void *packet_start;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *tile;
    DR_MODE *draw_mode;
    GpuContext *final_render_ctx;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    for (;;) {
        tile = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = tile + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &tile->xy,
                                       &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile->color.word = point->color;

            tile->color.c.r = tile->color.c.r * point->brightness / 256;

            tile->color.c.g = tile->color.c.g * point->brightness / 256;

            tile->color.c.b = tile->color.c.b * point->brightness / 256;

            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(0, 1, 0, 0);
            SetDrawMode(draw_mode, 0, 0, draw_page, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != 0) {
            point = NODE_BODY(next_node);
            position = next_node->position;
            continue;
        }

        break;
    }

    final_render_ctx = render_state->draw_buffer;
    final_render_ctx->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Position slots: three 4-byte slots with only the second halfword used (x +2, y +6, z +0xA);
 * the z slot's word is also bumped as one s32 (+0x20000 raises z by 2). */

/*
 * Raises Z by 0x20000 plus 12-bit jitter while below sampled terrain height, subtracts eight from
 * the timer, and flags removal when its signed value is zero or negative.
 */
void fall_and_fade_capture_point(PointRecord *point, ObjectPosition *position)
{
    lodown_children_updated = 1;
    if (position->z.w.i <
        sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                      position->z.w.i + 2)) {
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }

    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Spawn an effect object under the parent node, placed at the parent's
 * position plus a random jitter (0..31 per axis) and the given offsets (minus half the jitter range). */
void spawn_falling_capture_point(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x,
                   s16 offset_y, s16 offset_z) {
    u32 color = field_28;
    ObjectNodeHeader *spawned;
    PointRecord *fields;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 bias_x;
    s16 bias_y;
    s16 bias_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    /* the parent's next slot is the list head the new node links behind */
    spawned = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (spawned != 0) {
        spawned->update_callback = fall_and_fade_capture_point;
        jitter_x = rand() & 0x1F;
        position_x = parent->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 0x10;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = parent->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 0x10;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = parent->position->z.w.i;
        fields = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 0x10;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        fields->direction = field_34;
        fields->brightness = field_52;
        register_node(spawned, draw_dimmed_height_effect_points);
        fields->color = color;
    }
}

/* Returns a random value in [0, limit), or zero when limit is zero. Rejection sampling: the rand() bits are masked
 * to the smallest bit range that covers limit (2, 4, 6, 8, 12 or 16 bits) and redrawn until below limit. */
s32 random_below_limit(s32 limit) {
    s32 sample;

    sample = 0;
    if (limit != 0) {
        if (limit < 5) {
            do {
                sample = (rand() & 0xC) >> 2;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x11) {
            do {
                sample = (rand() & 0xF0) >> 4;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x41) {
            do {
                sample = (rand() & 0xFC) >> 2;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x101) {
            do {
                sample = (rand() & 0xFF0) >> 4;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x1001) {
            do {
                sample = rand() & 0xFFF;
            } while (sample >= limit);
            return sample;
        }
        do {
            sample = rand() & 0xFFFF;
        } while (sample >= limit);
    }

    return sample;
}


/* Body of the spell LoDown (SPELL_LODOWN), which lowers the level of its target. */
typedef struct LoDownSpell {
    SpellEffectHeader spell;
    /* PAD: Bytes 0x0C-0x77, 0x7C-0x7D, 0x80-0x81, 0x84-0x87, 0x8C-0x8F, 0x92-0x95 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_C[0x6C];
    u16 target_z; /* height that the sprite flies to */
    u8 draw_flags; /* value 4: the sprite node is registered for drawing */
    s8 steps_left;
    u8 pad_7C[0x2];
    s16 direction;
    u8 pad_80[0x2];
    s16 phase_ticks;
    u8 pad_84[0x4];
    s16 travel_steps;
    s16 travel_steps_squared;
    u8 pad_8C[0x4];
    s16 child_done; /* set by update_shuffled_rect_clear_effect through its parent */
    u8 pad_92[0x4];
    SpritePartTexture part;
    u8 tile_x; /* tile in front of the caster; written, never read */
    u8 tile_y;
} LoDownSpell;


/*
 * Moves and rescales the captured sprite through staged motion, then shuffles 48 column indices
 * and 44 row indices to clear its VRAM area over 44 updates. Signals the linked state and flags
 * removal when the clearing sequence finishes.
 */
void update_shuffled_rect_clear_effect(ShuffledSpriteClearBody *effect, ObjectPosition *position, struct SpriteFrameState *sprite)
{
    Rect rect;
    Rect draw_rect;
    SignedPair16 center;
    ObjectPosition *source_position;
    s32 entry;
    u8 *shuffle_order;
    u8 *row_slot;
    u8 *column_slot;
    u8 saved_entry;
    s32 order_index;
    s32 state;
    u8 *column_cursor;
    u8 *row_cursor;

    rect = lodown_copy_rect;
    draw_rect = rising_clear_cell_rect;
    state = effect->state;
    lodown_children_updated = 1;

    switch (state) {
    case 0:
        center.x = rect.x + (rect.w >> 1);
        center.y = rect.y + 0x48;
        draw_transformed_sprite_with_clip_rect(effect->target, &rect, &center, 1, 1);

        source_position = NODE_HEADER(effect->target)->position;
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;

        sprite->scale_x -= 0x20;
        sprite->scale_y += 0x80;
        effect->timer++;
        if (effect->timer < 0x28) {
            return;
        }
        effect->timer = 0; effect->state++;
        return;

    case 1:
        sprite->scale_x += 0x140;
        position->z.v -= WORLD_UNITS(20);
        sprite->scale_y -= 0x500;
        effect->timer++;
        if (effect->timer < 4) {
            return;
        }
        effect->timer = 0; effect->state++;
        return;

    case 2:
        position->z.v -= WORLD_UNITS(16);
        sprite->scale_y -= ONE / 8; sprite->scale_x += ONE / 8;
        effect->state++;
        return;

    case 3:
        position->z.v += WORLD_UNITS(24);
        sprite->scale_y += 0x300; sprite->scale_x -= 0x300;
        effect->state++;
        return;

    case 4:
        position->z.v -= WORLD_UNITS(8);
        sprite->scale_y -= 0x100; sprite->scale_x += 0x100;
        effect->state++;
        return;

    case 5:
        entry = 0x2F;
        column_cursor = shuffled_clear_column_order;
        column_cursor += 0x2F;
        while (entry >= 0) {
            *column_cursor = entry;
            entry--;
            column_cursor--;
        }

        entry = 0x2B;
        row_cursor = shuffled_clear_row_order;
        row_cursor += 0x2B;
        while (entry >= 0) {
            *row_cursor = entry;
            entry--;
            row_cursor--;
        }

        for (entry = 0; entry < 0x30; entry++) {
            shuffle_order = shuffled_clear_column_order;
            column_slot = shuffle_order + entry;
            saved_entry = *column_slot;
            order_index = random_below_limit(0x30);
            *column_slot = shuffle_order[order_index];
            shuffle_order[order_index] = saved_entry;
        }
        for (entry = 0; entry < 0x2C; entry++) {
            shuffle_order = shuffled_clear_row_order;
            row_slot = shuffle_order + entry;
            saved_entry = *row_slot;
            order_index = random_below_limit(0x2C);
            *row_slot = shuffle_order[order_index];
            shuffle_order[order_index] = saved_entry;
        }

        shuffled_clear_pixel_block[0] = 0;
        shuffled_clear_pixel_block[1] = 0;
        shuffled_clear_pixel_block[2] = 0;
        shuffled_clear_pixel_block[3] = 0;
        effect->timer = 0;
        effect->state++;
                        /* fallthrough */

    case 6:
    {
        u32 *draw_data;

        for (entry = 0; entry < 0x30; entry++) {
            draw_rect.x = shuffled_clear_column_order[entry] * 2 + 0x340;
            order_index = entry + effect->timer;
            if (order_index >= 0x2C) {
                order_index -= 0x2C;
            }
            draw_data = shuffled_clear_pixel_block;
            draw_rect.y = shuffled_clear_row_order[order_index] * 2 + 0x100;
            LoadImage(&draw_rect, draw_data);
        }

        effect->timer++;
        if (effect->timer < 0x2C) {
            return;
        }
        effect->parent->child_done = 1;
        (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
    }
}

const UnalignedDirectionSteps rising_effect_octant_offsets = {{{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,65504},{0,65504},{32,65504}}};


/* spell.phase of the spell LoDown. */
enum LoDownSpellPhase {
    LODOWN_BEGIN = 0,
    LODOWN_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    LODOWN_FLY = 2, /* fly to the target; at a wall or without a target go to the end */
    LODOWN_COPY_TARGET = 3, /* draw the target into an image, create the copy after four ticks */
    LODOWN_TINT_TARGET = 4, /* tint the target and back in 100 ticks */
    LODOWN_RELEASE = 5, /* wait for the end of the copy, let the target move again and lower its level */
    LODOWN_FINISH = 8, /* wait until no part was updated, then remove */
};

/* Updates a moving effect, its target animation, and cleanup state. */
void update_lodown_spell(LoDownSpell *effect, ObjectPosition *motion_arg, SpriteFrameState *sprite_arg)
{
    SpritePartTexture *source_part;
    s32 part_tpage;
    SVECTOR start_offset;
    Rect capture_rect;
    SignedPair16 capture_point;
    UnalignedDirectionSteps directions;
    ActorRecord *owner;
    ObjectNodeHeader *owner_base;
    ObjectPosition *source_pos;
    ObjectPosition *target_pos;
    /* The capture phase reuses the motion register for the new child. */
    void *binding = motion_arg;
    SpriteFrameState *sprite = sprite_arg;

    owner = effect->spell.caster;
    capture_rect = lodown_copy_rect;
    directions = rising_effect_octant_offsets;
    owner_base = NODE_HEADER(owner);
    source_pos = owner_base->position;

    switch (effect->spell.phase) {
    case LODOWN_BEGIN:
    {
        s16 owner_flags;
        u16 next_state;
        sprite->color.word = COLOR_NEUTRAL;
        effect->part = lodown_sprite_source;
        sprite->source = &effect->part;
        owner_flags = owner->creature.facing;
        lodown_children_updated = 1;
        effect->direction = FACING_DIRECTION(owner_flags);
        next_state = ++effect->spell.phase;
    }

    /* fallthrough */
    case LODOWN_AT_CASTER:
    {
        ObjectPosition *motion;
        u16 base_z;
        u16 base_height;
        ActorRecord *target;
        SpriteFrameState *owner_sprite;
        s32 height_or_steps;
        s32 coordinate_steps;
        s32 target_coord;
        if (get_sprite_attachment_vector(owner_base->sprite->source,
                owner_base->sprite, &start_offset, 0) == NULL &&
            !(owner_base->sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion = binding;
        motion->x.w.i = source_pos->x.w.i;
        motion->y.w.i = source_pos->y.w.i;
        base_z = source_pos->z.w.i;
        motion->z.w.i = base_z;
        if (!(owner_base->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += start_offset.vx;
            motion->y.w.i += start_offset.vy;
            motion->z.w.i += start_offset.vz;
        } else {
            motion->z.w.i =
                (base_z - 64);
        }

        if (effect->spell.context[0] & ACTION_SPELL_RELEASED) {
            if (!(effect->draw_flags & 4)) {
                register_node(NODE_HEADER(effect), project_sprite_chain);
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 20;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->tpage_abr = 0;
                sprite->scale_x = sprite->scale_y = ONE / 2;
                effect->draw_flags |= 4;
            }
        } else {
            return;
        }

        target = owner->creature.target;
        if (target != 0) {
            target_pos = NODE_HEADER(target)->position;
            height_or_steps = entity_height_offsets[target->creature.species] + 32;
            effect->target_z = target_pos->z.w.i - height_or_steps;
            owner_sprite = NODE_HEADER(owner)->sprite;
            effect->tile_x =
                owner_sprite->tile_x +
                dir_step_x[effect->direction];
            effect->tile_y =
                owner_sprite->tile_y +
                dir_step_y[effect->direction];

            coordinate_steps = owner->creature.target_tile_x;
            target_coord = owner_sprite->tile_x;
            if (coordinate_steps != target_coord) {
                coordinate_steps -= target_coord;
            } else {
                coordinate_steps = owner->creature.target_tile_y;
                target_coord = owner_sprite->tile_y;
                coordinate_steps -= target_coord;
            }
            coordinate_steps = __builtin_abs(coordinate_steps);
            effect->steps_left = (coordinate_steps << 1) - 1;
        } else {
            base_height = owner->creature.ground_height;
            effect->steps_left = 32;
            effect->target_z = base_height - 80;
        }

        /* Rebind after computing the travel duration to keep the velocity stores together. */
        motion = binding;
        motion->velocity_x.v =
            directions.entries[effect->direction].x << 16;
        motion->velocity_y.v =
            directions.entries[effect->direction].y << 16;
        motion->velocity_z.v =
            (((s16)effect->target_z << 16) - motion->z.v) /
            effect->steps_left;
        effect->phase_ticks = 0;
        effect->spell.phase++;
        effect->travel_steps = effect->steps_left;
        effect->travel_steps_squared =
            (effect->steps_left *
                  effect->steps_left);
        return;
    }

    case LODOWN_FLY:
    {
        u16 angle;
        ObjectPosition *motion;
        u32 particle_index;
        s32 elapsed_frames;
        s32 elapsed_frames_2;
        s32 elapsed_frames_3;
        s32 collision;
        for (particle_index = 0; (s32)particle_index < 4; particle_index++) {
            s32 particle_shade;
            s32 random_bits = rand();
            particle_shade = (random_bits & 0xFF) | 0x80;
            spawn_falling_capture_point(NODE_HEADER(effect), effect->direction,
                          0x00202020, particle_shade, 0, 0, 0);
        }
        angle = sprite->angle_z + 400;
        sprite->angle_z = angle;
        if (angle > ANGLE_FULL_TURN) {
            sprite->angle_z =
                (angle - ANGLE_FULL_TURN);
        }
        elapsed_frames = effect->travel_steps - effect->steps_left + 1;
        sprite->color.c.r = ((elapsed_frames * elapsed_frames * 108) /
                                effect->travel_steps_squared + 20);
        elapsed_frames_2 = effect->travel_steps - effect->steps_left + 1;
        sprite->color.c.g = ((elapsed_frames_2 * elapsed_frames_2 * 108) /
                                    effect->travel_steps_squared + 20);
        elapsed_frames_3 = effect->travel_steps - effect->steps_left + 1;
        sprite->color.c.b = ((elapsed_frames_3 * elapsed_frames_3 * 108) /
                                    effect->travel_steps_squared + 20);
        motion = binding;
        collision = is_over_floor_gap_without_target(motion->x.w.i, motion->y.w.i,
                                  motion->z.w.i, owner->creature.target);
        if (collision != 0) {
            effect->spell.phase = LODOWN_FINISH;
            effect->phase_ticks = 0;
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            sprite->scale_y = 0;
            sprite->scale_x = 0;
            return;
        }
        effect->steps_left--;
        if (effect->steps_left <= 0) {
            if (owner->creature.target != 0) {
                effect->spell.phase = LODOWN_COPY_TARGET;
                effect->phase_ticks = 0;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                owner->creature.target->creature.property_flags |= ACTOR_MOTION_HELD;
                target_pos = NODE_HEADER(owner->creature.target)->position;
                motion->x.w.i = target_pos->x.w.i;
                motion->y.w.i = target_pos->y.w.i;
                motion->z.w.i = effect->target_z;
                return;
            }
            effect->spell.phase = LODOWN_FINISH;
            effect->phase_ticks = 0;
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            sprite->scale_y = 0;
            sprite->scale_x = 0;
            return;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        return;
    }

    case LODOWN_COPY_TARGET:
    {
        u16 angle;
        ObjectPosition *child_pos;
        ShuffledSpriteClearBody *child_data;
        s32 frame;
        ObjectNodeHeader *child_object;
        ActorRecord *target;
        s32 current_frame;
        u32 spawn_frame;
        angle = sprite->angle_z + 400;
        sprite->angle_z = angle;
        if (angle > ANGLE_FULL_TURN) {
            sprite->angle_z =
                (angle - ANGLE_FULL_TURN);
        }
        effect->phase_ticks++;
        frame = effect->phase_ticks;
        if (frame == 1) {
            capture_point.x = capture_rect.x + (capture_rect.w >> 1);
            capture_point.y = capture_rect.y + 72;
            draw_transformed_sprite_with_clip_rect(owner->creature.target, &capture_rect, &capture_point, 1,
                          frame);
        }
        spawn_frame = effect->phase_ticks;
        if (spawn_frame != 4) {
            return;
        }
        binding = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (binding != 0) {
            child_object = binding;
            child_data = NODE_BODY(child_object);
            child_data->owner = owner;
            child_data->target = owner->creature.target;
            child_data->parent = effect;
            child_object->update_callback = update_shuffled_rect_clear_effect;
            register_node(child_object, project_sprite_chain);
            sprite = child_object->sprite;
            sprite->tpage_abr = BLEND_ADD;
            sprite->depth_bias = 6;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_pos = child_object->position;
            child_data->unk_0A = 0;
            child_data->unk_0C = 0;
            target = owner->creature.target;
            target_pos = NODE_HEADER(target)->position;
            child_pos->x.v = target_pos->x.v;
            child_pos->y.v = target_pos->y.v;
            child_pos->z.v = target_pos->z.v;
            sprite = child_object->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_data->part = lodown_child_sprite_source;
            sprite->source = &child_data->part;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD, 0x340, 0x100);
            source_part = sprite->source;
            source_part->tpage = part_tpage;
        }
        current_frame = effect->phase_ticks;
        if (current_frame != (s16)spawn_frame) {
            return;
        }
        effect->spell.phase = current_frame;
        effect->phase_ticks = 0;
        effect->child_done = 0;
        return;
    }

    case LODOWN_TINT_TARGET:
    {
        u16 angle;
        ObjectPosition *motion;
        s32 fade_frame;
        s32 green_frame;
        ActorRecord *target;
        SpriteFrameState *target_sprite;
        effect->phase_ticks++;
        angle = sprite->angle_z + 400;
        sprite->angle_z = angle;
        if (angle > ANGLE_FULL_TURN) {
            sprite->angle_z =
                (angle - ANGLE_FULL_TURN);
        }
        if (effect->phase_ticks < 42) {
            motion = binding;
            motion->z.v -= WORLD_UNITS(2);
        }
        if (effect->phase_ticks == 81) {
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = 54;
            sprite->color.c.g = 54;
            sprite->color.c.b = 54;
        }
        if (effect->phase_ticks >= 81) {
            fade_frame = effect->phase_ticks;
            sprite->color.c.r = ((100 - fade_frame) * 54) / 20;
            green_frame = effect->phase_ticks;
            sprite->color.c.g = ((100 - green_frame) * 54) / 20;
            fade_frame = effect->phase_ticks;
            sprite->color.c.b = ((100 - fade_frame) * 54) / 20;
        }
        if (effect->phase_ticks >= 0) {
            target = owner->creature.target;
            target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            target_sprite = NODE_HEADER(target)->sprite;
            if (effect->phase_ticks >= 43) {
                if (effect->phase_ticks < 64) {
                    target_sprite->color.c.b += 3;
                    target_sprite->color.c.g += 3;
                    target_sprite->color.c.r += 3;
                }
            } else {
                if (effect->phase_ticks == 41) {
                    target_sprite->color.c.b -= 60;
                    target_sprite->color.c.g -= 60;
                    target_sprite->color.c.r -= 60;
                }
            }
        }
        if (effect->phase_ticks >= 100) {
            ActorRecord *finished_target;
            u32 clear_tint_mask;
            clear_tint_mask = ~ACTOR_NO_STATUS_TINT;
            finished_target = owner->creature.target;
            finished_target->creature.state_flags &= clear_tint_mask;
            target_sprite = NODE_HEADER(finished_target)->sprite;
            target_sprite->color.c.r = target_sprite->color.c.g = target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            effect->spell.phase++;
        }
        return;
    }

    case LODOWN_RELEASE:
    {
        ActorRecord *target;
        u8 target_mode;
        u32 clear_effect_mask;
        s32 effect_kind;
        if (effect->child_done != 0) {
            clear_effect_mask = ~ACTOR_MOTION_HELD;
            effect_kind = 255;
            target = owner->creature.target;
            target_mode = current_spell_effect_variant;
            target->creature.property_flags &= clear_effect_mask;
            if (target_mode != effect_kind) {
                effect_kind = effect->spell.variant;
            }
            try_lower_actor_level(owner->creature.target, effect_kind, owner);
            effect->spell.phase = LODOWN_FINISH;
            effect->phase_ticks = 30;
        }
        return;
    }

    case LODOWN_FINISH:
    {
        s16 old_frame;
        s16 frame;
        s32 cleanup_pending;
        old_frame = effect->phase_ticks;
        frame = old_frame + 1;
        effect->phase_ticks = frame;
        if (frame < 31) {
            break;
        }
        cleanup_pending = lodown_children_updated;
        effect->phase_ticks = old_frame;
        switch (cleanup_pending) {
        case 0:
        {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(effect);
            break;
        }
        default:
            lodown_children_updated = 0;
            break;
        }
    }
    }
}
