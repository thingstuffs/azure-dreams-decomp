/* Accumulates an effect value and creates a pair of objects with offset positions. */
/* inferred-strong paired_offset_effects_g00579; joins CL:town/func_800A97E8; no crossing cuts. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A97E8. */
#include "town/menu/paired_offset_effects_g00579.h"
#include "town/person/effects.h"
#include "town/menu.h"
#include "town/menu/effect_callbacks_api.h"
#include "town/menu/object.h"

/* Increases the step by four, adds it to a capped value, and creates paired effects when it reaches 0x400. */
void advance_effect_ramp_and_spawn_pair(void *updateState, s32 unused1, s32 unused2, void *accumulatorState) {
    u16 step;
    u16 accumulatedValue;

    step = *(u16 *) ((u8 *) updateState + 0x90) + 4;
    *(u16 *) ((u8 *) updateState + 0x90) = step;
    accumulatedValue = *(u16 *) ((u8 *) accumulatorState + 0x16) + step;
    *(u16 *) ((u8 *) accumulatorState + 0x16) = accumulatedValue;
    if (accumulatedValue >= 0x400) {
        accumulatedValue = 0x400;
        *(u16 *) ((u8 *) accumulatorState + 0x16) = accumulatedValue;
    }
    if (*(u16 *) ((u8 *) accumulatorState + 0x16) == 0x400) {
        create_paired_offset_effects((S_800A6F48_10 *)updateState, (S_800A6F48_0 *)updateState,
            (IntVector3 *)unused2, (S_800A6F48_11 *)accumulatorState);
    }
}

/* Creates two offset objects, adjusts their components, and initializes the owner and color. */
void create_paired_offset_effects(S_800A6F48_10 *owner, S_800A6F48_0 *spawn_state, IntVector3 *origin, S_800A6F48_11 *color) {
    s32 position[5];
    PairedEffectOffsets *offset_data;
    PairedEffectOffsets *second_offset_data;
    s32 y_component;
    s32 z_component;
    u32 offset_sum;
    ObjectNodeHeader *first_object;
    TownObjectRecord *object_body;
    ObjectPosition *first_y_data;
    ObjectPosition *first_z_data;
    ObjectPosition *second_y_data;

    spawn_state->unk_0C = &paired_effect_spawn_offsets;
    offset_sum = paired_effect_spawn_offsets.first_component + paired_effect_spawn_offsets.second_component;
    position[0] = origin->x + ((s32) (offset_sum + (offset_sum >> 0x1F)) >> 1);
    offset_data = spawn_state->unk_0C;
    position[1] = origin->y + offset_data->first_component + offset_data->second_component;
    position[2] = origin->z;
    first_object = create_preset_sprite_object(position);
    first_object->position->velocity_x.v = 0x10000;
    first_y_data = first_object->position;
    y_component = first_y_data->velocity_y.v;
    first_y_data->velocity_y.v = (y_component / 4);
    first_z_data = first_object->position;
    z_component = first_z_data->velocity_z.v;
    first_z_data->velocity_z.v = (z_component / 4);
    object_body = NODE_BODY(first_object);
    object_body->unk_90 = 0;
    spawn_person_radial_effects(position);
    second_offset_data = spawn_state->unk_0C;
    position[0] = origin->x - ((second_offset_data->first_component
        + second_offset_data->second_component) / 3);
    first_object = create_preset_sprite_object(position);
    first_object->position->velocity_x.v = -0x8000;
    second_y_data = first_object->position;
    second_y_data->velocity_y.v = (second_y_data->velocity_y.v / 3);
    object_body = NODE_BODY(first_object);
    object_body->unk_90 = 0;
    spawn_person_radial_effects(position);
    owner->unk_50 = update_three_axis_scale_effect;
    owner->unk_6C = 0xA;
    color->unk_0E = 0x80;
    color->unk_0D = 0x80;
    color->unk_0C = 0x80;
}
