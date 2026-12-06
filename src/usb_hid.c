// ===================================================================================
// USB HID Functions for CH551, CH552 and CH554
// ===================================================================================

#include "ch554.h"
#include "usb.h"
#include "usb_hid.h"
#include "usb_descr.h"
#include "usb_handler.h"

// ===================================================================================
// Variables and Defines
// ===================================================================================

volatile __bit HID_EP1_writeBusyFlag = 0;                   // upload pointer busy flag
volatile __bit HID_EP1_hostAway = 0;                        // the host stopped reading EP1
volatile __bit HID_EP2_readyFlag = 0;                       // a config message waits
volatile uint8_t HID_EP2_len;                               // its length
extern uint8_t UsbConfig;                                   // set by SET_CONFIGURATION

// ===================================================================================
// Front End Functions
// ===================================================================================

// Setup USB HID
void HID_init(void) {
  USB_init();
  UEP1_T_LEN  = 0;
}

// Send HID report
void HID_sendReport(__xdata uint8_t* buf, uint8_t len) {
  uint8_t i;
  uint16_t wait = 0;
  // Not configured yet (no host, or still enumerating): the host would never poll and
  // the busy flag would never clear.
  if(!UsbConfig) return;
  // A host that stops polling (suspend) must not hang the pad until the watchdog resets
  // it: wait 65536 turns of this loop (some 100 ms, to measure on a pad), once. From then
  // on, and until the host reads EP1 again, reports do not wait at all.
  if(!HID_EP1_hostAway) {
    while(HID_EP1_writeBusyFlag) {                          // wait for ready to write
      if(++wait == 0) { HID_EP1_hostAway = 1; break; }
    }
  }
  // Still busy: the report in EP1 was never read. Take it back and put this one in its
  // place, so the host finds the latest state when it polls again. Dropping this one
  // instead would leave a key press in EP1 without its release: a stuck key at wake-up.
  IE_USB = 0;                                               // not while HID_EP1_IN runs
  UEP1_CTRL = UEP1_CTRL & ~MASK_UEP_T_RES | UEP_T_RES_NAK;
  IE_USB = 1;
  for(i=0; i<len; i++) EP1_buffer[i] = buf[i];              // copy report to EP1 buffer
  UEP1_T_LEN = len;                                         // set length to upload
  HID_EP1_writeBusyFlag = 1;                                // set busy flag
  UEP1_CTRL = UEP1_CTRL & ~MASK_UEP_T_RES | UEP_T_RES_ACK;  // upload data and respond ACK
}

// ===================================================================================
// HID-Specific USB Handler Functions
// ===================================================================================

// Setup HID endpoints
void HID_setup(void) {
  UEP1_DMA    = EP1_ADDR;                   // EP1 data transfer address
  UEP2_DMA    = EP2_ADDR;                   // EP2 data transfer address
  UEP1_CTRL   = bUEP_AUTO_TOG               // EP1 Auto flip sync flag
              | UEP_T_RES_NAK;              // EP1 IN transaction returns NAK
  UEP2_CTRL   = bUEP_AUTO_TOG               // EP2 Auto flip sync flag
              | UEP_R_RES_ACK;              // EP2 OUT transaction returns ACK
  UEP4_1_MOD  = bUEP1_TX_EN;                // EP1 TX enable
  UEP2_3_MOD  = bUEP2_RX_EN;                // EP2 RX enable
}

// Reset HID parameters
void HID_reset(void) {
  UEP1_CTRL = bUEP_AUTO_TOG | UEP_T_RES_NAK;
  UEP2_CTRL = bUEP_AUTO_TOG | UEP_R_RES_ACK;
  HID_EP1_writeBusyFlag = 0;
  HID_EP1_hostAway = 0;
  HID_EP2_readyFlag = 0;
}

// Endpoint 1 IN handler (HID report transfer to host)
void HID_EP1_IN(void) {
  UEP1_T_LEN = 0;                                           // no data to send anymore
  UEP1_CTRL = UEP1_CTRL & ~MASK_UEP_T_RES | UEP_T_RES_NAK;  // default NAK
  HID_EP1_writeBusyFlag = 0;                                // clear busy flag
  HID_EP1_hostAway = 0;                                     // the host reads again
}

// HID class requests on the control endpoint. SET_IDLE and SET_PROTOCOL have no data
// stage: accepted and ignored (upstream refused them). The rest is refused; the keyboard
// declares no output report, so the host has no SET_REPORT to send.
uint8_t HID_control(void) {
  if((USB_setupBuf->bRequestType & USB_REQ_TYP_MASK) == USB_REQ_TYP_CLASS
     && (SetupReq == HID_SET_IDLE || SetupReq == HID_SET_PROTOCOL)) return 0;
  return 0xFF;
}

// Endpoint 2 OUT handler: a message on the vendor config interface (Mythic Keys).
// The endpoint then answers NAK, so the host holds the next message (and retries) until
// the main loop has read this one from EP2_buffer and called HID_EP2_next().
void HID_EP2_OUT(void) {
  if(U_TOG_OK && USB_RX_LEN) {
    HID_EP2_len = USB_RX_LEN;
    HID_EP2_readyFlag = 1;
    UEP2_CTRL = UEP2_CTRL & ~MASK_UEP_R_RES | UEP_R_RES_NAK;
  }
}

// Length of the waiting config message in EP2_buffer, 0 when none
uint8_t HID_EP2_waiting(void) {
  return HID_EP2_readyFlag ? HID_EP2_len : 0;
}

// The waiting message is read: accept the next one
void HID_EP2_next(void) {
  HID_EP2_readyFlag = 0;
  UEP2_CTRL = UEP2_CTRL & ~MASK_UEP_R_RES | UEP_R_RES_ACK;
}
