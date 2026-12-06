// ===================================================================================
// Into the bootloader, shared by Mythic Keys and the hardware check firmware
// ===================================================================================
//
// Jumping into the bootloader from a running USB connection is not reliable. Instead the
// pad notes the request in RESET_KEEP (a register a software reset keeps, a power-up
// clears), restarts, and jumps on the way up, before USB starts.

#pragma once
#include <stdint.h>

#define BOOT_KEEP_REQUEST  0xB0

// Restart, then enter the bootloader. Never returns.
void BOOT_restartInto(void);

// First thing at start-up, after the clock: enters the bootloader if it was requested,
// otherwise returns.
void BOOT_checkRequest(void);
