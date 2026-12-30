#ifndef ENGINE_SCRIPT_VM_H
#define ENGINE_SCRIPT_VM_H
/* Prototypes of the functions defined in src/engine/script/vm/. */

#include "common.h"
#include "engine/message/controller.h"
#include "sdk/libgpu_types.h"
#include "shared/runtime_dispatch.h"

struct FadeManagerBody;
struct ObjectPosition;
struct SpriteFrameState;
struct MessageWindow;
typedef struct MessageWindowImage {
    u8 pad00[4];
    RECT rect;
} MessageWindowImage;

/* A script address occupies four bytes in bytecode or one signed variable whose bits are interpreted as a 32-bit
 * address. */
static inline void *script_address_from_word(u32 address) {
    return (void *)(unsigned long)address;
}

/* Absolute branch operands are four little-endian bytes, at any alignment. */
static inline void *read_script_address(const u8 *operand) {
    return script_address_from_word(operand[0] + (operand[1] << 8) + (operand[2] << 16) +
                                    ((u32)operand[3] << 24));
}

/* copy_window_rect.c */
void copy_window_rect(RECT *dest, const MessageWindowImage *image);

/* copy_window_position_to_script_vars.c */
void copy_window_position_to_script_vars(void);

/* set_script_window_column_and_row.c */
void set_script_window_column_and_row(s16 column, s16 row);

/* script_add.c */
void script_add(struct MessageWindow *window);

/* script_call.c */
void script_call(struct MessageWindow *window);

/* script_call_native.c */
void script_call_native(struct MessageWindow *window);

/* script_call_service.c */
void script_call_service(struct MessageWindow *window);

/* script_call_service_from_table.c */
void script_call_service_from_table(struct MessageWindow *window);

/* script_sound_command.c */
void script_sound_command(struct MessageWindow *window);

/* script_call_variable.c */
void script_call_variable(struct MessageWindow *window);

/* script_yield.c */
void script_yield(struct MessageWindow *window);

/* script_clear_flag.c */
void script_clear_flag(struct MessageWindow *window);

/* script_clear_text_window.c */
void script_clear_text_window(struct MessageWindow *vm_state);

/* script_clear_variable.c */
void script_clear_variable(struct MessageWindow *window);

/* script_copy_variable_reversed.c */
void script_copy_variable_reversed(struct MessageWindow *window);

/* script_divide.c */
void script_divide(struct MessageWindow *window);

/* script_fill_variables.c */
void script_fill_variables(struct MessageWindow *window);

/* script_page_break.c */
void script_page_break(struct MessageWindow *window);

/* script_jump.c */
void script_jump(struct MessageWindow *window);

/* script_jump_by_choice.c */
void script_jump_by_choice(struct MessageWindow *window);

/* script_jump_if_flag_clear.c */
void script_jump_if_flag_clear(struct MessageWindow *window);

/* script_jump_if_flag_set.c */
void script_jump_if_flag_set(struct MessageWindow *window);

/* script_jump_if_negative.c */
void script_jump_if_negative(struct MessageWindow *window);

/* script_jump_if_nonnegative.c */
void script_jump_if_nonnegative(struct MessageWindow *window);

/* script_jump_if_nonpositive.c */
void script_jump_if_nonpositive(struct MessageWindow *window);

/* script_jump_if_nonzero.c */
void script_jump_if_nonzero(struct MessageWindow *window);

/* script_jump_if_positive.c */
void script_jump_if_positive(struct MessageWindow *window);

/* script_jump_if_zero.c */
void script_jump_if_zero(struct MessageWindow *window);

/* script_jump_to_variable.c */
void script_jump_to_variable(struct MessageWindow *window);

/* script_load_indirect.c */
void script_load_indirect(struct MessageWindow *window);

/* script_load_system_variable.c */
void script_load_system_variable(struct MessageWindow *window);

/* script_load_indirect_by_variable.c */
void script_load_indirect_by_variable(struct MessageWindow *window);

/* script_load_table_word_by_variable.c */
void script_load_table_word_by_variable(struct MessageWindow *window);

/* script_multiply.c */
void script_multiply(struct MessageWindow *window);

/* vm_op_noop.c */
void noop_scene_setup(void);
void noop_after_window_shrink(void);
void noop_after_menu_slot_release(void);
void noop_after_cursor_extent_completion(void);
void noop_runtime_record_idle(struct MessageWindow *window);
void noop_installed_script_action(struct MessageWindow *window);
void script_nop_02(void);
void script_nop_03(void);
void script_nop_04(void);
void script_nop(void);
void script_nop_0e(void);
void script_nop_10(void);
void script_nop_14(void);
void script_nop_1b(void);
void noop_script_terminator_action(struct MessageWindow *window);
void script_nop_1f(void);
void script_nop_20(void);
void script_nop_21(void);
void script_nop_22(void);
void script_nop_2d(void);
void noop_scene_setup_a(void);
void noop_scene_setup_b(void);
void func_8003B644(void);
void noop_scene_resource_setup(void);
void func_8003C064(void);
void noop_after_fade_ramp_completion(struct FadeManagerBody *manager, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite);

/* script_wait_loop_counter.c */
void script_wait_loop_counter(struct MessageWindow *window);

/* script_wait_sound_idle.c */
void script_wait_sound_idle(struct MessageWindow *window);

/* script_return.c */
void script_return(struct MessageWindow *window);

/* script_set_text_speed.c */
void script_set_text_speed(struct MessageWindow *window);

/* script_compare.c */
void script_compare(struct MessageWindow *window);

/* script_set_speaker_resource.c */
void script_set_speaker_resource(struct MessageWindow *parser);

/* script_set_speaker_resource_and_fallback.c */
void script_set_speaker_resource_and_fallback(struct MessageWindow *parser);

/* script_set_flag.c */
void script_set_flag(struct MessageWindow *window);

/* script_set_loop_counter.c */
void script_set_loop_counter(struct MessageWindow *window);

/* script_store_block_byte.c */
void script_store_block_byte(struct MessageWindow *window);

/* script_instant_text.c */
void script_instant_text(struct MessageWindow *window);

/* script_skip_byte.c */
void script_skip_byte(struct MessageWindow *window);

/* script_store_table_word.c */
void script_store_table_word(struct MessageWindow *window);

/* script_store_system_variable.c */
void script_store_system_variable(struct MessageWindow *window);

/* script_subtract.c */
void script_subtract(struct MessageWindow *window);

/* The jump table read by script_jump_by_choice stores consecutive script addresses. */
#define SCRIPT_CHOICE_ADDRESS_BYTES 4 /* Size of one encoded jump address */

#endif
