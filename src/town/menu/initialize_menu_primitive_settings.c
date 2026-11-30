#include "town/menu/primitive_defaults.h"
#include "frontend/card/slot_details.h"
#include "common.h"
#include "frontend/card/menu_defaults.h"



extern s32 D_8002D694[1];
extern s32 D_8002D698[1];
extern s32 D_8002D69C[1];

extern s32 D_8002D6A4[1];
extern s32 D_8002D6A8[1];
/* Copies default primitive settings and configures a 512-wide menu primitive at (-160, -120). */
void initialize_menu_primitive_settings(MenuDisplayNode *work, MenuDisplayBlock *primitive, DisplayPositionWords *settings) {
    s32 setting;
    primitive->words[0] = menu_primitive_defaults[0];
    setting = menu_settings_defaults[0];
    primitive->words[1] = D_8002D694[0];
    primitive->words[2] = D_8002D698[0];
    primitive->words[3] = D_8002D69C[0];
    settings->unk0 = setting;
    settings->unk4 = D_8002D6A4[0];
    settings->unk8 = D_8002D6A8[0];
    work->block = primitive;
    work->vector = settings;
    work->draw_commands = 0;
    work->block->fields.x = -160;
    work->block->fields.y = -120;
    work->block->fields.depth = 512;
    work->block->fields.mode = 4;
}
