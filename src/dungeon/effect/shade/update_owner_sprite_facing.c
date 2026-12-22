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

#include "modules/dungeon_ovl_7f43f800_p01.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/actor_status_flags.h"

/* Updates entity appearance, position, and facing from its owner and effect state. */
void update_owner_sprite_facing(OwnerFacingEffectBody *owner_data, ObjectPosition *position_data, SpriteFrameState *entity)
{
    u8 sector_check;
    ObjectNodeHeader *record;
    ActorRecord *effect;
    SpriteFrameState *appearance;
    ObjectPosition *coords;
    GameWork *angle_table;
    u8 *frames;

    s32 facing_check;
    ActorRecord *saved_actor;
    void *appearance_type;
    s32 direction_index;
    s32 angle_sector;
    s16 effect_angle;

    record = owner_data->owner;
    effect = NODE_BODY(record);
    appearance = record->sprite;
    coords = record->position;

    apply_monster_koyaw_data(effect->flags1C, &entity->color.c.r);

    saved_actor = effect;
    if ((effect->flags1C & ACTOR_PARALYZED) == 0) {
        advance_sprite_animation_and_textures(entity);
    }

    if (appearance->frameTable == u_boat_frame_set_1) {
        advance_sprite_animation_and_textures(entity);
        advance_sprite_animation_and_textures(entity);
    }

    facing_check = (u16)effect->facing;
    effect_angle = effect->facing;
    if (owner_data->facing != effect_angle) {
        owner_data->facing = facing_check;
        frames = entity->frameTable;
        select_sprite_entry(
            entity,
            frames[(g_game_work.view.camera_rotation.parts.viewAngle + effect_angle + 0x100) >> 9 & 7],
            0);
    }

    angle_table = &g_game_work;
    angle_sector =
        (angle_table->view.camera_rotation.parts.viewAngle + owner_data->facing + 0x100) >> 9;
    direction_index = angle_sector & 7;
    sector_check = direction_index;

    angle_sector = owner_data->view_sector;
    if (angle_sector != sector_check) {
        u8 *frame_table = entity->frameTable;

        select_sprite_entry(entity, frame_table[sector_check], 0);
        owner_data->view_sector = direction_index;
    }

    entity->flags = appearance->flags;
    position_data->x.w.i = coords->x.w.i;
    position_data->y.w.i = coords->y.w.i;
    position_data->z.w.i = coords->z.w.i;

    direction_index =
        (angle_table->view.camera_rotation.parts.viewAngle + owner_data->facing + 0x100) >> 9 & 7;
    entity->depth_bias = (s32)view_direction_depth_biases[(u8)direction_index] * 4;
    entity->scale_x = appearance->scale_x;
    entity->scale_y = appearance->scale_y;
    entity->clut = appearance->clut;

    if ((record->flags & NODE_REMOVE) == 0) {
        appearance_type = appearance->frameTable;
        if (appearance_type == uboat_ready_frames ||
            appearance_type == uboat_aura_cancel_frames ||
            appearance_type == u_boat_frame_set ||
            appearance_type == uboat_action_frames ||
            appearance_type == u_boat_frame_set_2 ||
            appearance_type == uboat_timed_motion_frames ||
            appearance_type == uboat_timed_motion_frames_alt ||
            appearance_type == uboat_aura_later_frames ||
            appearance_type == uboat_aura_start_frames) {
            NODE_MARK_REMOVE(owner_data);
            saved_actor->tail.scratch.u_boat.state--;
            return;
        }
        if ((get_entity_effect_value(effect, STATUS_FROG) << 16) == 0) {
            return;
        }
    }

    NODE_MARK_REMOVE(owner_data);
}
