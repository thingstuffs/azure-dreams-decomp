#ifndef MAIN_TITLE_CALLBACKS_H
#define MAIN_TITLE_CALLBACKS_H
#include "common.h"
#include "frontend/settings.h"

struct Menu;
struct MainTitleValueEntry;
struct MainValue;
struct ColorEffect;
struct ObjectPosition;
void start_settings_after_transition(void *object_data_addr);
void create_settings_controller_and_flag_removal(void *entry);
void mark_node_for_removal(unsigned short *data);
void func_80089A14(unsigned short *data);
void handle_settings_menu_input(struct Menu *menu);
s32 build_settings_sprite_tiles(SettingsScreenBody *node_data, struct ObjectPosition *scroll_state);
void set_output(struct MainValue **value_slot, u8 *output, struct MainValue *value);
void cycle_owner_effect_color(struct ColorEffect *effect);
#endif
