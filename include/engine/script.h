#ifndef ENGINE_SCRIPT_H
#define ENGINE_SCRIPT_H
/* Prototypes of the functions defined in src/engine/script/. */

#include "common.h"
#include "engine/message.h"
#include "engine/script/opcodes.h"

struct MessageWindow;

/* One script_opcode_handlers slot. The handlers read different views of the
 * script context, so the slot leaves their parameters unspecified. */
typedef void (*ScriptOpcodeHandler)();

/* Defined with its interpreter in src/engine/script/vm/script_interpreter.c. */
extern ScriptOpcodeHandler script_opcode_handlers[SCRIPT_OP_COUNT];
/* The result occupies the final word of the resident script value queue. */
extern int script_status[];

struct MessageWindow;

/* call_script.c */
void call_script(u8 *script);

/* flag_script_list_nonempty.c */
void request_script_reset_if_objects_present(void);

struct ScriptController;

/* is_list_nonempty.c */
s32 is_list_nonempty(struct ScriptController *controller);

/* is_script_list_nonempty.c */
void is_script_list_nonempty(void);

/* opcode_01_play_sound_when_idle.c */
void script_end_message(struct MessageWindow *window);

/* opcode_06_wait_status.c */
void script_wait_voice_then_advance(struct MessageWindow *window);

/* opcode_10_next_text_row.c */
void script_new_line(struct MessageWindow *window);

/* opcode_15_start_motion.c */
void script_set_actor_motion(struct MessageWindow *window);

/* opcode_17_install_action.c */
void script_wait_button(struct MessageWindow *window);

/* opcode_18_wait_ticks.c */
void script_wait_frames(struct MessageWindow *window);

/* opcode_19_wait_resident_bit.c */
void script_wait_flag_set(struct MessageWindow *window);

/* opcode_25_set_state_bytes.c */
void script_choice_menu(struct MessageWindow *window);

/* opcode_29_dispatch_command.c */
void script_play_voice_cue(struct MessageWindow *window);

/* opcode_35_install_action.c */
void script_park(struct MessageWindow *window);

/* opcode_36_read_entry_byte.c */
void script_wait_actor_ready(struct MessageWindow *window);

/* opcode_37_read_handler_arg.c */
void script_poll_service(struct MessageWindow *window);

/* opcode_38_select_indexed_handler.c */
void script_call_indexed_handler(struct MessageWindow *window);

/* opcode_39_read_handler_pair.c */
void script_poll_group_handler(struct MessageWindow *window);

/* opcode_42_set_state_bytes_clear_b.c */
void script_timed_choice_menu(struct MessageWindow *window);

/* opcode_44_set_state_bytes_set_handler.c */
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

/* opcode_78_store_word_indirect_immediate.c */
void script_store_indirect(MessageWindow *window);

/* opcode_80_store_word_indirect_indexed.c */
void script_store_indirect_by_variable(MessageWindow *window);

/* remove_all_controller_nodes.c */
void remove_all_controller_nodes(struct ScriptController *controller);

/* service_script_controller.c */
s32 is_runtime_script_or_map_change_pending(void);

/* set_flag_if_list_nonempty.c */
void set_flag_if_list_nonempty(struct ScriptController *controller);

/* set_script_address.c */
void set_script_address(u8 *script);

/* set_script_record_buffer.c */
void set_script_record_buffer(s32 *command_words);

/* set_script_record_byte.c */
void set_script_record_byte(s32 value);

/* start_script.c */
void start_script(u8 *script);

#endif
