#include "town/scene/collision.h"
#include "common.h"
#include "engine/audio.h"
#include "town/event/object.h"
#include "town/event.h"
#include "slus.h"

/* Start an object's carried state: stop it, turn its collision off and follow the player; a Music Box also starts its
 * music. */
void init_carried_object_and_play_music_box(TownObjectRecord *object, struct MovingCollider *collider,
                                            ObjectPosition *motion, struct SpriteFrameState *unused_sprite) {
    collider->head.active = 0;
    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_z.v = 0;
    object->state_callback = position_carried_object_and_dispatch;
    if (is_music_box_item(&object->item) != 0) {
        load_sound_stream_and_sound_set(0x26, SOUND_SET_TOWN);
        SD_Call(AUDIO_PLAY_SEQUENCE);
    }
}
