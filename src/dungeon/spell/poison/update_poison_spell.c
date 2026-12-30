#include "dungeon/effect/flight_line.h"
#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "dungeon/effect/sprite.h"

#include "dungeon/effect/sprite/node_update_callbacks.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* spell.phase of the spiral spell. */
enum SpiralSpellPhase {
    SPIRAL_SPELL_BEGIN = 0, /* set colour and direction */
    SPIRAL_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim at the target or up to eight tiles ahead */
    SPIRAL_SPELL_FLY = 2, /* fly there for 15 ticks, then create the eight spirals */
    SPIRAL_SPELL_GROW = 3, /* let them grow for 33 ticks */
    SPIRAL_SPELL_FADE = 4, /* let them darken for 17 ticks, then take effect around the tile and remove them */
    SPIRAL_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Runs a spiral spell: it flies to the target or up to 8 tiles ahead, opens eight spirals and tries a status on foes
 * around that tile. */
void update_poison_spell(SpiralEffectController *ctrl, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster;
    ObjectNodeHeader *root_node;
    SpriteFrameState *target_sprite;
    SpriteFrameState *root_sprite;
    ObjectPosition *root_motion;
    ActorRecord *target_actor;
    SVECTOR delta;
    u16 target_cell_x;
    u16 target_cell_y[1];
    long index;
    void *target_position;
    s32 ground_height;
    void (*child_update)(struct ExpandingSpiralBody *, ObjectPosition *, SpriteFrameState *);
    s32 origin_coord;
    s16 floor_height;
    s16 cell_x;
    s16 cell_y;
    u16 origin_z;
    s32 state;

    state = ctrl->spell.phase;
    caster = ctrl->spell.caster;
    ctrl->timer++;
    switch (state) {
    case SPIRAL_SPELL_BEGIN:
        ctrl->timer = 0;
        ctrl->spell.phase++;
        ctrl->direction = FACING_DIRECTION(caster->creature.facing);
        for (index = 7; index >= 0; index--) {
            ctrl->children[index] = NULL;
        }
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case SPIRAL_SPELL_AT_CASTER:
        root_node = NODE_HEADER(caster);
        if (get_sprite_attachment_offset(root_node->sprite->source, root_node->sprite, &delta, 0) == NULL) {
            if (!(root_node->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        root_motion = root_node->position;
        position->x.w.i = root_motion->x.w.i;
        position->y.w.i = root_motion->y.w.i;
        origin_z = root_motion->z.w.i;
        position->z.w.i = origin_z;
        if (!(root_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += delta.vx;
            position->y.w.i += delta.vy;
            position->z.w.i += delta.vz;
        } else {
            position->z.w.i = origin_z - 64;
        }
        if (!(*ctrl->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        ctrl->saved = *position;
        target_actor = caster->creature.target;
        if (target_actor != NULL) {
            ObjectPosition *target_motion;

            target_position = NODE_HEADER(target_actor)->position;
            target_motion = target_position;

            origin_coord = position->x.w.i;
            delta.vx = __builtin_abs(target_motion->x.w.i - origin_coord);

            delta.vy = __builtin_abs(target_motion->y.w.i - position->y.w.i);

            target_actor = caster->creature.target;
            origin_coord = position->z.w.i;
            delta.vz = __builtin_abs(target_actor->creature.ground_height - origin_coord);

            target_actor = caster->creature.target;
            target_sprite = NODE_HEADER(target_actor)->sprite;
            ctrl->cell_x = target_sprite->tile_x;
            ctrl->cell_y = target_sprite->tile_y;

            ctrl->target[0].v = target_motion->x.v;
            ctrl->target[1].v = target_motion->y.v;
            target_actor = caster->creature.target;
            ground_height = (u16)target_actor->creature.ground_height;
            ctrl->target[2].w.frac = 0;
            ctrl->target[2].w.i = ground_height;

            position->velocity_x.v = (ctrl->target[0].v - position->x.v) / FLIGHT_LINE_TICKS;
            position->velocity_y.v = (ctrl->target[1].v - position->y.v) / FLIGHT_LINE_TICKS;
            position->velocity_z.v = (ctrl->target[2].v - position->z.v) / FLIGHT_LINE_TICKS;
        } else {
            Fixed1616 *destination_xyz;

            index = 0;
            root_sprite = root_node->sprite;
            cell_x = root_sprite->tile_x;
            cell_y = root_sprite->tile_y;
            target_cell_x = cell_x;
            target_cell_y[0] = cell_y;

            do {
                s32 direction;
                s32 direction_2;

                if (is_next_tile_blocked_or_without_floor(tile_origin(cell_x), tile_origin(cell_y),
                                                          caster->creature.ground_height,
                                                          ctrl->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }

                direction = ctrl->direction;
                floor_height = sample_terrain_surface_height(tile_center(cell_x + dir_step_x[direction]),
                                                             tile_center(cell_y + dir_step_y[direction]),
                                                             caster->creature.ground_height - HEIGHT_STEP);
                if (floor_height > TERRAIN_NO_FLOOR) {
                    break;
                }
                if ((s16)(floor_height - caster->creature.ground_height) < -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }

                direction_2 = ctrl->direction;
                index++;
                cell_x += dir_step_x[direction_2];
                cell_y += dir_step_y[direction_2];
                target_cell_x = cell_x;
                target_cell_y[0] = cell_y;
            } while (index < SPELL_ASTRAY_TILE_LIMIT);

            target_position = ctrl->target;
            destination_xyz = target_position;
            destination_xyz[2].v = 0;
            destination_xyz[1].v = 0;
            ctrl->target[0].v = 0;
            destination_xyz[0].w.i = ((target_cell_x << 16) >> 10) + TILE_SIZE / 2;
            destination_xyz[1].w.i = ((target_cell_y[0] << 16) >> 10) + TILE_SIZE / 2;
            destination_xyz[2].w.i = TERRAIN_FROM_TOP;
            destination_xyz[2].w.i = sample_terrain_surface_height(
                destination_xyz[0].w.i, destination_xyz[1].w.i, TERRAIN_FROM_TOP);
            if (destination_xyz[2].w.i > TERRAIN_NO_FLOOR) {
                destination_xyz[2].w.i = position->z.w.i + 32;
            }

            position->velocity_x.v = (ctrl->target[0].v - position->x.v) / FLIGHT_LINE_TICKS;
            position->velocity_y.v = (ctrl->target[1].v - position->y.v) / FLIGHT_LINE_TICKS;
            position->velocity_z.v = (ctrl->target[2].v - position->z.v) / FLIGHT_LINE_TICKS;
            ctrl->cell_x = target_cell_x;
            ctrl->cell_y = target_cell_y[0];
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case SPIRAL_SPELL_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        draw_animated_shaded_lines(ctrl, sprite);
        if (ctrl->timer < FLIGHT_LINE_TICKS) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        for (index = 7; index >= 0; index--) {
            ctrl->children[index] = create_expanding_spiral_effect(ctrl, position, index);
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case SPIRAL_SPELL_GROW:
        index = 7;
        if (ctrl->timer < 33) {
            break;
        }
        child_update = update_expanding_spiral_sprite;
        ctrl->timer = 0;
        ctrl->spell.phase++;
        for (; index >= 0; index--) {
            if (ctrl->children[index] != NULL) {
                ctrl->children[index]->update_callback = child_update;
            }
        }
        break;

    case SPIRAL_SPELL_FADE:
        if (ctrl->timer < 17) {
            break;
        }
        poison_nearby_actors(ctrl->cell_x, ctrl->cell_y, caster, ctrl->spell.variant);
        ctrl->timer = 0;
        ctrl->spell.phase++;

        for (index = 7; index >= 0; index--) {
            if (ctrl->children[index] != NULL) {
                ctrl->children[index]->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING; /* the first word of object_flag_block, see object_flags.h */
                ctrl->children[index] = NULL;
            }
        }
        break;

    case SPIRAL_SPELL_WAIT_PARTS:
        if (ctrl->child_updates == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(ctrl);
        }

    /* fallthrough */
    default:
        break;
    }

    ctrl->child_updates = 0;
}
