#include "common.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "sdk/libgte.h"
#include "engine/node/allocation.h"
#include "town/map/object.h"
#include "town/map/animation.h"

extern void spawn_short_lived_objects_around_origin(struct ShortLivedSpawnerObject *self, struct ObjectPosition *origin);

typedef struct S_800BB798_0 {
    u8 pad_00[0xC];
    s32 unk_0C;
    s32 unk_10;
    u8 pad_14[4]; /* The position copy includes this last word. */
} S_800BB798_0;   /* arg0 in create_short_lived_spawner */


/* Converts polar spawn data to components and initializes a new object with it. */
s32 create_short_lived_spawner(S_800BB798_0 *spawn_data, s16 state_48, s16 state_4a) {
    s32 angle;
    s32 radius_fixed;
    s32 radius;
    s32 component;
    s32 trig_factor;
    ObjectNodeHeader *object;
    ShortLivedSpawnerObject *object_state;
    ObjectPosition *object_data;

    angle = spawn_data->unk_10 + g_game_work.view.camera_rotation.parts.viewAngle;
    radius_fixed = spawn_data->unk_0C;
    trig_factor = rcos(angle);
    radius = radius_fixed >> 0xC;
    component = radius * trig_factor;
    spawn_data->unk_0C = component;
    angle = spawn_data->unk_10 + g_game_work.view.camera_rotation.parts.viewAngle;
    trig_factor = rsin(angle);

    component = radius * trig_factor;
    spawn_data->unk_10 = component;
    object = allocate_list_node(0x312, &scene_object_list_anchor.next);
    if (object != NULL) {
        object_data = object->position;
        object->update_callback = &spawn_short_lived_objects_around_origin;
        __builtin_memcpy(object_data, spawn_data, sizeof(*object_data));
        object_state = NODE_BODY(object);
        object_state->timer = state_48;
        object_state->count = state_4a;
    }
    return 0;
}
