#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "shared/entity.h"
#include "shared/dungeon_trail_views.h"
#include "engine/texture.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/kraken.h"
#include "dungeon/data.h"
#include "dungeon/monster/kraken_frames.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"



/* Update actor callbacks, movement, sprite direction, and terrain-relative height. */
void update_actor_callbacks_movement_and_terrain(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *actor_base = body;
    ActorActionHandler update_callback;
    ActorActionHandler pause_callback;
    s16 floor_offset;
    s16 view_direction;
    s16 tile_height;
    s16 hover_floor_offset;
    s32 animated_flags;
    void *animation_table;
    s32 static_flags;
    void *static_animation_table;
    s32 actor_flags;
    s16 previous_state;
    u16 sprite_flags;

    if (g_dungeon_status.flags & 0x2000) {
        void *paused_actor = body;
        pause_callback = body->action_callback.handler;
        if (pause_callback == &update_actor_animation_and_dispatch) {
            pause_callback(paused_actor, motion, sprite, paused_actor);
            return;
        }
        body->movement_queue_state &= 0x7F;
        return;
    }


    previous_state = body->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, motion, sprite, body) == 0) {
        update_callback = body->action_callback.handler;
        if (update_callback != 0) {
            update_callback(body, motion, sprite, body);
        }
        ((s32 (**)(void *, void *, void *, void *))&kraken_action_handlers)
        [body->action_id](body, motion, sprite, body);
        if ((s16)previous_state != body->pending_turn_updates) {
            try_move_actor_to_valid_position(body, motion, sprite, body);
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (!(body->flags1C & ACTOR_HOVERING) &&
            !(body->action_state_flags & 8)) {
            motion->velocity_z.v = motion->velocity_z.v +
                (body->fall_ticks * 0x14000);
            body->fall_ticks++;
        } else {
            body->fall_ticks = 0;
        }

        body->height_offset.value = body->height_offset.value +
            motion->velocity_z.v;
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            view_direction = VIEW_DIRECTION(actor_base->facing);
            if (body->sprite_direction != view_direction) {
                u8 *facing_frames = sprite->frameTable;
                select_indirect_table_entry(sprite,
                    facing_frames[view_direction],
                    sprite->frame_index);
                body->sprite_direction = view_direction;
            }
            if (dir_sprite_flag[view_direction] != 0) {
                sprite->flags |= SPRITE_FLIP_X;
            } else {
                sprite->flags &= ~SPRITE_FLIP_X;
            }
            apply_monster_koyaw_data(actor_base->flags1C, &sprite->color.c.r);
            if (!(actor_base->flags1C & ACTOR_PARALYZED)) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    advance_sprite_animation_and_textures(sprite);
                }
            } else {
                sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
                actor_base->flags1C &= ~ACTOR_HOVERING;
            }
            animated_flags = actor_base->flags1C & ACTOR_GROUNDED_CLEAR_MASK;
            actor_base->flags1C = animated_flags;
            if (animated_flags & ACTOR_HOVERING) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    animation_table = sprite->frameTable;
                    if (animation_table == kraken_frame_set_1) {
                        body->tail.scratch.kraken.height_offset.value = 0;
                    } else if (animation_table == kraken_hop_direction_frames) {
                        body->action_work.parts.ticks++;
                        if (SPRITE_FRAME_PAIR(sprite) == 0x100) {
                            body->action_work.parts.ticks = 0;
                            body->tail.scratch.kraken.height_offset.value = 0;
                        }
                        if (body->action_work.parts.ticks < 5) {
                            body->tail.scratch.kraken.height_offset.value += -0x33333;
                        } else {
                            body->tail.scratch.kraken.height_offset.value += 0x12492;
                        }
                    }
                }
                if (!(body->action_state_flags & 8)) {
                    hover_floor_offset = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        actor_base->ground_height - 0x20) -
                        ((u16)actor_base->ground_height);
                    if (body->height_offset.parts.high > (hover_floor_offset - 0x20)) {
                        body->height_offset.parts.high -= 8;
                    } else if (body->height_offset.parts.high <
                               (hover_floor_offset - 0x28)) {
                        body->height_offset.parts.high += 8;
                    }
                }
            } else {
                s32 height_adjustment = body->tail.scratch.kraken.height_offset.value;
                body->tail.scratch.kraken.unk_A8 = 0;
                body->tail.scratch.kraken.height_offset.value = 0;
                body->height_offset.value -= height_adjustment;
                if (!(body->action_state_flags & 8)) {
                    floor_offset = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        actor_base->ground_height - 0x20) -
                        actor_base->ground_height;
                    if (floor_offset < body->height_offset.parts.high) {
                        body->height_offset.parts.high = floor_offset;
                        body->fall_ticks = 0;
                        motion->velocity_z.v = 0;
                        actor_base->flags1C |= ACTOR_GROUNDED;
                    }
                }
            }
        } else {
            if (sprite_flags & SPRITE_ANIM_PAUSED) {
                sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            } else {
                sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
            }
            static_flags = actor_base->flags1C & ACTOR_GROUNDED_CLEAR_MASK;
            actor_base->flags1C = static_flags;
            if (!(static_flags & ACTOR_HOVERING)) {

                s32 height_adjustment = body->tail.scratch.kraken.height_offset.value;
                body->tail.scratch.kraken.unk_A8 = 0;
                body->tail.scratch.kraken.height_offset.value = 0;
                body->height_offset.value -= height_adjustment;
                if (!(body->action_state_flags & 8)) {
                    floor_offset = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        actor_base->ground_height - 0x20) -
                        actor_base->ground_height;
                    if (floor_offset < body->height_offset.parts.high) {
                        body->height_offset.parts.high = floor_offset;
                        body->fall_ticks = 0;
                        motion->velocity_z.v = 0;
                        actor_base->flags1C |= ACTOR_GROUNDED;
                    }
                }
            } else {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    static_animation_table = sprite->frameTable;
                    if (static_animation_table == kraken_frame_set_1) {
                        body->tail.scratch.kraken.height_offset.value = 0;
                    } else if (static_animation_table == kraken_hop_direction_frames) {
                        body->action_work.parts.ticks++;
                        if (SPRITE_FRAME_PAIR(sprite) == 0x100) {
                            body->action_work.parts.ticks = 0;
                            body->tail.scratch.kraken.height_offset.value = 0;
                        }
                        if (body->action_work.parts.ticks < 5) {
                            body->tail.scratch.kraken.height_offset.value += -0x33333;
                        } else {
                            body->tail.scratch.kraken.height_offset.value += 0x12492;
                        }
                    }
                }
                if (!(body->action_state_flags & 8)) {
                    hover_floor_offset = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        actor_base->ground_height - 0x20) -
                        ((u16)actor_base->ground_height);
                    if (body->height_offset.parts.high > (hover_floor_offset - 0x20)) {
                        body->height_offset.parts.high -= 8;
                    } else if (body->height_offset.parts.high < (hover_floor_offset - 0x28)) {
                        body->height_offset.parts.high += 8;
                    }
                }
            }
        }
        actor_flags = actor_base->flags1C;
        if (actor_flags & ACTOR_REFRESH_GROUND) {
            actor_base->flags1C = actor_flags & ACTOR_REFRESH_GROUND_CLEAR_MASK;
            tile_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                tile_center(sprite->tile_y),
                actor_base->ground_height - 0x20);
            if (tile_height < 0x200) {
                body->height_offset.parts.high = body->height_offset.parts.high +
                    (actor_base->ground_height - tile_height);
                actor_base->ground_height = tile_height;
            }
        }
        motion->z.w.i = body->tail.scratch.kraken.height_offset.halves.high +
            (actor_base->ground_height + body->height_offset.parts.high);
        sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    }

}
