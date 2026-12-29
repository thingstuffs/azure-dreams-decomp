#include "common.h"
#include "frontend/libcard.h"
#include "sdk/libapi.h"

/* Start root counter 2 inside a critical section. */
void card_boot_start_hardware_counter(void) {
    EnterCriticalSection();
    StartRCnt(0xF2000002);
    ExitCriticalSection();
}
