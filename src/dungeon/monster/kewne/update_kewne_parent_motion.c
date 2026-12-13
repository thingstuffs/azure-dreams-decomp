#include "shared/entity.h"
#include "common.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/graphics.h"


extern s32 update_actor_transform_from_parent(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);

struct SpriteFrameState;

extern u8 kewne_frame_set_1[9];

/* Update actor and entity state after checking the map object. */
void update_kewne_parent_motion(ActorRecord *actor, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object)
{
    if (update_actor_transform_from_parent(actor, action, entity, map_object) != 0) {
        if ((check_actor_floor_trap(entity, map_object) << 16) > 0) {
            actor->unk_8C.address = kewne_action_resume_address;
            return;
        }
    } else if (entity->frameTable == kewne_frame_set_1 &&
               !(map_object->flags1C & 0x208)) {
        entity->frameTable = kewne_direction_frames;
        select_sprite_entry(entity,
                      kewne_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + map_object->facing + 0x100) >> 9) & 7],
                      0);
    }
}
