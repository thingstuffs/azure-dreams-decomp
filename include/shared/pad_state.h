#ifndef SHARED_PAD_STATE_H
#define SHARED_PAD_STATE_H
/* D_801379A8: the menu repeat handler reads held at +0 and pressed at +8.
 * +4 is unclassified. The standalone +8 symbol has an unresolved declaration
 * identity; volatile scalar consumers retain their declarations until exact. */
/* Controller snapshot used by the memory-card menu and its key-repeat handler.
 * The card input service supplies held and newly pressed masks. */
typedef struct PadState {
    /* 0x00 */ int held; /* held controller-button bits; directions use 0x1000/0x2000/0x4000/0x8000 */
    /* 0x04 */ int unk_04;
    /* 0x08 */ int pressed; /* newly pressed controller-button bits, used for single menu actions */
} PadState;
extern PadState boot_pad_state;

/* Current, previous and newly pressed controller words rooted at GameWork.buttons. */
/* Three consecutive input-history words within GameWork, starting at buttons.
 * update_controller_buttons_and_triggers saves the old sample and computes the trigger mask. */
typedef struct ControllerButtonHistory {
    int cur; /* current held-button mask */
    int old; /* previous held-button mask */
    int trg; /* newly pressed bits, (cur ^ old) & cur */
} ControllerButtonHistory;

/* Digital pad buttons, as read_combined_controller_buttons packs them. */
#define PAD_L2 0x1
#define PAD_R2 0x2
#define PAD_L1 0x4
#define PAD_R1 0x8
#define PAD_TRIANGLE 0x10
#define PAD_CIRCLE 0x20
#define PAD_CROSS 0x40
#define PAD_SQUARE 0x80
#define PAD_SELECT 0x100
#define PAD_START 0x800
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000
#define PAD_DIRECTIONS 0xF000 /* any direction button */
#define PAD_SECOND(b) ((b) << 16) /* the same button of the second controller */

#endif
