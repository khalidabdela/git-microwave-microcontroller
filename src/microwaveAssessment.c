/*
 * microwaveAssessment.c
 * Author : Khalid Ali Abdela s4801947
 */
#define F_CPU 8000000UL

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <avr/interrupt.h>
#include <util/delay.h>

/* Internal Library Includes */
#include "serialio.h"
#include "terminalio.h"
#include "ledmatrix.h"
#include "pixels.h"

#include "spi.h"

// ENUMs / 'enumerations' basically give names to integer constants; by default values start at 0 and auto-increment.
// This lets you use readable labels (like MODE_QUICK, MODE_POPCORN) instead of magic numbers (0,1,2,...), though under the hood they are still integers
// Cooking mode enumeration.
typedef enum
{
	MODE_QUICK,
	MODE_POPCORN,
	MODE_BEVERAGE,
	MODE_DEFROST
} Mode;

// Power level enumeration.
typedef enum
{
	POWER_10,
	POWER_50,
	POWER_100
} PowerLevel;

// GLOBAL FLAGS - these can be accessed from anywhere in the file, making them useful for storing global state information:
// These global variables are here to help you track the state of your microwave, feel free to add more as you see fit.
Mode mode;				// Quick, Popcorn, Beverage or Defrost mode.
uint8_t time_remaining; // Integer value between 0 and 9.
PowerLevel power_level; // 10% / 50% / 100%.
bool is_running;		// Tracks whether the microwave is counting down.
bool is_paused;
uint8_t one_hot_encoding;
uint8_t mode_seven_seg[4] = {103, 115, 124, 94};
uint8_t time_seven_seg[10] = {63, 6, 91, 79, 102, 109, 124, 7, 127, 103}; // Seven segment display - segment values for digits 0 to 9
uint8_t digit = 0;														  /* 0 = right, 1 = left */
uint8_t time_to_cook;													  // retrieve the right value to display for each SSD
uint8_t cooking_mode;
uint8_t mode_changed;
bool should_play_jingle;

// 1.3
// global SSD pattern display
volatile uint8_t left_SSD = 0;
volatile uint8_t right_SSD = 0;

// 1.4
/* The following macros can be used to check for buttons being pushed.
** STARTSTOP will be 1 if the port D pin 2 button is down, 0 otherwise.
*/
#define STARTSTOP ((PIND & (1 << 2)) >> 2)
#define RESET ((PIND & (1 << 3)) >> 3)

// globals (or static in ISR file)
volatile uint16_t ms_div = 0; // counts 0..999 ms
volatile uint8_t done = 0;

// 2.1
// ---- app state (touched by ISRs) ----
volatile uint16_t buzzer_ms_left = 0; // countdown in milliseconds
volatile uint16_t jingle_ms_left = 0; // countdown in milliseconds

#define T1_PRESCALE 8UL

// convert frequency to count (since hardware operates in count)
static inline uint16_t ocr_from_hz(uint32_t hz)
{
	if (hz < 1)
		hz = 1;								// avoid divide-by-zero / nonsense
	uint32_t tick_hz = F_CPU / T1_PRESCALE; // 8e6 / 8 = 1e6 ticks/sec
	// Rounded compute of: OCR1A = tick_hz / (2*hz) - 1
	uint32_t denom = 2UL * hz;					  // 2 * f_tone
	uint32_t ocr = (tick_hz + denom / 2) / denom; // rounded divide (≈ tick_hz/(2*hz))
	if (ocr == 0)
		ocr = 1;				  // guard (avoid 0 then minus 1 underflow)
	return (uint16_t)(ocr - 1UL); // off-by-one: counts include 0
}

// 2.2
bool p_key_pressed;

// 2.3
int prev_cook_time = 0;
int has_paused_already = 0;

// 2.1
static inline void buzzer_set_hz(uint16_t hz)
{
	OCR1A = ocr_from_hz(hz);
}

static inline void buzzer_on(void)
{
	DDRD |= (1 << PD4);		 // PD4 = OC1B output
	TCCR1A |= (1 << COM1B0); // toggle OC1B on compare match B
}

static inline void buzzer_off(void)
{
	TCCR1A &= ~(1 << COM1B0); // disconnect OC1B from timer (stop toggling)
	PORTD &= ~(1 << PD4);	  // drive low
}

void play_buzzer(int frequency)
{
	buzzer_ms_left = 250;
	buzzer_set_hz(frequency);
	buzzer_on();
}

void play_jingle(void)
{
	if (jingle_ms_left < 500)
	{
		play_buzzer(500);
		jingle_ms_left--;
	}
	else if (jingle_ms_left < 1500 && jingle_ms_left >= 500)
	{
		play_buzzer(1000);
		jingle_ms_left--;
	}
	else if (jingle_ms_left <= 2500 && jingle_ms_left >= 1500)
	{
		play_buzzer(2000);
		jingle_ms_left--;
	}
	else if (jingle_ms_left <= 0)
	{
		buzzer_off();
	}
}

// 2.2
void flash_led_4_on(void)
{
	PORTC |= (PORTC & (0xEF)) | (1 << PC4);
}

void flash_led_4_off(void)
{
	PORTC &= (PORTC & (0xEF)) | ~(1 << PC4);
}

// 2.3
void time_led_matrix(int x, int y, int time_left)
{
	pixel_coor *pixels = NULL;
	int arr_size;

	switch (time_left)
	{
	case 0:
		pixels = char_0_pixels;
		arr_size = char_0_pixels_len;
		break;
	case 1:
		pixels = char_1_pixels;
		arr_size = char_1_pixels_len;
		break;
	case 2:
		pixels = char_2_pixels;
		arr_size = char_2_pixels_len;
		break;
	case 3:
		pixels = char_3_pixels;
		arr_size = char_3_pixels_len;
		break;
	case 4:
		pixels = char_4_pixels;
		arr_size = char_4_pixels_len;
		break;
	case 5:
		pixels = char_5_pixels;
		arr_size = char_5_pixels_len;
		break;
	case 6:
		pixels = char_6_pixels;
		arr_size = char_6_pixels_len;
		break;
	case 7:
		pixels = char_7_pixels;
		arr_size = char_7_pixels_len;
		break;
	case 8:
		pixels = char_8_pixels;
		arr_size = char_8_pixels_len;
		break;
	case 9:
		pixels = char_9_pixels;
		arr_size = char_9_pixels_len;
		break;

	default:
		break;
	}

	if (pixels)
	{
		for (int i = 0; i < arr_size; i++)
		{
			// e.g. if passed in (10,6,0) to time_led_matrix, for the first vector {1, 0}
			// --> row = 10 + 1, col = 6 + 0 --> to get position of {11,6}
			int row = x + pixels[i].x;
			int col = y + pixels[i].y;
			uint8_t pixelAddr = (col << 4) | row; // pixel address format 0YYYXXXX --> shift columns by 4
			// example row = 11 = 0b1011
			//		   col =  6 = 0b110
			// (col << 4)  = 0b0110 0000
			// row         = 0b0000 1011
			spi_send_byte(0x01);	  // tell display only set one pixel
			spi_send_byte(pixelAddr); // specify which pixel (0YYYXXXX)
			spi_send_byte(0x8F);	  // specify colour intensity
		}
	}
}

void mode_led_matrix(int x, int y, int mode)
{
	pixel_coor *pixels = NULL;
	int arr_size;

	switch (mode)
	{
	case MODE_QUICK:
		pixels = q_letter_pixels;
		arr_size = q_letter_len;
		break;
	case MODE_POPCORN:
		pixels = p_letter_pixels;
		arr_size = p_letter_len;
		break;
	case MODE_BEVERAGE:
		pixels = b_letter_pixels;
		arr_size = b_letter_len;
		break;
	case MODE_DEFROST:
		pixels = d_letter_pixels;
		arr_size = d_letter_len;
		break;
	}

	if (pixels)
	{
		for (int i = 0; i < arr_size; i++)
		{
			int row = x + pixels[i].x;
			int col = y + pixels[i].y;
			uint8_t pixelAddr = (col << 4) | row;
			spi_send_byte(0x01);
			spi_send_byte(pixelAddr);
			spi_send_byte(0x8F);
		}
	}
}

void initialise_hardware(void)
{
	// This is where you should set up your hardware ports; define inputs and outputs; initalise and clear your displays, etc.
	// Depending on what part you're up to, implement hardware setup based on what you've learnt in labs.

	// 1.1 MODE SELECTION
	/* Set port A and B pins to be outputs, port C pins to be inputs */
	DDRA |= 0xFF;
	DDRB |= 0x0F;
	DDRC = 0; /* This is the default, could omit. */

	// 1.2
	DDRC |= (1 << PC7) | (1 << PC6) | (1 << PC5);

	// preserve lower 4 bits (for set by 1.1), set pin 7 of port B to high
	PORTC = (PORTC & (0x0F)) | (1 << PC7);

	// 1.3
	// set pin 0 of port D to be an output
	DDRD |= (1 << PD5);

	// 1.4
	DDRD &= ~((1 << PD2) | (1 << PD3)); // inputs
	PORTD |= ((1 << PD2) | (1 << PD3));

	// 2.2
	DDRC |= (1 << PC4);
}

int mode_selection(void)
{
	// 1.1 MODE SELECTION
	/* Read in a digit from lower half of port C pins */
	/* We read the whole byte and mask out upper bits and bits 2 and 3 */

	cooking_mode = PINC & 0x03; // reads only PC0 and PC1 since we are only using 2 switches instead of 4 --> 0x03 same as 0000 0011 in binary

	static uint8_t last_mode = 0xFF;

	// keep track of mode -> if changed, recognise that a reset of the state is needed
	mode_changed = (cooking_mode != last_mode);
	last_mode = cooking_mode;

	// logical shift based on mode --> if mode is 1 -> 0001, 2 -> 0010 etc
	one_hot_encoding = ((1 << cooking_mode) & 0x0F);

	/* Write out the value to port B */
	PORTB = (PORTB & ~0x0F) | one_hot_encoding;

	// 1.3
	// S1:0 S0:0 -> Quick Cook mode
	// S1:0 S0:1 -> Popcorn mode
	// S1:1 S0:0 -> Beverage mode
	// S1:1 S0:1 -> Defrost mode

	switch (cooking_mode)
	{
	case 0:
		mode = MODE_QUICK;
		time_to_cook = 5;
		break;
	case 1:
		mode = MODE_POPCORN;
		time_to_cook = 7;
		break;
	case 2:
		mode = MODE_BEVERAGE;
		time_to_cook = 3;
		break;
	case 3:
		mode = MODE_DEFROST;
		time_to_cook = 9;
		break;
	}

	if (!is_running && mode_changed)
	{
		time_remaining = time_to_cook;
		ms_div = 0;
		done = 0;
	}
	return 1;
}

void display_power_level(void)
{
	// 2.1
	play_buzzer(2000);

	// clear only PC7, PC6 and PC5
	PORTC &= ~((1 << PC7) | (1 << PC6) | (1 << PC5));

	switch (power_level)
	{
	case POWER_10:
		PORTC |= (1 << PC7);
		break;
	case POWER_50:
		PORTC |= (1 << PC7) | (1 << PC6);
		break;
	case POWER_100:
		PORTC |= (1 << PC7) | (1 << PC6) | (1 << PC5);
		break;
	}
}

void select_power_level(void)
{
	// 1.2 power level

	if (PINC & (1 << PINC2) || (p_key_pressed))
	{
		if (power_level < POWER_100)
		{
			power_level++;
		}
		else
		{
			power_level = POWER_10;
		}
		// button still pressed down
		while ((PINC & (1 << PINC2)))
		{
			// wait for release
		}
		if (p_key_pressed)
		{
			p_key_pressed = false;
		}
		display_power_level();
	}
}

/* Display mode and digit function for LED matrix and SSD. Arguments are the digit number (0 to 9)
 * and the digit to display it on (0 = right, 1 = left). The function
 * outputs the correct seven segment display value to port A and the
 * correct digit select value to port D, pin 0.
 */
void display_mode_and_time(int mode, int time_to_cook)
{

	// Left = mode letter
	left_SSD = mode_seven_seg[mode];

	// Right = the time
	right_SSD = time_seven_seg[time_remaining];

	// prevents flickering
	if (mode_changed || (prev_cook_time != time_to_cook))
	{
		spi_send_byte(0x0F); /* Clear screen */
		time_led_matrix(10, 6, time_to_cook);
		mode_led_matrix(2, 6, mode);
		prev_cook_time = time_to_cook;
	}
}

void handle_pause_or_reset(void)
{
	// 2.1
	jingle_ms_left = 0; // stop jingle if reset microwave
	play_buzzer(800);

	if ((is_paused && (time_remaining != time_to_cook)) || time_remaining == 0)
	{
		time_remaining = time_to_cook;
		ms_div = 0;
		done = 0;
		is_running = 0;
	}
	else
	{
		is_paused ^= 1;
	}

	// 2.3
	display_mode_and_time(mode, time_remaining);
}

void handle_resume_or_add_time()
{
	// 2.1
	jingle_ms_left = 0; // stop jingle if time is added
	play_buzzer(1000);

	// prevents being locked in paused state if countdown finishes and STARTSTOP button is pressed
	if (is_paused)
	{
		is_paused = 0;
		is_running = 1;
	}
	else
	{
		if (done)
		{

			if (time_remaining < 9)
				time_remaining++;
			is_running = 1;
			return;
		}

		/* Toggle whether the stopwatch is running or not */
		if (!is_running && !done)
		{
			// fresh start or resume
			if (!is_paused)
			{								   // fresh start
				time_remaining = time_to_cook; // load preset ONCE
				ms_div = 0;					   // start a clean second
			}
			is_running = 1;
			is_paused = 0;
		}
		else
		{
			if (time_remaining < 9)
				time_remaining++;
		}
	}
}

/* Interrupt handler for event on pin D2 (external interrupt 0).
** If the stopwatch is not running, then start it.
** If the stopwatch is running, increment time_remaining.
*/
ISR(INT0_vect)
{
	// 2.1
	handle_resume_or_add_time();
}

/* Interrupt handler for event on pin D3 (external interrupt 1).
** If running, pause the timer.
** If paused, reset the time.
*/
ISR(INT1_vect)
{
	// 2.1
	handle_pause_or_reset();
}

/* This interrupt handler will get called every 10ms.
** Do three things - update time_remaining for SSD, update time remaining for buzzer and
** output to both (alternating) seven segment displays digit.
** Display mode on the left SSD;
** Seconds on the right SSD.
*/
ISR(TIMER0_COMPA_vect)
{

	// 2.1
	if (buzzer_ms_left)
	{
		if (buzzer_ms_left == 150)
		{
			flash_led_4_off();
		}
		if (--buzzer_ms_left == 0)
		{
			buzzer_off();
		}
	}

	if (done)
	{
		play_jingle();
	}

	// alternates between left and right SSD
	digit = 1 - digit;

	/*
	** If programming is running, not paused and time_remaining is not 0, continue decrementing time_remaining and update ** the port.
	** If time remaining is 0 -> exit paused or running state, set done flag and should_play_jingle flag.
	*/

	if (is_running && !is_paused)
	{
		if (++ms_div >= 1000)
		{ // 1000 * 1ms = 1 second
			ms_div = 0;
			if (time_remaining > 0)
			{
				time_remaining--;
				if (time_remaining == 0)
				{
					is_running = 0;
					is_paused = 0;
					done = 1;
					should_play_jingle = true;
					jingle_ms_left = 2500;
				}
			}
		}
	}

	if (digit)
	{
		PORTA = left_SSD;
	}
	else
	{
		if (!digit)
		{
			PORTA = time_seven_seg[time_remaining];
		}
	}
	PORTD = (PORTD & ~(1 << PD5)) | ((digit ? 1 : 0) << PD5);
}

// Main microwave control logic.
// Handles state transitions, user input processing, and display updates.
void run_microwave()
{
	// Feel free to edit this as much as you see fit.

	if (!is_running && !is_paused)
	{
		// IDLE STATE - microwave ready for mode selection and configuration.
		display_mode_and_time(mode, time_remaining);

		if (done && should_play_jingle)
		{
			display_mode_and_time(mode, time_remaining);
			should_play_jingle = false;
		}

		// 1.1
		mode_selection();

		// 2.2
		// still need to fix logic for when key is held down (for 'r' and 's')
		// still need to fix 2.2 --> cancel buzzer sound if new input is passed in

		if (serial_input_available())
		{
			int input = getchar();

			if (input == 'p')
			{
				// idle --> cli() and sei() still??
				if (jingle_ms_left != 0)
				{
					jingle_ms_left = 0;
				}
				flash_led_4_on();
				p_key_pressed = true;
			}
			else if (input == 's')
			{
				flash_led_4_on();
				cli();
				handle_resume_or_add_time();
				sei();
			}
			else if (input == 'r')
			{
				flash_led_4_on();
				cli();
				handle_pause_or_reset();
				sei();
			}
		}

		// 1.2 - selecting power level
		select_power_level();

		// 2.3
		if (time_remaining != prev_cook_time)
		{
			spi_send_byte(0x0F); /* Clear screen */
			time_led_matrix(10, 6, time_remaining);
			mode_led_matrix(2, 6, mode);
			prev_cook_time = time_remaining;
		}
	}
	else if (is_running)
	{
		if (serial_input_available())
		{
			int input = getchar();
			if (input == 's')
			{
				flash_led_4_on();
				cli();
				handle_resume_or_add_time();
				sei();
			}
			else if (input == 'r')
			{
				flash_led_4_on();
				cli();
				handle_pause_or_reset();
				sei();
			}
		}
		// 2.3 - LED matrix
		display_mode_and_time(mode, time_remaining);
	}
	else if (is_paused)
	{
		// PAUSED STATE - timer stopped, awaiting resume or reset.
		if (serial_input_available())
		{
			int input = getchar();
			if (input == 's')
			{
				flash_led_4_on();
				cli();
				handle_resume_or_add_time();
				sei();
			}
			else if (input == 'r')
			{
				flash_led_4_on();
				cli();
				handle_pause_or_reset();
				sei();
			}
		}

		// makes reset/pause matrix to work properly
		// ++ stops jingle if pressing B0 in the middle of it
		if (has_paused_already)
		{
			display_mode_and_time(mode, time_remaining);
			has_paused_already = 0;
		}
		has_paused_already++;
	}
}

int main(void)
{
	// Method call to where you can ready all your one-time hardware related settings.
	initialise_hardware();

	// Initialises Microwave State to Quick Cook Mode, 5 seconds remaining, 10% Power, not running nor paused.
	mode = MODE_QUICK;
	time_remaining = 5;
	power_level = POWER_10;
	is_running = false;
	is_paused = false;

	// Main execution loop - runs continuously.
	// Handles all microwave operations through state machine.

	// 2.3
	spi_setup_master(64);
	spi_send_byte(0x0F); /* Clear screen */
	// starting position on led matrix --> (10, 6)

	init_serial_stdio(19200, 1);

	// 2.1 Buzzer - TIMER1
	OCR1A = 999;
	OCR1B = 0;
	TCCR1A = 0;
	TCCR1B = (1 << WGM12) | (1 << CS11);
	TIFR1 = (1 << OCF1A);

	// 1.4 TIMER0
	OCR0A = 124;
	TCCR0A = (1 << WGM01);				/* CTC mode */
	TCCR0B = (1 << CS01) | (1 << CS00); // Divide clock by 8

	/* Enable interrupt on timer on output compare match
	 */
	TIMSK0 = (1 << OCIE0A);

	/* Ensure interrupt flag is cleared */
	TIFR0 = (1 << OCF0A);

	/* Set up interrupt to occur on falling edge of pin D2 (start/increment) and pind D3 (pause/reset) */
	EICRA = (1 << ISC01) | (1 << ISC11);
	EIMSK = (1 << INT0) | (1 << INT1);	// enables both external interrupt lines INT0 and INT1.
	EIFR = (1 << INTF0) | (1 << INTF1); // clears any previously set external interrupt flags before enabling them, just like TIFR1 earlier.

	/* Turn on global interrupts */
	sei();

	// 2.2 - print student number on serial monitor
	printf("48019479\n");

	while (true)
	{
		run_microwave();
	}
}
