/* Light and dim the three fusion preview markers from left to right, advancing every two ticks. */
/* Light and dim the three fusion preview markers from left to right, advancing every two ticks. */
#include "dungeon/menu_cache_fusion.h"
#include "engine/graphics.h"
#include "engine/node/registration.h"
#include "shared/menu_display.h"

#define FUSION_INDICATOR_COUNT 3

enum FusionPart {
    FUSION_ROOT_PART = 0,
    FUSION_RIGHT_PART = 1,
    FUSION_MIDDLE_PART = 2,
    FUSION_LEFT_PART = 3,
};

#define FUSION_PHASE_COUNT 5

static const u8 cached_fusion_shade_phase[FUSION_PHASE_COUNT][FUSION_INDICATOR_COUNT] = {
    {0, 0, 0}, {0, 0, 1}, {0, 1, 2}, {1, 2, 0}, {2, 0, 0},
};

void shade_fusion_indicator(CachedFusionResult *result) {
    s32 index;

    for (index = 0; index < FUSION_INDICATOR_COUNT; index++) {
        const u8 intensity = cached_fusion_shade_phase[result->phase][index];

        if (intensity == 1) {
            result->parts[index + FUSION_RIGHT_PART].handler = menu_right_marker_commands;
            result->parts[index + FUSION_RIGHT_PART].position->color.word = COLOR_NEUTRAL;
        } else if (intensity == 2) {
            result->parts[index + FUSION_RIGHT_PART].handler = menu_right_marker_commands;
            result->parts[index + FUSION_RIGHT_PART].position->color.word = 0x00404040;
        } else {
            result->parts[index + FUSION_RIGHT_PART].handler = NULL;
        }
    }
}

/* Values of CachedFusionResult.phase. */
enum FusionIndicatorPhase {
    FUSION_OFF = 0, /* All three fusion arrows disappear for this part of the cycle */
    FUSION_LIGHT_LEFT = 1, /* Light only the left marker at X zero for two ticks */
    FUSION_LIGHT_CENTER = 2, /* Light the center marker at X four and leave the left marker dim */
    FUSION_LIGHT_RIGHT = 3, /* Light the right marker at X eight, dim the center and hide the left marker */
    FUSION_FADE_RIGHT = 4, /* Leave only the right marker dim for two ticks before the sweep goes blank */
};

void update_fusion_indicator(CachedFusionResult *result) {
    result->tick++;
    if (result->tick == 2) {
        result->tick = 0;
        result->phase = result->phase < FUSION_FADE_RIGHT ? result->phase + 1 : FUSION_OFF;
        shade_fusion_indicator(result);
    }
}

void position_fusion_indicator(CachedFusionResult *result) {
    result->parts[FUSION_ROOT_PART].position->x = 4;
    result->parts[FUSION_ROOT_PART].position->y = -44;
    result->parts[FUSION_ROOT_PART].position->depth = 512;
    result->parts[FUSION_LEFT_PART].position->x = 0;
    result->parts[FUSION_MIDDLE_PART].position->x = 4;
    result->parts[FUSION_RIGHT_PART].position->x = 8;
}

/* The result constructor supplies four parts. Link them in draw order. */
s32 init_fusion_result_parts(CachedFusionResult *result, s32 count) {
    ItemMenuPart *part = result->parts;
    s32 index;

    for (index = 0; index < count; index++) {
        MenuDisplayBlock *block = &result->blocks[index];
        s32 rotation_xy;

        block->words[0] = display_block_defaults.words[0];
        rotation_xy = display_vector_defaults.rotation_xy;
        block->words[1] = display_block_defaults.words[1];
        block->words[2] = display_block_defaults.words[2];
        block->words[3] = display_block_defaults.words[3];
        part->position = &block->fields;
        result->vectors[index].words.rotation_xy = rotation_xy;
        result->vectors[index].words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        result->vectors[index].words.offset_yz = display_vector_defaults.offset_yz;
        part->vector = &result->vectors[index];
        part->next = part + 1;
        part++;
    }
    part[-1].next = NULL;
    return 1;
}

ObjectNodeHeader *create_fusion_indicator(void) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);

    if (node != NULL) {
        CachedFusionResult *result = NODE_BODY(node);

        init_fusion_result_parts(result, FUSION_PART_COUNT);
        position_fusion_indicator(result);
        node->sprite = (SpriteFrameState *)result->parts;
        node->update_callback = update_fusion_indicator;
        register_node(node, draw_tinted_node_sprites_scratch);
    }
    return node;
}
