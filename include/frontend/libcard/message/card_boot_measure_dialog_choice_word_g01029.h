#ifndef FRONTEND_LIBCARD_MESSAGE_CARD_BOOT_MEASURE_DIALOG_CHOICE_WORD_G01029_H
#define FRONTEND_LIBCARD_MESSAGE_CARD_BOOT_MEASURE_DIALOG_CHOICE_WORD_G01029_H
/* card boot measure dialog choice word g01029. Shared declarations. */

#include "common.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

#include "frontend/libcard/message_dialog.h"
#include "slus.h"
#include "engine/text.h"

/* Functions defined in this file. */
ColorCommand *card_boot_build_slot_marker_packet(CardMessageDialogBody *dialog, ColorCommand *packet, s32 slot_index);

#endif
