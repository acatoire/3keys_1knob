// ===================================================================================
// Hardware check: pure logic (see check_logic.h)
// ===================================================================================

#include "check_logic.h"

void CHK_clear(CHK_profile* p) {
  uint8_t i;
  for(i = 0; i < CHK_CONTROLS; i++) {
    p->pin[i] = CHK_NONE;
    p->bounce[i] = 0;
  }
  for(i = 0; i < CHK_LEDS; i++) p->ledKey[i] = CHK_NONE;
  p->knobA = p->knobB = CHK_NONE;
  p->knobFalls = p->knobHalf = p->knobCcw = 0;
  p->redFirst = CHK_NONE;
  p->lowP1 = p->lowP3 = p->otherP1 = p->otherP3 = 0;
  for(i = 0; i < 4; i++) p->chipId[i] = 0;
}

// -----------------------------------------------------------------------------------
// Typing
// -----------------------------------------------------------------------------------
void CHK_puts(const char* s) {
  while(*s) CHK_putc(*s++);
}

void CHK_putNumber(uint8_t n) {
  if(n >= 100) CHK_putc('0' + n / 100);
  if(n >= 10) CHK_putc('0' + (n / 10) % 10);
  CHK_putc('0' + n % 10);
}

void CHK_putHex(uint8_t b) {
  CHK_putc("0123456789ABCDEF"[b >> 4]);
  CHK_putc("0123456789ABCDEF"[b & 15]);
}

void CHK_putPin(uint8_t pin) {
  if(pin == CHK_NONE) {
    CHK_puts("none");
    return;
  }
  CHK_putc('P');
  CHK_putc('0' + (pin >> 4));
  CHK_putc('.');
  CHK_putc('0' + (pin & 15));
}

// -----------------------------------------------------------------------------------
// AZERTY: a, q, z, w and m sit elsewhere, digits need Shift. The US character whose key
// is where the AZERTY one is.
// -----------------------------------------------------------------------------------
char CHK_azerty(char c) {
  char lower = (c >= 'A' && c <= 'Z') ? c + 32 : c;
  uint8_t upper = c != lower;
  char k;
  switch(lower) {
    case 'a': k = 'q'; break;
    case 'q': k = 'a'; break;
    case 'z': k = 'w'; break;
    case 'w': k = 'z'; break;
    case 'm': return upper ? ':' : ';';       // the key right of L; Shift for M
    case '1': return '!';                     // digits: Shift + the top row
    case '2': return '@';
    case '3': return '#';
    case '4': return '$';
    case '5': return '%';
    case '6': return '^';
    case '7': return '&';
    case '8': return '*';
    case '9': return '(';
    case '0': return ')';
    default:  k = lower;
  }
  return (upper && k >= 'a' && k <= 'z') ? k - 32 : k;
}

// -----------------------------------------------------------------------------------
// Knob
// -----------------------------------------------------------------------------------
void CHK_knobCount(const uint8_t* states, uint8_t n, uint8_t aIsY, uint8_t* plus, uint8_t* minus) {
  uint8_t i, a, lastA, b;
  uint8_t aBit = aIsY ? 2 : 1, bBit = aIsY ? 1 : 2;
  *plus = *minus = 0;
  if(n == 0) return;
  lastA = (states[0] & aBit) != 0;
  for(i = 1; i < n; i++) {
    a = (states[i] & aBit) != 0;
    b = (states[i] & bBit) != 0;
    if(lastA && !a) {                         // A falls: Mythic Keys reads B
      if(b) (*plus)++;
      else (*minus)++;
    }
    lastA = a;
  }
}

uint8_t CHK_knobPick(const uint8_t* states, uint8_t n) {
  uint8_t plus, minus, y;
  for(y = 0; y < 2; y++) {
    CHK_knobCount(states, n, y, &plus, &minus);
    if(plus && !minus) return y;
  }
  return CHK_NONE;
}
