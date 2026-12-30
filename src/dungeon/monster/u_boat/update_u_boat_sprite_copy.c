#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"
#include "engine/entity.h"
#include "engine/graphics.h"
#include "slus.h"
#include "dungeon/data.h"
#include "dungeon/item.h"

#include "dungeon/effect/sprite/directional_depth_bias.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/actor_status_flags.h"
#include "shared/direction.h"

/* Keeps the U-Boat copy on its owner's position, facing, tint, scale and palette, and plays it faster during the
 * attack charge. Removes it when the owner changes to frames it does not go with, such as hurt, sleep or dive, turns
 * into a frog or is removed. */
void update_u_boat_sprite_copy(OwnerFacingEffectBody *body, ObjectPosition *position_data, SpriteFrameState *sprite)
{
    u8 sector_check;
    ObjectNodeHeader *owner_node;
    ActorRecord *owner_actor;
    SpriteFrameState *appearance;
    ObjectPosition *coords;
    GameWork *game_work;
    u8 *frames;

    s32 facing_check;
    ActorRecord *saved_actor;
    void *appearance_type;
    s32 direction_index;
    s32 angle_sector;
    s16 facing;

    owner_node = body->owner;
    owner_actor = NODE_BODY(owner_node);
    appearance = owner_node->sprite;
    coords = owner_node->position;

    apply_actor_status_tint(owner_actor->creature.state_flags, &sprite->color);

    saved_actor = owner_actor;
    if ((owner_actor->creature.state_flags & ACTOR_PARALYZED) == 0) {
        advance_sprite_animation_and_textures(sprite);
    }

    if (appearance->frameTable == uboat_attack_charge_frames) {
        advance_sprite_animation_and_textures(sprite);
        advance_sprite_animation_and_textures(sprite);
    }

    facing_check = (u16)owner_actor->creature.facing;
    facing = owner_actor->creature.facing;
    if (body->facing != facing) {
        body->facing = facing_check;
        frames = sprite->frameTable;
        select_sprite_entry(
            sprite,
            frames[VIEW_DIRECTION(facing)],
            0);
    }

    game_work = &g_game_work;
    angle_sector =
        (game_work->view.camera_rotation.parts.viewAngle + body->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
    direction_index = angle_sector & DIRECTION_MASK;
    sector_check = direction_index;

    angle_sector = body->view_sector;
    if (angle_sector != sector_check) {
        u8 *frame_table = sprite->frameTable;

        select_sprite_entry(sprite, frame_table[sector_check], 0);
        body->view_sector = direction_index;
    }

    sprite->flags = appearance->flags;
    position_data->x.w.i = coords->x.w.i;
    position_data->y.w.i = coords->y.w.i;
    position_data->z.w.i = coords->z.w.i;

    direction_index =
        (game_work->view.camera_rotation.parts.viewAngle + body->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT & DIRECTION_MASK;
    sprite->depth_bias = view_direction_depth_biases[(u8)direction_index] * 4;
    sprite->scale_x = appearance->scale_x;
    sprite->scale_y = appearance->scale_y;
    sprite->clut = appearance->clut;

    if ((owner_node->flags & NODE_REMOVE) == 0) {
        appearance_type = appearance->frameTable;
        if (appearance_type == uboat_hurt_direction_frames ||
            appearance_type == uboat_effect_end_frames ||
            appearance_type == uboat_reset_direction_frames ||
            appearance_type == uboat_sleep_direction_frames ||
            appearance_type == u_boat_sprite_copy_end_direction_frames ||
            appearance_type == uboat_timed_motion_frames ||
            appearance_type == uboat_timed_motion_frames_alt ||
            appearance_type == uboat_periscope_frames ||
            appearance_type == uboat_dive_frames) {
            NODE_MARK_REMOVE(body);
            saved_actor->tail.scratch.u_boat.state--;
            return;
        }
        if (get_entity_effect_value(&owner_actor->creature, STATUS_FROG) == 0) {
            return;
        }
    }

    NODE_MARK_REMOVE(body);
}
