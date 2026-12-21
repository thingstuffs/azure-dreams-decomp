/* Accumulates an effect value and creates a pair of objects with offset positions. */
/* inferred-strong paired_offset_effects_g00579; joins CL:town/func_800A97E8; no crossing cuts. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A97E8. */
#include "town/menu/paired_offset_effects_g00579.h"
#include "town/person/effects.h"
#include "town/menu.h"
#include "town/menu/effect_callbacks_api.h"
#include "town/menu/object.h"

/* Increases the step by four, adds it to a capped value, and creates paired effects when it reaches 0x400. */
void advance_effect_ramp_and_spawn_pair(TownObjectRecord *updateState, s32 unused1, s32 unused2, SpriteFrameState *accumulatorState) {
    u16 step;
    u16 accumulatedValue;

    step = (u16)updateState->unk_90 + 4;
    updateState->unk_90 = step;
    accumulatedValue = accumulatorState->angle_x + step;
    accumulatorState->angle_x = accumulatedValue;
    if (accumulatedValue >= 0x400) {
        accumulatedValue = 0x400;
        accumulatorState->angle_x = accumulatedValue;
    }
    if (accumulatorState->angle_x == 0x400) {
        create_paired_offset_effects(updateState, (PairedEffectState *)updateState,
            (IntVector3 *)unused2, accumulatorState);
    }
}

/* Creates two offset objects, adjusts their components, and initializes the owner and color. */
void create_paired_offset_effects(TownObjectRecord *owner, PairedEffectState *spawn_state, IntVector3 *origin, SpriteFrameState *color) {
    ObjectPosition position;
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

    spawn_state->offsets = &paired_effect_spawn_offsets;
    offset_sum = paired_effect_spawn_offsets.first_component + paired_effect_spawn_offsets.second_component;
    position.x.v = origin->x + ((s32) (offset_sum + (offset_sum >> 0x1F)) >> 1);
    offset_data = spawn_state->offsets;
    position.y.v = origin->y + offset_data->first_component + offset_data->second_component;
    position.z.v = origin->z;
    first_object = create_preset_sprite_object(&position);
    first_object->position->velocity_x.v = 0x10000;
    first_y_data = first_object->position;
    y_component = first_y_data->velocity_y.v;
    first_y_data->velocity_y.v = (y_component / 4);
    first_z_data = first_object->position;
    z_component = first_z_data->velocity_z.v;
    first_z_data->velocity_z.v = (z_component / 4);
    object_body = NODE_BODY(first_object);
    object_body->unk_90 = 0;
    spawn_person_radial_effects(&position);
    second_offset_data = spawn_state->offsets;
    position.x.v = origin->x - ((second_offset_data->first_component
        + second_offset_data->second_component) / 3);
    first_object = create_preset_sprite_object(&position);
    first_object->position->velocity_x.v = -0x8000;
    second_y_data = first_object->position;
    second_y_data->velocity_y.v = (second_y_data->velocity_y.v / 3);
    object_body = NODE_BODY(first_object);
    object_body->unk_90 = 0;
    spawn_person_radial_effects(&position);
    owner->state_callback.as_pm = update_three_axis_scale_effect;
    owner->timer = 0xA;
    color->color.c.b = 0x80;
    color->color.c.g = 0x80;
    color->color.c.r = 0x80;
}
