#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
#include "engine/text.h"

/* Copy two templates into entity buffers, link them to the header, and apply defaults. */
void init_menu_display_node_from_defaults(MenuDisplayNode *entity, MenuDisplayBlock *main_data, StorageVector *aux_data) {
    MenuDisplayBlock *main_template = &display_block_defaults;
    DisplayPositionWords *aux_template = &display_vector_defaults;
    s32 *aux_first_word;

    main_data->words[0] = main_template->words[0];
    aux_first_word = &aux_template->rotation_xy;
    main_data->words[1] = main_template->words[1];
    main_data->words[2] = main_template->words[2];
    main_data->words[3] = main_template->words[3];

    aux_data->words.rotation_xy = *aux_first_word;
    aux_data->words.rotation_z_offset_x = aux_template->rotation_z_offset_x;
    aux_data->words.offset_yz = aux_template->offset_yz;

    entity->block = main_data;
    entity->vector = aux_data;
    entity->draw_commands = 0;

    entity->block->fields.x = -0xA0;
    entity->block->fields.y = -0x78;
    entity->block->fields.depth = 0x200;
    entity->block->fields.order = 4;
}
