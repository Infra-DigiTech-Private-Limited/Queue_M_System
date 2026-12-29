/*
  MTT QMS CALLING UNIT - ATmega8A @ 8 MHz  (plain AVR C, no Arduino core)
  Infra DigiTech Pvt. Ltd., Bengaluru

  Drop-in replacement for the STM32 "caller" board: same keys, same LCD
  screens, same serial frames. Works with the existing ESP8266 firmware
  (wifi-keypad-transmitter-temp / -parallel) without changes - only set
  NEXT_X in the ESP to the calling-unit number.

  LED / TV (one ATmega firmware for both) - detected automatically from
  the status frame the ESP sends, no setting needed:
    LED ESP (HTTP, wifi-keypad-transmitter-temp/-parallel)
        (PCppp prev  )  printer letter C/D after 'P' -> 3-digit tokens,
                                                        shows PC/PD
    TV ESP  (MQTT, wifi-keypad-transmitter-temp (Atmega8))
        (Pppp prev  )   digits right after 'P'      -> 4-digit tokens,
                                                        C/D link letter at the
                                                        bottom-right; data stays
                                                        on screen on DISC
                                                        (same as old MTT)
  (TYPE3) / (TYPE4) frames are also accepted to force the type. The TV ESP
  (ESP_TV_CU3) sends (TYPE4) before every CONT/DISC so a TV unit shows C/D
  from the first moment. Without it the unit starts like the STM32 / LED:
  "PD" first, then "PC" when the server reports the printer.

  When not connected the LCD shows " Infra DigiTech " / "   Bengaluru    ".

  LCD  : RS=PD6 EN=PD5 D4..D7=PB0..PB3 (RW to GND)
  Keys : rows PC0..PC3 (out), cols PD4,PD3,PD2 (in, pull-up)
  UART : 2400 8N1 to ESP8266
  AUX  : PD7 5 ms HIGH pulse at power-up

  Clock / fuses - SAME AS OLD MTT FIRMWARE (TL866 settings):
    1 MHz internal RC, Low fuse 0x61, High fuse 0x59 (RSTDISBL set, PC6 = I/O)
    Lock 0xFF.  ->  build with F_CPU=1000000UL  (default)
    (8 MHz crystal option: F_CPU=8000000UL, Low 0xBF / High 0xD9)

  Build:
    avr-gcc -mmcu=atmega8 -DF_CPU=1000000UL -Os -flto -o mtt_cu3.elf mtt_cu3.c
    avr-objcopy -O ihex -R .eeprom mtt_cu3.elf mtt_cu3.hex
*/

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#ifdef __AVR__
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#else
#include "host_hw.h"
#endif

#define BAUD            2400UL
#define MAX_DIGITS      3


#define DEBOUNCE_MS     30UL

#define RX_BUF_LEN      16
#define RING_LEN        64

/* ======================= hardware layer (AVR) ========================== */
#ifdef __AVR__

static volatile uint32_t ms_ticks;
static volatile uint8_t  ring[RING_LEN];
static volatile uint8_t  ring_head, ring_tail;

ISR(TIMER2_COMP_vect) { ms_ticks++; }

ISR(USART_RXC_vect) {
  uint8_t c = UDR;
  uint8_t n = (uint8_t)((ring_head + 1) & (RING_LEN - 1));
  if (n != ring_tail) { ring[ring_head] = c; ring_head = n; }
}

static uint32_t millis(void) {
  uint32_t m;
  uint8_t s = SREG; cli(); m = ms_ticks; SREG = s;
  return m;
}


static bool uart_available(void) { return ring_head != ring_tail; }

static uint8_t uart_read(void) {
  uint8_t c = ring[ring_tail];
  ring_tail = (uint8_t)((ring_tail + 1) & (RING_LEN - 1));
  return c;
}

static void uart_write(char c) {
  while (!(UCSRA & (1 << UDRE))) ;
  UDR = (uint8_t)c;
}

/* --- LCD (HD44780, 4-bit) --- */
#define LCD_RS_HI()  (PORTD |=  (1 << PD6))
#define LCD_RS_LO()  (PORTD &= ~(1 << PD6))
#define LCD_EN_HI()  (PORTD |=  (1 << PD5))
#define LCD_EN_LO()  (PORTD &= ~(1 << PD5))

static void lcd_nibble(uint8_t n) {
  PORTB = (uint8_t)((PORTB & 0xF0) | (n & 0x0F));
  LCD_EN_HI(); _delay_us(1);
  LCD_EN_LO(); _delay_us(50);
}

static void lcd_byte(uint8_t b, bool data) {
  if (data) LCD_RS_HI(); else LCD_RS_LO();
  lcd_nibble(b >> 4);
  lcd_nibble(b & 0x0F);
}

static void lcd_cmd(uint8_t c) {
  lcd_byte(c, false);
  if (c <= 0x03) _delay_ms(2);           /* clear / home are slow */
}

static void lcd_write(char c) { lcd_byte((uint8_t)c, true); }

static void lcd_begin(void) {
  _delay_ms(50);
  LCD_RS_LO(); LCD_EN_LO();
  lcd_nibble(0x03); _delay_ms(5);
  lcd_nibble(0x03); _delay_ms(5);
  lcd_nibble(0x03); _delay_us(150);
  lcd_nibble(0x02);
  lcd_cmd(0x28);    /* 4-bit, 2 lines, 5x8 */
  lcd_cmd(0x0C);    /* display on, cursor off */
  lcd_cmd(0x06);    /* entry mode */
  lcd_cmd(0x01);    /* clear */
}

static void lcd_clear(void) { lcd_cmd(0x01); }
static void lcd_set_cursor(uint8_t col, uint8_t row) {
  lcd_cmd((uint8_t)(0x80 | (row ? 0x40 : 0x00) | col));
}
static void lcd_print_P(const char *s) {
  char c;
  while ((c = (char)pgm_read_byte(s++)) != 0) lcd_write(c);
}

/* --- keypad --- */
static const uint8_t col_bits[3] = { PD4, PD3, PD2 };

static char scan_keypad_raw(void) {
  static const char keymap[4][3] = {
    {'1','2','3'}, {'4','5','6'}, {'7','8','9'}, {'*','0','#'}
  };
  char found = 0;
  for (uint8_t r = 0; r < 4 && !found; r++) {
    PORTC &= (uint8_t)~(1 << r);
    _delay_us(10);
    uint8_t pins = PIND;
    for (uint8_t c = 0; c < 3; c++) {
      if (!(pins & (1 << col_bits[c]))) { found = keymap[r][c]; break; }
    }
    PORTC |= (uint8_t)(1 << r);
  }
  return found;
}

static void hw_init(void) {
  /* LCD data PB0..PB3 + spare PB4, PB5 as outputs */
  DDRB  |= 0x3F;
  PORTB &= (uint8_t)~0x3F;

  /* LCD RS, EN, AUX outputs */
  DDRD  |= (1 << PD5) | (1 << PD6) | (1 << PD7);

  /* keypad rows PC0..PC3 outputs HIGH */
  DDRC  |= 0x0F;
  PORTC |= 0x0F;
  PORTC |= (1 << PC6);      /* reset disabled by fuse -> PC6 pull-up, as old MTT */

  /* keypad columns PD2..PD4 inputs with pull-up */
  DDRD  &= (uint8_t)~((1 << PD2) | (1 << PD3) | (1 << PD4));
  PORTD |= (1 << PD2) | (1 << PD3) | (1 << PD4);

  /* AUX 5 ms pulse */
  PORTD |= (1 << PD7);
  _delay_ms(5);
  PORTD &= (uint8_t)~(1 << PD7);

  /* Timer2 CTC 1 ms: timer clock 125 kHz, OCR2 = 124 */
#if F_CPU == 1000000UL
  TCCR2 = (1 << WGM21) | (1 << CS21);              /* 1 MHz / 8  */
#elif F_CPU == 8000000UL
  TCCR2 = (1 << WGM21) | (1 << CS22);              /* 8 MHz / 64 */
#else
#error "F_CPU must be 1000000UL or 8000000UL"
#endif
  OCR2  = 124;
  TIMSK |= (1 << OCIE2);

  /* UART 2400 8N1, RX interrupt */
  uint16_t ubrr = (uint16_t)((F_CPU / (16UL * BAUD)) - 1);
  UBRRH = (uint8_t)(ubrr >> 8);
  UBRRL = (uint8_t)ubrr;
  UCSRB = (1 << RXEN) | (1 << TXEN) | (1 << RXCIE);
  UCSRC = (1 << URSEL) | (1 << UCSZ1) | (1 << UCSZ0);

  sei();
}
#endif /* __AVR__ */

/* ============================ application ==============================
   Behaviour copied from the STM32 "caller" sketch (caller.ino) so this
   board works with the existing ESP8266 firmware unchanged.
   ======================================================================= */
#define PRESS_LOCK_MS    5000UL   /* STM: (millis()-previousPressTime)>5000 */
#define LCD_REFRESH_MS   10000UL  /* re-sync LCD (no clear) every 10 s       */
#define TOKENS_END_MS    2000UL   /* STM: delay(2000)                        */
#define SPLASH_MS        2000UL   /* power-on "Infra DigiTech / Pvt. Ltd."  */

static uint8_t  current_state = 0;          /* 1 = CONT, 0 = DISC          */
static uint16_t pending = 0;                /* STM: pending  (starts "0")  */
static char     previous[RX_BUF_LEN + 1] = "N/A";
static char     token[5] = "";              /* typed token (3 or 4 digits) */
static uint8_t  max_digits = 3;             /* 3 = LED (default), 4 = TV   */
static uint8_t  token_len = 0;
static bool     printer_flag = false;
static bool     has_printer  = true;        /* LED default: show PD until server says C */
static bool     tv_mode      = false;       /* set by first TV status frame  */

static uint32_t previous_press_time = 0;
static uint32_t lcd_time = 0;

static char    rx_buf[RX_BUF_LEN + 1];
static uint8_t rx_len = 0;
static bool    in_frame = false;


/* Screen drawing without flicker:
   The two LCD lines are built in RAM and only written to the LCD when they
   change. The LCD is never cleared for a normal update, so the status frames
   the ESP sends every 2 s (blue ESP-01 LED) no longer make the display shake.
   Every LCD_REFRESH_MS the LCD is re-synchronised WITHOUT clearing and both
   lines are rewritten (recovers from electrical noise, invisible on screen). */
static char lcd_shadow[2][17];
static bool splash_active = false;   /* no redraws while power-on splash shows */

static void lcd_invalidate(void) { memset(lcd_shadow, 0, sizeof lcd_shadow); }

static void lcd_resync(void) {
  LCD_RS_LO(); LCD_EN_LO();
  lcd_nibble(0x03); _delay_ms(5);
  lcd_nibble(0x03); _delay_us(150);
  lcd_nibble(0x03); _delay_us(150);
  lcd_nibble(0x02);
  lcd_cmd(0x28);    /* 4-bit, 2 lines */
  lcd_cmd(0x0C);    /* display on, cursor off - no clear */
  lcd_cmd(0x06);
}

static void line_put(char *line, uint8_t col, const char *s) {
  while (*s && col < 16) line[col++] = *s++;
}

static void show_lcd(void) {
  if (splash_active) return;          /* keep "Pvt. Ltd." visible at power-on */
  char l[2][17];
  memset(l[0], ' ', 16); l[0][16] = 0;
  memset(l[1], ' ', 16); l[1][16] = 0;

  /* TV (old MTT behaviour): once data has arrived, keep the data screen and
     show the link letter C/D at the bottom-right. LED: as STM (PC/PD).    */
  if (current_state == 1 || tv_mode) {
    char pend[6];
    line_put(l[0], 0, "Token:");
    line_put(l[0], 6, previous);
    line_put(l[1], 0, "Pen:");
    utoa(pending, pend, 10);
    line_put(l[1], 4, pend);
    line_put(l[1], 9, token);
    if (has_printer)  line_put(l[1], 14, printer_flag ? "PC" : "PD");
    else              line_put(l[1], 15, current_state ? "C" : "D");
  } else {
    line_put(l[0], 0, " Infra DigiTech ");
    line_put(l[1], 0, "   Bengaluru    ");
  }

  for (uint8_t r = 0; r < 2; r++) {
    if (memcmp(l[r], lcd_shadow[r], 16) != 0) {
      lcd_set_cursor(0, r);
      for (uint8_t c = 0; c < 16; c++) lcd_write(l[r][c]);
      memcpy(lcd_shadow[r], l[r], 17);
    }
  }
}

/* STM Serial.println("(...)") */
static void send_frame(const char *p) {
  uart_write('(');
  while (*p) uart_write(*p++);
  uart_write(')');
  uart_write('\r');
  uart_write('\n');
}

/* STM processMessage() */
static void process_message(void) {
  rx_buf[rx_len] = 0;

  /* message.trim() */
  char *m = rx_buf;
  while (*m == ' ' || *m == '\r' || *m == '\n' || *m == '\t') m++;
  uint8_t n = (uint8_t)strlen(m);
  while (n > 0 && (m[n-1] == ' ' || m[n-1] == '\r' || m[n-1] == '\n' || m[n-1] == '\t')) m[--n] = 0;

  if (strcmp(m, "CONT") == 0) {
    current_state = 1;
    show_lcd();
  } else if (strcmp(m, "DISC") == 0) {
    current_state = 0;
    show_lcd();
  } else if (strcmp(m, "TYPE3") == 0 || strcmp(m, "TYPE4") == 0) {
    uint8_t d = (uint8_t)(m[4] - '0');
    bool tv = (d == 4);
    if (d != max_digits || tv != tv_mode) {
      max_digits  = d;
      tv_mode     = tv;
      has_printer = !tv;              /* TV: C/D letter, LED: PC/PD */
      if (token_len > max_digits) { token_len = 0; token[0] = 0; }
      show_lcd();
    }
  } else if (m[0] == 'P') {
    uint8_t i = 1;
    uint8_t digits;
    if (n > 1 && (m[1] == 'C' || m[1] == 'D')) {
      /* LED: P<C/D><ppp> <previous> */
      has_printer  = true;
      tv_mode      = false;
      printer_flag = (m[1] == 'C');
      digits = 3;
      i = 2;
    } else {
      /* TV:  P<ppp> <previous> */
      has_printer = false;
      tv_mode     = true;
      digits = 4;
    }
    if (digits != max_digits) {
      max_digits = digits;
      if (token_len > max_digits) { token_len = 0; token[0] = 0; }
    }

    /* pending: number up to the space ("-1" or "0-1" -> 0) */
    char p[6];
    uint8_t k = 0;
    bool neg = false;
    while (i < n && m[i] != ' ' && k < 5) { if (m[i] == '-') neg = true; p[k++] = m[i++]; }
    p[k] = 0;
    int v = atoi(p);
    pending = (neg || v < 0) ? 0 : (uint16_t)v;

    /* previous: rest after the space */
    if (i < n) i++;
    strcpy(previous, m + i);
    show_lcd();
  }
}

static void poll_serial(void) {
  while (uart_available()) {
    char c = (char)uart_read();
    if (c == '(') { in_frame = true; }
    else if (c == ')') { in_frame = false; process_message(); rx_len = 0; }
    else if (in_frame) {
      if (rx_len < RX_BUF_LEN) rx_buf[rx_len++] = c;
    }
  }
}

static void wait_with_serial(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) poll_serial();
}

static char get_key(void) {
  static char last_raw = 0, stable = 0;
  static uint32_t changed_at = 0;
  char raw = scan_keypad_raw();
  if (raw != last_raw) { last_raw = raw; changed_at = millis(); }
  if ((millis() - changed_at) >= DEBOUNCE_MS && raw != stable) { stable = raw; return stable; }
  return 0;
}

/* STM processKeypad() */
static void process_keypad(void) {
  char k = get_key();
  if (!k) return;
  if ((millis() - previous_press_time) <= PRESS_LOCK_MS) return;

  if (k == '*') {
    if (pending != 0) {
      send_frame("****");                       /* next call */
      previous_press_time = millis();
    } else {
      lcd_clear();
      lcd_set_cursor(3, 0);
      lcd_print_P(PSTR("Tokens End"));
      wait_with_serial(TOKENS_END_MS);
      lcd_invalidate();
      show_lcd();
    }
  } else if (k == '#') {
    if (token_len) {
      send_frame(token);                        /* random call */
      token_len = 0; token[0] = 0;
      previous_press_time = millis();
    } else {
      send_frame("####");                       /* repeat call */
      previous_press_time = millis();
    }
  } else {
    if (token_len >= max_digits) { token_len = 0; }
    token[token_len++] = k;
    token[token_len] = 0;
    show_lcd();
  }
}

static void app_setup(void) {
  hw_init();
  lcd_begin();
  lcd_clear();
  lcd_set_cursor(0, 0); lcd_print_P(PSTR(" Infra DigiTech "));
  lcd_set_cursor(0, 1); lcd_print_P(PSTR("   Pvt. Ltd.    "));
  splash_active = true;               /* ESP frames are still read meanwhile */
  wait_with_serial(SPLASH_MS);
  splash_active = false;
  lcd_invalidate();
  show_lcd();
}

/* STM loop() */
static void app_loop(void) {
  poll_serial();
  if ((millis() - lcd_time) > LCD_REFRESH_MS) {
    lcd_time = millis();
    lcd_resync();
    lcd_invalidate();
    show_lcd();
  }
  process_keypad();
}

#ifdef __AVR__
int main(void) {
  app_setup();
  for (;;) app_loop();
}
#endif
