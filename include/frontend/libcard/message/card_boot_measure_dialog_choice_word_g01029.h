#ifndef FRONTEND_LIBCARD_MESSAGE_CARD_BOOT_MEASURE_DIALOG_CHOICE_WORD_G01029_H
#define FRONTEND_LIBCARD_MESSAGE_CARD_BOOT_MEASURE_DIALOG_CHOICE_WORD_G01029_H
/* The builder of the highlight packet of a dialog choice. */

#include "common.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

#include "frontend/libcard/message_dialog.h"
#include "slus.h"
#include "engine/text.h"

ColorCommand *card_boot_build_choice_highlight_packet(CardMessageDialogBody *dialog, ColorCommand *packet, s32 glyph_count);

#endif
