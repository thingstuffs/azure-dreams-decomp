#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/kid_frames.h"
#include "shared/entity.h"

#include "common.h"
#include "slus/imports.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kid.h"
#include "sdk/libgte.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"




/* Updates actor callbacks, movement, animation, and terrain-relative height. */
/* Runs Kid's callbacks and directional animation, alternates idle sprite tables, and adjusts bobbing
 * height to the terrain. */
void update_kid_motion_and_facing(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    u16 initial_flags = g_dungeon_status.flags;
    s32 bob_offset = 0;
    ActorRecord *actor_base = actor;

    ActorActionHandler update_callback;
    u8 *anim_table;
    u8 *hidden_anim_table;
    s16 height_offset;
    s16 hover_ground_offset;
    s16 ground_height;
    s16 hidden_ground_height;
    s16 hidden_hover_offset;
    s16 tile_height;
    s32 ground_offset_2;
    s32 ground_offset_4;
    u16 object_flags;
    s32 facing;
    s16 state_or_facing;
    if (initial_flags & TURN_ACTORS_CHOOSE) {
        if (actor->action_callback.handler == update_kid_behavior) {
            actor->action_callback.handler(actor, motion, sprite, actor);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }
    state_or_facing = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, motion, sprite, actor) == 0) {
        update_callback = actor->action_callback.handler;
        if (update_callback != NULL) {
            update_callback(actor, motion, sprite, actor);
        }
        kid_callbacks[actor->action_id](actor, motion, sprite, actor);
        if (state_or_facing != actor->creature.pending_turn_updates) {
            try_move_actor_to_valid_position(actor, motion, sprite, actor);
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (!(actor->creature.state_flags & ACTOR_HOVERING) && !(actor->action_state_flags & ACTION_NO_GRAVITY)) {
            motion->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
            actor->fall_ticks++;
        } else {
            actor->fall_ticks = 0;
        }
        actor->height_offset.value += motion->velocity_z.v;
        object_flags = sprite->flags;
        if (!(object_flags & SPRITE_OFFSCREEN)) {
            facing = VIEW_DIRECTION(actor_base->creature.facing);
            state_or_facing = facing;
            if (actor->sprite_direction != state_or_facing) {
                u8 *facing_frames = sprite->frameTable;
                set_sprite_group_frame(sprite, facing_frames[state_or_facing],
                    sprite->frame_index);
                actor->sprite_direction = facing;
            }
            if (dir_sprite_flag[state_or_facing] != 0) {
                sprite->flags |= SPRITE_FLIP_X;
            } else {
                sprite->flags &= ~SPRITE_FLIP_X;
            }
            if (actor->action_id != ACTOR_STATE_DEFEAT) {
                apply_actor_status_tint(actor_base->creature.state_flags, &sprite->color);
            }
            if (!(actor_base->creature.state_flags & ACTOR_PARALYZED)) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    advance_sprite_animation_and_textures(sprite);
                }
            } else {
                sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
                actor_base->creature.state_flags &= ~ACTOR_HOVERING;
            }
            actor_base->creature.state_flags &= ~ACTOR_GROUNDED;
            if (actor_base->creature.state_flags & ACTOR_HOVERING) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    if (actor->action_state_flags & KID_CLIP_ENDED) {
                        actor->action_state_flags &= ~KID_CLIP_ENDED;
                        anim_table = sprite->frameTable;
                        if (anim_table == kid_alt_direction_frames) {
                            SELECT_VIEW_FRAMES(sprite, kid_direction_frames, actor_base->creature.facing);
                        } else if (anim_table == kid_direction_frames) {
                            SELECT_VIEW_FRAMES(sprite, kid_alt_direction_frames, actor_base->creature.facing);
                        } else if (anim_table == kid_spell_direction_frames) {
                            SELECT_VIEW_FRAMES(sprite, kid_alt_spell_direction_frames, actor_base->creature.facing);
                        } else if (anim_table == kid_alt_spell_direction_frames) {
                            SELECT_VIEW_FRAMES(sprite, kid_spell_direction_frames, actor_base->creature.facing);
                        }
                    }
                    if (sprite->flags & SPRITE_ANIM_DONE) {
                        actor->action_state_flags |= KID_CLIP_ENDED;
                        if (sprite->frameTable == kid_direction_frames) {
                            actor->tail.scratch.kid.bob_frame = 0;
                        }
                    }
                    bob_offset = rsin((actor->tail.scratch.kid.bob_frame << 0xC) / 20) >> 0xA;
                    actor->tail.scratch.kid.bob_frame++;
                }
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    hover_ground_offset = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        actor_base->creature.ground_height - HEIGHT_STEP) - actor_base->creature.ground_height;
                    if (actor->height_offset.parts.high > (hover_ground_offset + HOVER_HEIGHT)) {
                        actor->height_offset.parts.high -= HOVER_STEP;
                    } else if (actor->height_offset.parts.high < (hover_ground_offset - 0x2A)) {
                        actor->height_offset.parts.high += HOVER_STEP;
                    }
                }
            } else {
                actor->tail.scratch.kid.bob_frame = 0;
                actor->action_state_flags &= ~KID_CLIP_ENDED;
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        actor_base->creature.ground_height - HEIGHT_STEP);
                    ground_offset_2 = ground_height - actor_base->creature.ground_height;
                    if (ground_offset_2 < actor->height_offset.parts.high) {
                        actor->height_offset.parts.high = ground_offset_2;
                        actor->fall_ticks = 0;
                        motion->velocity_z.v = 0;
                        actor_base->creature.state_flags |= ACTOR_GROUNDED;
                    }
                }
            }
        } else {
            sprite->flags = (object_flags & SPRITE_ANIM_PAUSED)
                ? (object_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED))) : (object_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            actor_base->creature.state_flags &= ~ACTOR_GROUNDED;
            if (!(actor_base->creature.state_flags & ACTOR_HOVERING)) {
                actor->tail.scratch.kid.bob_frame = 0;
                actor->height_offset.parts.high -= bob_offset;
                bob_offset = 0;
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    hidden_ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        actor_base->creature.ground_height - HEIGHT_STEP);
                    ground_offset_4 = hidden_ground_height - actor_base->creature.ground_height;
                    if (ground_offset_4 < actor->height_offset.parts.high) {
                        actor->height_offset.parts.high = ground_offset_4;
                        actor->fall_ticks = 0;
                        motion->velocity_z.v = 0;
                        actor_base->creature.state_flags |= ACTOR_GROUNDED;
                    }
                }
            } else {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    if (actor->action_state_flags & KID_CLIP_ENDED) {
                        actor->action_state_flags &= ~KID_CLIP_ENDED;
                        hidden_anim_table = sprite->frameTable;
                        if (hidden_anim_table == kid_alt_direction_frames) {
                            SELECT_VIEW_FRAMES(sprite, kid_direction_frames, actor_base->creature.facing);
                        } else if (hidden_anim_table == kid_direction_frames) {
                            SELECT_VIEW_FRAMES(sprite, kid_alt_direction_frames, actor_base->creature.facing);
                        } else if (hidden_anim_table == kid_spell_direction_frames) {
                            SELECT_VIEW_FRAMES(sprite, kid_alt_spell_direction_frames, actor_base->creature.facing);
                        } else if (hidden_anim_table == kid_alt_spell_direction_frames) {
                            SELECT_VIEW_FRAMES(sprite, kid_spell_direction_frames, actor_base->creature.facing);
                        }
                    }
                    if (sprite->flags & SPRITE_ANIM_DONE) {
                        actor->action_state_flags |= KID_CLIP_ENDED;
                        if (sprite->frameTable == kid_direction_frames) {
                            actor->tail.scratch.kid.bob_frame = 0;
                        }
                    }
                    bob_offset = rsin((actor->tail.scratch.kid.bob_frame << 0xC) / 20) >> 0xA;
                    actor->tail.scratch.kid.bob_frame++;
                }
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    hidden_hover_offset = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        actor_base->creature.ground_height - HEIGHT_STEP) - actor_base->creature.ground_height;
                    height_offset = actor->height_offset.parts.high;
                    if (height_offset > (hidden_hover_offset + HOVER_HEIGHT)) {
                        actor->height_offset.parts.high -= HOVER_STEP;
                    } else if (height_offset < (hidden_hover_offset - 0x2A)) {
                        actor->height_offset.parts.high += HOVER_STEP;
                    }
                }
            }
            actor->tail.scratch.kid.bob_frame = 0;
            actor->action_state_flags &= ~KID_CLIP_ENDED;
        }
        if (actor_base->creature.state_flags & ACTOR_REFRESH_GROUND) {
            actor_base->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            tile_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                tile_center(sprite->tile_y),
                actor_base->creature.ground_height - HEIGHT_STEP);
            if (tile_height < TERRAIN_NO_FLOOR) {
                actor->height_offset.parts.high += actor_base->creature.ground_height - tile_height;
                actor_base->creature.ground_height = tile_height;
            }
        }
        motion->z.w.i = actor_base->creature.ground_height + actor->height_offset.parts.high + bob_offset;
        sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    }
}
