#ifndef DUNGEON_OVL_7E765800_H
#define DUNGEON_OVL_7E765800_H

struct SpriteFrameState;
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082E80.h"
#include "shared/sprite_source.h"
#include "sdk/rand.h"
#ifndef NULL
#define NULL 0
#endif


typedef struct Row_8189E934_Tail {
    s16 pad0;
    s16 tag;
    s32 copy;
    void *value;
} Row_8189E934_Tail;



/* Allocates an object, initializes its display data, and copies the input state. */
typedef struct Row_8189EA64_S_80024264_0 {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
    u8 pad_06[0x2];
    void * unk_08;
} Row_8189EA64_S_80024264_0;   /* arg0 in func_80024264 */

typedef struct Row_8189EA64_S_80024264_1 {
    u8 pad_00[0x14];
    u16 unk_14;
} Row_8189EA64_S_80024264_1;   /* owner in func_80024264 */

/* Advances the timed state sequence and updates the record channels and packed values. */


typedef struct Row_8189EBBC_S_800243BC_1 {
    s16 phase;
    s16 unk_02;
    s16 unk_04;
    u8 pad_06[0x2];
    void *unk_08;
} Row_8189EBBC_S_800243BC_1;   /* temp_v1 in func_800243BC */



/* Creates an object with a random sprite variant and copies its transform. */
void advance_sprite_animation_and_textures(void *record);
void select_record_entry_and_value(void *state, void *entries, short index);
extern u8 D_80024020[];
extern u8 transform_effect_sprite_source[];
extern s32 D_80024264;
extern s32 transform_effect_tag;
extern SpriteSourceEntry ice_wall_sprite_source[];
ObjectNodeHeader *allocate_display_object_and_copy_state(void *stored_value, ObjectPosition *input, s16 stored_tag);
void update_brightening_growth_effect(Row_8189EA64_S_80024264_0 *sequence, s32 unused,struct SpriteFrameState *record);
ObjectNodeHeader *create_randomized_transform_effect(void *owner_id, ObjectPosition *transform);
/* The callback body installed by create_actor_spell_effect for resource 24.
 * ObjectNodeHeader precedes it; position and sprite remain separate records. */
typedef s16 TransformHalf;

typedef struct TransformSpellState {
    ActorRecord *source;
    u16 *request_flags;
    u8 spell_id;
    u8 power;
    s16 phase;
    u16 pad_0c;
    TransformHalf direction;
    TransformHalf ticks;
    TransformHalf duration;
    s16 active;
    s16 tile_x;
    s16 tile_y;
    s16 height;
    u8 kind;
    u8 pad_1d[3];
    ObjectNodeHeader *visual;
} TransformSpellState;

void update_transform_spell(TransformSpellState *spell, ObjectPosition *motion, struct SpriteFrameState *sprite);
#endif
