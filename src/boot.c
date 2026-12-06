// ===================================================================================
// Into the bootloader (see boot.h)
// ===================================================================================

#include "ch554.h"
#include "system.h"
#include "boot.h"

void BOOT_restartInto(void) {
  RST_keep(BOOT_KEEP_REQUEST);
  RST_now();
  while(1);                                 // the reset takes a few cycles
}

void BOOT_checkRequest(void) {
  if(RST_getKeep() != BOOT_KEEP_REQUEST) return;
  RST_keep(0);                              // once: the next start is a normal one
  BOOT_now();
}
