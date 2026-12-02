#include "script_symbols.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#define ARG0_TYPE s16
#define ARG1_TYPE s16
#define ARG2_TYPE s16
#define ARG3_TYPE s16
#include "common.h"
#include "shared/position_views.h"
#include "town/person/position.h"
#include "engine/object.h"
#include "town/event/state.h"
#include "town/person/object/run_object_callback_api.h"
#include "town/person/timed_actor_motion_g00677_api.h"

typedef struct Work { u8 pad_00[0x6C]; s16 timer; u8 pad_6E[0x28]; s8 variant; } Work;
typedef struct Node { u8 pad_00[8]; ObjectPosition *header; SpriteFrameState *aux; u8 pad_10[0x10]; Work work; } Node;
extern void register_node_if_unregistered(void *block_data, void *registration_id);
extern void initialize_object_entries(Work * , SpriteFrameState *, void *);

extern struct ObjectNodeHeader scene_object_list_anchor;


extern s32 mia_storker_heading_entries[];
/* mia_storker_set: Creates a node and initializes its header and work data. */
void mia_storker_set(ARG0_TYPE work_value, ARG1_TYPE work_byte, ARG2_TYPE header_value_02, ARG3_TYPE header_value_06)
{
    Node *node;
    ObjectPosition *header;
    Work *work;
    SpriteFrameState *node_aux;
    if (test_resident_bitmap_bit(snf_truth) == 0)
        return;
    node = create_town_effect_object(&scene_object_list_anchor, 0, run_object_callback, turn_object_after_timeout);
    if (node == 0)
        return;
    header = node->header;
    node_aux = node->aux;
    work = &node->work;
    work->timer = work_value;
    work->variant = work_byte;
    header->x.w.i = header_value_02;
    header->y.w.i = header_value_06;
    header->z.w.i = query_lowered_transform_position(header);
    initialize_object_entries(work, node_aux, mia_storker_heading_entries);
    register_node_if_unregistered(work, project_sprite_chain);
}
