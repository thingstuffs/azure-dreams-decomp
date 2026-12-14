#ifndef MODULE_TOWN_MAP_PROPS_H
#define MODULE_TOWN_MAP_PROPS_H
struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "town/map/animated_prop.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

/* Every interactive prop registers its body in the scene collider ring.
 * Each update below owns the data following its interaction script. */
/* The Yorozu item constructor stores its pair of alternating mesh indices at +0xA0. */
typedef struct YorozuMeshProp {
    SceneCollider scene;
    u8 pad_18[0x30];
    const u8 *interaction_script;
    u8 pad_4C[0x1C];
    u16 phase;
    u8 pad_6A[0x36];
    const s32 *mesh_indices;
} YorozuMeshProp;
struct LitMeshSprite;
struct SpriteSourceEntry;

/* Five map rows toggle between two sprite sources. */
typedef struct YorozuToggleProp {
    SceneCollider scene;
    u8 pad_18[0x30];
    const u8 *interaction_script;
    u8 pad_4C[0x1C];
    u16 phase;
    u8 pad_6A[0x36];
    struct SpriteSourceEntry *sources[2];
} YorozuToggleProp;

struct EventToriInBody;
struct EventToriChildBody;
/* The Yorozu pose prop saves its initial height before the installed animation advances. */
typedef struct YorozuPoseProp {
    SceneCollider scene;
    u8 pad_18[0x30];
    const u8 *interaction_script;
    u8 pad_4C[0x1C];
    s16 state;
    u8 pad_6A[2];
    s16 pose_ticks;
    u8 pad_6E[0x32];
    s32 base_height;
    s32 animation_index;
} YorozuPoseProp;
struct ObjectPosition;
#include "town/map/state.h"
#include "town/map/effect.h"
void advance_actor_animation_pose(struct YorozuPoseProp *actor, struct ObjectPosition *pose, SpriteFrameState *animation);
ObjectNodeHeader *allocate_list_node(s32 object_type, void *list);
s32 register_node(void *entry, void *registration_id);
#include "town/person.h"
int draw_linked_lit_meshes(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void *memcpy(void *dst, const void *src, u32 n);
/* The caller's historical short arguments are explicit casts in its body.
 * The grid helper's third argument is passed by retail and unused by it. */
#endif
