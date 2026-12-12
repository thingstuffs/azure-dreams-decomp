#ifndef DUNGEON_CD_CONTROL_H
#define DUNGEON_CD_CONTROL_H
#include "modules/control_cd.h"
extern s8 spell_effect_selector_cache;
extern u8 spell_cache_reset_cd_parameters[];
extern u8 control_command_six_parameters[];
extern u8 item_module_read_descriptors[];
void submit_control_and_reset_status(void);
void submit_control_command_six(void);
#endif
