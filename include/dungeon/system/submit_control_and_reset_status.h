#ifndef DUNGEON_CD_CONTROL_H
#define DUNGEON_CD_CONTROL_H
#include "modules/control_cd.h"
extern u8 spell_cache_reset_cd_parameters[];
extern u8 fusion_read_descriptor[];
extern u8 item_module_read_descriptors[];
void read_cd_and_reset_spell_selector(void);
void submit_control_command_six(void);
#endif
