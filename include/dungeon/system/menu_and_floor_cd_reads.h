#ifndef DUNGEON_SYSTEM_MENU_AND_FLOOR_CD_READS_H
#define DUNGEON_SYSTEM_MENU_AND_FLOOR_CD_READS_H
#include "engine/cd/cd_command_queue.h"
extern CdReadCommand spell_cache_reset_cd_parameters;
extern CdReadCommand fusion_read_descriptor;
extern CdReadCommand item_module_read_descriptors[];
void read_cd_and_reset_spell_selector(void);
void submit_control_command_six(void);
#endif
