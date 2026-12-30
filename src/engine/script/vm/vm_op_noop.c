/* Empty script operations and idle callbacks for completed window, menu and runtime actions. */
#include "common.h"
#include "engine/script/vm.h"

/* Returns without performing any work. */
void noop_scene_setup(void) {
}

/* Returns without performing any work. */
void noop_after_window_shrink(void) {
}

/* Returns without performing any work. */
void noop_after_menu_slot_release(void) {
}

/* Returns without performing any work. */
void noop_after_cursor_extent_completion(void) {
}

/* The window stays parked until a new script is installed. */
void noop_runtime_record_idle(struct MessageWindow *window) {
    (void)window;
}

/* The window's message handler while the script is parked: returns without performing any work. */
void noop_installed_script_action(struct MessageWindow *window) {
    (void)window;
}

/* Opcode 0x02: No-op. */
void script_nop_02(void) {
}

/* Opcode 0x03: No-op. */
void script_nop_03(void) {
}

/* Opcode 0x04: No-op. */
void script_nop_04(void) {
}

/* Opcodes 0x00, 0x07, 0x28, 0x29, 0x51, 0x52: do nothing. Byte 0x00 itself is the text return and is never
 * dispatched. */
void script_nop(void) {
}

/* Opcode 0x0E: No-op. */
void script_nop_0e(void) {
}

/* Opcode 0x10: No-op. */
void script_nop_10(void) {
}

/* Opcode 0x14: No-op. */
void script_nop_14(void) {
}

/* Opcode 0x1B: No-op. */
void script_nop_1b(void) {
}

/* No-op sentinel installed by the page-break opcode. */
void noop_script_terminator_action(struct MessageWindow *window) {
    (void)window;
}

/* Opcode 0x1F: No-op. */
void script_nop_1f(void) {
}

/* Opcode 0x20: No-op. */
void script_nop_20(void) {
}

/* Opcode 0x21: No-op. */
void script_nop_21(void) {
}

/* Opcode 0x22: No-op. */
void script_nop_22(void) {
}

/* Opcode 0x2D: No-op. */
void script_nop_2d(void) {
}

/* Returns without performing any work. */
void noop_scene_setup_a(void) {
}

/* Returns without performing any work. */
void noop_scene_setup_b(void) {
}

/* Returns without performing any work. */
void func_8003B644(void) {
}

/* Returns without performing any work. */
void noop_scene_resource_setup(void) {
}

/* Returns without performing any work. */
void func_8003C064(void) {
}

/* Returns without performing any work. */
void noop_after_fade_ramp_completion(struct FadeManagerBody *manager, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite) {}
