#ifndef ENGINE_SCRIPT_H
#define ENGINE_SCRIPT_H
/* Prototypes of the functions defined in src/engine/script/. */

#include "common.h"
#include "engine/message.h"
#include "engine/script/opcodes.h"

struct MessageWindow;

/* The interpreter passes a MessageWindow pointer. The opcode table leaves parameters unspecified because some
 * handlers take no arguments. */
typedef void (*ScriptOpcodeHandler)();

/* Defined with its interpreter in src/engine/script/vm/interpret_script_opcodes.c. */
extern ScriptOpcodeHandler script_opcode_handlers[SCRIPT_OP_COUNT];

struct MessageWindow;

/* call_script.c */
void call_script(u8 *script);

/* request_script_reset_if_objects_present.c */
void request_script_reset_if_objects_present(void);

struct ScriptController;

/* is_list_nonempty.c */
s32 is_list_nonempty(struct ScriptController *controller);

/* check_runtime_window_list.c */
void check_runtime_window_list(void);

/* script_end_message.c */
void script_end_message(struct MessageWindow *window);

/* script_wait_voice_then_advance.c */
void script_wait_voice_then_advance(struct MessageWindow *window);

/* script_new_line.c */
void script_new_line(struct MessageWindow *window);

/* script_set_actor_motion.c */
void script_set_actor_motion(struct MessageWindow *window);

/* script_wait_button.c */
void script_wait_button(struct MessageWindow *window);

/* script_wait_frames.c */
void script_wait_frames(struct MessageWindow *window);

/* script_wait_flag_set.c */
void script_wait_flag_set(struct MessageWindow *window);

/* script_choice_menu.c */
void script_choice_menu(struct MessageWindow *window);

/* script_play_voice_cue.c */
void script_play_voice_cue(struct MessageWindow *window);

/* script_park.c */
void script_park(struct MessageWindow *window);

/* script_wait_actor_ready.c */
void script_wait_actor_ready(struct MessageWindow *window);

/* script_poll_service.c */
void script_poll_service(struct MessageWindow *window);

/* script_call_indexed_handler.c */
void script_call_indexed_handler(struct MessageWindow *window);

/* script_poll_group_handler.c */
void script_poll_group_handler(struct MessageWindow *window);

/* script_timed_choice_menu.c */
void script_timed_choice_menu(struct MessageWindow *window);

/* script_wide_choice_menu.c */
void script_wide_choice_menu(struct MessageWindow *window);

/* opcode_51_copy_value.c */
void script_copy_variable_a(struct MessageWindow *window);

/* opcode_52_set_immediate.c */
void script_set_variable_a(struct MessageWindow *window);

/* opcode_54_load_indexed_word.c */
void script_load_table_word_a(struct MessageWindow *window);

/* opcode_68_copy_value.c */
void script_copy_variable_b(struct MessageWindow *window);

/* opcode_69_set_immediate.c */
void script_set_variable_b(struct MessageWindow *window);

/* opcode_70_load_indexed_word.c */
void script_load_table_word_b(struct MessageWindow *window);

/* script_store_indirect.c */
void script_store_indirect(MessageWindow *window);

/* script_store_indirect_by_variable.c */
void script_store_indirect_by_variable(MessageWindow *window);

/* remove_all_controller_nodes.c */
void remove_all_controller_nodes(struct ScriptController *controller);

/* is_runtime_script_or_map_change_pending.c */
s32 is_runtime_script_or_map_change_pending(void);

/* set_flag_if_list_nonempty.c */
void set_flag_if_list_nonempty(struct ScriptController *controller);

/* set_script_address.c */
void set_script_address(u8 *script);

/* set_script_record_buffer.c */
void set_script_record_buffer(u8 *commands);

/* set_runtime_script_text_speed.c */
void set_runtime_script_text_speed(s32 value);

/* start_script.c */
void start_script(u8 *script);

#endif
