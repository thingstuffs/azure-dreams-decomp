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
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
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

void (*const lodown_entry)(struct LoDownSpell *, struct ObjectPosition *,
                           struct SpriteFrameState *) = update_lodown_spell;

/* lodown_copy_rect bounds the target capture, texture and erase grid in VRAM. */
enum LodownCopyRect {
    LODOWN_COPY_HEIGHT = 88, /* Capture enough rows for the full height of the erase grid */
    LODOWN_COPY_WIDTH = 96, /* Capture enough columns for the full width of the erase grid */
    LODOWN_COPY_Y = 256, /* Align capture, block clearing and texture sampling on the same Y origin */
    LODOWN_COPY_X = 832, /* Align capture, block clearing and texture sampling on the same X origin */
};

/* Place in video memory of the copy of the target. The child effect that clears the copy starts from it too. */
const Rect lodown_copy_rect = { LODOWN_COPY_X, LODOWN_COPY_Y, LODOWN_COPY_WIDTH, LODOWN_COPY_HEIGHT };
const Rect rising_clear_cell_rect = { LODOWN_COPY_X, LODOWN_COPY_Y, LODOWN_CLEAR_BLOCK_SIDE, LODOWN_CLEAR_BLOCK_SIDE };

#include "dungeon/effect/screen.h"
#include "dungeon/system/random_range.h"

/* Unless a mirror catches it, tries to lower the target's level: a random roll decides, and a failure is reported. */
void lower_actor_level_unless_reflected(ActorRecord *target, s32 threshold_arg, ActorRecord *owner_context) {
    s32 roll;
    s32 threshold;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WIND, owner_context) != 0) {
        return;
    }

    roll = (s16)(random_dungeon_range_16(0, target->creature.luck) - 16);
    threshold = threshold_arg & 0xFF;
    if (roll < threshold) {
        if (lower_entity_level(target, 1) != 0) {
            return;
        }
    } else if (threshold == 0xFF) {
        if (lower_entity_level(target, 1) != 0) {
            return;
        }
    }

    display_message_after_actor_name(target, level_not_decreased_suffix);
    /* with a label only the palette, 3, is used */
    create_actor_value_popup(0x53, target, POPUP_LABEL_MISS, POPUP_SHRINK_OUT);
}

/* Projects each linked point and queues a brightness-scaled shaded tile followed by a draw-mode packet for it. */
s32 draw_dimmed_height_effect_points(PointRecord *first_point, ObjectPosition *first_position,
                                     SpriteFrameState *unused_sprite) {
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
            tile->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, draw_page, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != NULL) {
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

/* lodown_children_updated keeps the spell alive while its parts update. */
enum LodownChildActivity {
    LODOWN_CHILDREN_IDLE = 0, /* End the spell if no part has reported activity since the last check */
    LODOWN_CHILDREN_ACTIVE = 1, /* Keep the spell alive for another cleanup check */
};

/* Drop the capture point by 0x20000 plus 12 bits of jitter in fixed-point units while any terrain, or the 0x400 that
 * stands for none, lies two units or more below it; so it can fall through a floor. Subtract eight from brightness
 * and mark it for removal at zero or below. */
void fall_and_fade_capture_point(PointRecord *point, ObjectPosition *position) {
    lodown_children_updated = LODOWN_CHILDREN_ACTIVE;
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

/* Creates a fading point near the parent, at the given offset plus -16 to 15 on each axis; it moves toward the
 * ground. */
void spawn_falling_capture_point(ObjectNodeHeader *parent, s16 direction, s32 point_color, s16 brightness, s16 offset_x,
                                 s16 offset_y, s16 offset_z) {
    u32 color = point_color;
    ObjectNodeHeader *spawned;
    PointRecord *point;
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
    spawned = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (spawned != NULL) {
        spawned->update_callback = fall_and_fade_capture_point;
        jitter_x = rand() & 0x1F;
        position_x = parent->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 16;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = parent->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 16;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = parent->position->z.w.i;
        point = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 16;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        point->direction = direction;
        point->brightness = brightness;
        register_node(spawned, draw_dimmed_height_effect_points);
        point->color = color;
    }
}

/* Returns a random value from 0 to limit - 1, or 0 when limit is 0. rand() is masked to the smallest of six ranges
 * that covers limit and drawn again until it is below it. */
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

/* Values of ShuffledSpriteClearBody.state. */
enum LoDownCopyState {
    /* The effect repeatedly captures the target while stretching its image taller and narrower */
    LODOWN_COPY_CAPTURE = 0,
    LODOWN_COPY_LIFT = 1, /* The copy rises, widens and flattens for four ticks */
    LODOWN_COPY_RISE_FLATTEN = 2, /* Lift the copy another 16 units and flatten it further for one tick */
    LODOWN_COPY_DROP_STRETCH = 3, /* Drop the copy 24 units and stretch it vertically for one tick */
    /* Bounce up eight units and restore the copy's proportions from before the last two steps */
    LODOWN_COPY_REBOUND = 4,
    LODOWN_COPY_SHUFFLE = 5, /* Shuffle 48 columns and 44 rows, zero the erase block and begin clearing immediately */
    LODOWN_COPY_CLEAR = 6, /* Erase cells in shuffled order for 44 ticks, signal the parent and remove the copy */
};

/* LoDownSpell.child_done signals completion of the captured sprite erase. */
enum LodownCopyStatus {
    LODOWN_COPY_PENDING = 0, /* Keep the target held while waiting for the copy to disappear */
    LODOWN_COPY_DONE = 1, /* Allow the parent to release the target after the last erase pass */
};

/*
 * Moves and rescales the captured sprite through staged motion, then shuffles 48 column indices
 * and 44 row indices to clear its VRAM area over 44 updates. Signals the linked state and flags
 * removal when the clearing sequence finishes.
 */
void update_shuffled_rect_clear_effect(ShuffledSpriteClearBody *effect, ObjectPosition *position,
                                       struct SpriteFrameState *sprite) {
    Rect capture_rect;
    Rect draw_rect;
    SignedPair16 capture_origin;
    ObjectPosition *target_position;
    s32 entry;
    u8 *shuffle_order;
    u8 *row_slot;
    u8 *column_slot;
    u8 saved_entry;
    s32 order_index;
    s32 state;
    u8 *column_cursor;
    u8 *row_cursor;

    capture_rect = lodown_copy_rect;
    draw_rect = rising_clear_cell_rect;
    state = effect->state;
    lodown_children_updated = LODOWN_CHILDREN_ACTIVE;

    switch (state) {
    case LODOWN_COPY_CAPTURE:
        capture_origin.x = capture_rect.x + (capture_rect.w >> 1);
        capture_origin.y = capture_rect.y + 72;
        draw_transformed_sprite_with_clip_rect(effect->target, &capture_rect, &capture_origin, CLIP_CLEAR_BACKGROUND,
                                               CLIP_SET_PRIORITY);

        target_position = NODE_HEADER(effect->target)->position;
        position->x.v = target_position->x.v;
        position->y.v = target_position->y.v;
        position->z.v = target_position->z.v;

        sprite->scale_x -= 0x20;
        sprite->scale_y += 0x80;
        effect->timer++;
        if (effect->timer < 40) {
            return;
        }
        effect->timer = 0;
        effect->state++;
        return;

    case LODOWN_COPY_LIFT:
        sprite->scale_x += 0x140;
        position->z.v -= WORLD_UNITS(20);
        sprite->scale_y -= 0x500;
        effect->timer++;
        if (effect->timer < 4) {
            return;
        }
        effect->timer = 0;
        effect->state++;
        return;

    case LODOWN_COPY_RISE_FLATTEN:
        position->z.v -= WORLD_UNITS(16);
        sprite->scale_y -= ONE / 8;
        sprite->scale_x += ONE / 8;
        effect->state++;
        return;

    case LODOWN_COPY_DROP_STRETCH:
        position->z.v += WORLD_UNITS(24);
        sprite->scale_y += 0x300;
        sprite->scale_x -= 0x300;
        effect->state++;
        return;

    case LODOWN_COPY_REBOUND:
        position->z.v -= WORLD_UNITS(8);
        sprite->scale_y -= 0x100;
        sprite->scale_x += 0x100;
        effect->state++;
        return;

    case LODOWN_COPY_SHUFFLE:
        entry = LODOWN_CLEAR_LAST_COLUMN;
        column_cursor = shuffled_clear_column_order;
        column_cursor += LODOWN_CLEAR_LAST_COLUMN;
        while (entry >= 0) {
            *column_cursor = entry;
            entry--;
            column_cursor--;
        }

        entry = LODOWN_CLEAR_LAST_ROW;
        row_cursor = shuffled_clear_row_order;
        row_cursor += LODOWN_CLEAR_LAST_ROW;
        while (entry >= 0) {
            *row_cursor = entry;
            entry--;
            row_cursor--;
        }

        for (entry = 0; entry < LODOWN_CLEAR_COLUMNS; entry++) {
            shuffle_order = shuffled_clear_column_order;
            column_slot = shuffle_order + entry;
            saved_entry = *column_slot;
            order_index = random_below_limit(LODOWN_CLEAR_COLUMNS);
            *column_slot = shuffle_order[order_index];
            shuffle_order[order_index] = saved_entry;
        }
        for (entry = 0; entry < LODOWN_CLEAR_ROWS; entry++) {
            shuffle_order = shuffled_clear_row_order;
            row_slot = shuffle_order + entry;
            saved_entry = *row_slot;
            order_index = random_below_limit(LODOWN_CLEAR_ROWS);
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

    case LODOWN_COPY_CLEAR: {
        u32 *clear_pixels;

        for (entry = 0; entry < LODOWN_CLEAR_COLUMNS; entry++) {
            draw_rect.x = shuffled_clear_column_order[entry] * LODOWN_CLEAR_BLOCK_SIDE + LODOWN_COPY_X;
            order_index = entry + effect->timer;
            if (order_index >= LODOWN_CLEAR_ROWS) {
                order_index -= LODOWN_CLEAR_ROWS;
            }
            clear_pixels = shuffled_clear_pixel_block;
            draw_rect.y = shuffled_clear_row_order[order_index] * LODOWN_CLEAR_BLOCK_SIDE + LODOWN_COPY_Y;
            LoadImage(&draw_rect, clear_pixels);
        }

        effect->timer++;
        if (effect->timer < LODOWN_CLEAR_ROWS) {
            return;
        }
        effect->parent->child_done = LODOWN_COPY_DONE;
        (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
    }
}

const UnalignedDirectionSteps rising_effect_octant_offsets = { { { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, 65504 }, { 0, 65504 }, { 32, 65504 } } };

/* spell.phase of the spell LoDown. */
enum LoDownSpellPhase {
    LODOWN_BEGIN = 0,
    LODOWN_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    LODOWN_FLY = 2, /* Fly to the target. Without one, finish over a floor gap or when the steps run out. */
    LODOWN_COPY_TARGET = 3, /* draw the target into an image, create the copy after four ticks */
    LODOWN_TINT_TARGET = 4, /* tint the target and back in 100 ticks */
    LODOWN_RELEASE = 5, /* wait for the end of the copy, let the target move again and try to lower its level */
    LODOWN_FINISH = 8, /* wait until no part was updated, then remove */
};

static __inline__ s32 lodown_flight_brightness(const LoDownSpell *effect) {
    s32 elapsed_frames = effect->travel_steps - effect->steps_left + 1;

    return elapsed_frames * elapsed_frames * 108 / effect->travel_steps_squared + 20;
}

#define LODOWN_FADE_BRIGHTNESS(fade_frame) (((100 - (fade_frame)) * 54) / 20)

/* LoDownSpell.draw_flags tracks projectile registration. */
#define LODOWN_DRAW_REGISTERED 4 /* Register the released LoDown sprite only once */

/* Runs a spell that flies to the target, holds it, copies its picture, tints it, then lets it go and tries to lower
 * its level. */
void update_lodown_spell(LoDownSpell *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SpriteFrameState *child_sprite;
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

    owner = effect->spell.caster;
    capture_rect = lodown_copy_rect;
    directions = rising_effect_octant_offsets;
    owner_base = NODE_HEADER(owner);
    source_pos = owner_base->position;

    switch (effect->spell.phase) {
    case LODOWN_BEGIN: {
        s16 owner_facing;
        sprite->color.word = COLOR_NEUTRAL;
        effect->part = lodown_sprite_source;
        sprite->source = &effect->part;
        owner_facing = owner->creature.facing;
        lodown_children_updated = LODOWN_CHILDREN_ACTIVE;
        effect->direction = FACING_DIRECTION(owner_facing);
        effect->spell.phase++;
    }

    /* fallthrough */
    case LODOWN_AT_CASTER: {
        u16 base_z;
        u16 base_height;
        ActorRecord *target;
        SpriteFrameState *owner_sprite;
        s32 aim_height;
        s32 coordinate_steps;
        s32 owner_tile;
        if (get_sprite_attachment_vector(owner_base->sprite->source,
                                         owner_base->sprite, &start_offset, 0) == NULL &&
            !(owner_base->sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        base_z = source_pos->z.w.i;
        position->z.w.i = base_z;
        if (!(owner_base->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += start_offset.vx;
            position->y.w.i += start_offset.vy;
            position->z.w.i += start_offset.vz;
        } else {
            position->z.w.i =
                (base_z - 64);
        }

        if (effect->spell.context[0] & ACTION_SPELL_RELEASED) {
            if (!(effect->draw_flags & LODOWN_DRAW_REGISTERED)) {
                register_node(NODE_HEADER(effect), project_sprite_chain);
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 20;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->tpage_abr = 0;
                sprite->scale_x = sprite->scale_y = ONE / 2;
                effect->draw_flags |= LODOWN_DRAW_REGISTERED;
            }
        } else {
            return;
        }

        target = owner->creature.target;
        if (target != NULL) {
            target_pos = NODE_HEADER(target)->position;
            aim_height = entity_height_offsets[target->creature.species] + 32;
            effect->target_z = target_pos->z.w.i - aim_height;
            owner_sprite = NODE_HEADER(owner)->sprite;
            effect->tile_x =
                owner_sprite->tile_x +
                dir_step_x[effect->direction];
            effect->tile_y =
                owner_sprite->tile_y +
                dir_step_y[effect->direction];

            coordinate_steps = owner->creature.target_tile_x;
            owner_tile = owner_sprite->tile_x;
            if (coordinate_steps != owner_tile) {
                coordinate_steps -= owner_tile;
            } else {
                coordinate_steps = owner->creature.target_tile_y;
                owner_tile = owner_sprite->tile_y;
                coordinate_steps -= owner_tile;
            }
            coordinate_steps = __builtin_abs(coordinate_steps);
            effect->steps_left = (coordinate_steps << 1) - 1;
        } else {
            base_height = owner->creature.ground_height;
            effect->steps_left = 32;
            effect->target_z = base_height - 80;
        }

        position->velocity_x.v =
            directions.entries[effect->direction].x << 16;
        position->velocity_y.v =
            directions.entries[effect->direction].y << 16;
        position->velocity_z.v =
            (((s16)effect->target_z << 16) - position->z.v) /
            effect->steps_left;
        effect->phase_ticks = 0;
        effect->spell.phase++;
        effect->travel_steps = effect->steps_left;
        effect->travel_steps_squared =
            (effect->steps_left *
             effect->steps_left);
        return;
    }

    case LODOWN_FLY: {
        u16 angle;
        u32 particle_index;
        s32 over_gap;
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
        sprite->color.c.r = lodown_flight_brightness(effect);
        sprite->color.c.g = lodown_flight_brightness(effect);
        sprite->color.c.b = lodown_flight_brightness(effect);
        over_gap = is_over_floor_gap_without_target(position->x.w.i, position->y.w.i,
                                                    position->z.w.i, owner->creature.target);
        if (over_gap != 0) {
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
            if (owner->creature.target != NULL) {
                effect->spell.phase = LODOWN_COPY_TARGET;
                effect->phase_ticks = 0;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                owner->creature.target->creature.property_flags |= ACTOR_MOTION_HELD;
                target_pos = NODE_HEADER(owner->creature.target)->position;
                position->x.w.i = target_pos->x.w.i;
                position->y.w.i = target_pos->y.w.i;
                position->z.w.i = effect->target_z;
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
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        return;
    }

    case LODOWN_COPY_TARGET: {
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
            draw_transformed_sprite_with_clip_rect(owner->creature.target, &capture_rect, &capture_point,
                                                   CLIP_CLEAR_BACKGROUND,
                                                   frame);
        }
        spawn_frame = effect->phase_ticks;
        if (spawn_frame != 4) {
            return;
        }
        child_object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (child_object != NULL) {
            child_data = NODE_BODY(child_object);
            child_data->owner = owner;
            child_data->target = owner->creature.target;
            child_data->parent = effect;
            child_object->update_callback = update_shuffled_rect_clear_effect;
            register_node(child_object, project_sprite_chain);
            child_sprite = child_object->sprite;
            child_sprite->tpage_abr = BLEND_ADD;
            child_sprite->depth_bias = 6;
            child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_pos = child_object->position;
            child_data->unk_0A = 0;
            child_data->unk_0C = 0;
            target = owner->creature.target;
            target_pos = NODE_HEADER(target)->position;
            child_pos->x.v = target_pos->x.v;
            child_pos->y.v = target_pos->y.v;
            child_pos->z.v = target_pos->z.v;
            child_sprite = child_object->sprite;
            child_sprite->scale_x = child_sprite->scale_y = ONE;
            child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_data->part = lodown_child_sprite_source;
            child_sprite->source = &child_data->part;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD, LODOWN_COPY_X, LODOWN_COPY_Y);
            source_part = child_sprite->source;
            source_part->tpage = part_tpage;
        }
        current_frame = effect->phase_ticks;
        if (current_frame != (s16)spawn_frame) {
            return;
        }
        effect->spell.phase = current_frame;
        effect->phase_ticks = 0;
        effect->child_done = LODOWN_COPY_PENDING;
        return;
    }

    case LODOWN_TINT_TARGET: {
        u16 angle;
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
            position->z.v -= WORLD_UNITS(2);
        }
        if (effect->phase_ticks == 81) {
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = 54;
            sprite->color.c.g = 54;
            sprite->color.c.b = 54;
        }
        if (effect->phase_ticks >= 81) {
            sprite->color.c.r = LODOWN_FADE_BRIGHTNESS(effect->phase_ticks);
            sprite->color.c.g = LODOWN_FADE_BRIGHTNESS(effect->phase_ticks);
            sprite->color.c.b = LODOWN_FADE_BRIGHTNESS(effect->phase_ticks);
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

    case LODOWN_RELEASE: {
        ActorRecord *target;
        u8 spell_variant;
        u32 clear_effect_mask;
        s32 threshold;
        if (effect->child_done != LODOWN_COPY_PENDING) {
            clear_effect_mask = ~ACTOR_MOTION_HELD;
            threshold = SPELL_VARIANT_MAGIC_BALL;
            target = owner->creature.target;
            spell_variant = current_spell_effect_variant;
            target->creature.property_flags &= clear_effect_mask;
            if (spell_variant != threshold) {
                threshold = effect->spell.variant;
            }
            lower_actor_level_unless_reflected(owner->creature.target, threshold, owner);
            effect->spell.phase = LODOWN_FINISH;
            effect->phase_ticks = 30;
        }
        return;
    }

    case LODOWN_FINISH: {
        s16 old_frame;
        s16 frame;
        s32 children_updated;
        old_frame = effect->phase_ticks;
        frame = old_frame + 1;
        effect->phase_ticks = frame;
        if (frame < 31) {
            break;
        }
        children_updated = lodown_children_updated;
        effect->phase_ticks = old_frame;
        switch (children_updated) {
        case LODOWN_CHILDREN_IDLE:
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(effect);
            break;
        default:
            lodown_children_updated = LODOWN_CHILDREN_IDLE;
            break;
        }
    }
    }
}
