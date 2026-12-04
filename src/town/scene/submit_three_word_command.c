#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/service.h"

/* Builds and submits a three-word command sequence from the low 16 bits of the input. */
void submit_three_word_command(s32 command_value) {
    s32 *command_words;
    Rec_D_80016000 *context;

    command_value &= 0xFFFF;
    command_value |= 0x06800000;
    D_80019158.values[0] = command_value;
    command_value &= 0xFFFF;
    command_value |= 0x05000000;
    command_words = D_80019158.values;
    command_words[1] = command_value;
    command_value &= 0xFFFF;
    command_value |= 0xFF000000;
    context = town_scene_root;
    command_words[2] = command_value;
    context->services->callback_208(0);
    town_scene_root->services->callback_224(command_words);
}
