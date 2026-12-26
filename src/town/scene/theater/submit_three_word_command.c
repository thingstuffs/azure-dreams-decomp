#include "town/data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/service.h"

/* Builds and submits a three-word command sequence from the low 16 bits of the input. */
void submit_three_word_command(s32 command_value) {
    s32 *command_words;
    TownResourceContext *context;

    command_value &= 0xFFFF;
    command_value |= 0x06800000;
    theater_command_words.words[0] = command_value;
    command_value &= 0xFFFF;
    command_value |= 0x05000000;
    command_words = theater_command_words.words;
    command_words[1] = command_value;
    command_value &= 0xFFFF;
    command_value |= 0xFF000000;
    context = town_scene_root;
    command_words[2] = command_value;
    context->services->tcame_chase_set(0);
    town_scene_root->services->tcame_chase_fix(command_words);
}
