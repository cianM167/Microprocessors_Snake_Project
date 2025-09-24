#include <stm32f031x6.h>
#include <stdio.h>
#include "display.h"
#include <time.h>
#include "serial.h"
#include "sound.h"
#include "melodies.h"
#include "musical_notes.h"

#define SIZE 200

void initClock(void);
void initSysTick(void);
void SysTick_Handler(void);
void delay(volatile uint32_t dly);
void setupIO();
int isInside(uint16_t x1, uint16_t y1, uint16_t w, uint16_t h, uint16_t px, uint16_t py);
void enablePullUp(GPIO_TypeDef *Port, uint32_t BitNumber);
void pinMode(GPIO_TypeDef *Port, uint32_t BitNumber, uint32_t Mode);
void fruitGenerate(int prevX,int prevY,int x, int y,int length,int * tailx,int *taily);
void displayMenu();
void playStartMusic();
void playEatAppleMusic();
void ledOn();
void ledOff();

volatile uint32_t milliseconds;

const uint16_t snake_head[]=
{
	9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,65535,65535,65535,9293,9293,65535,65535,65535,9293,9293,65535,0,65535,9293,9293,65535,0,65535,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,0,9293,9293,0,9293,9293,9293,0,9293,9293,9293,9293,9293,9293,9293,9293,0,0,0,9293,9293,9293,9293,9293,9293,0,0,
};

const uint16_t snake_right[]=
{
	9293,9293,9293,9293,9293,9293,9293,9293,0,0,9293,65535,65535,9293,9293,9293,9293,9293,9293,0,9293,65535,0,9293,9293,9293,9293,9293,9293,9293,9293,65535,65535,9293,9293,9293,9293,0,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,9293,65535,65535,9293,9293,9293,9293,0,9293,9293,9293,65535,0,9293,9293,9293,9293,9293,9293,9293,9293,65535,65535,9293,9293,9293,9293,9293,9293,0,9293,9293,9293,9293,9293,9293,9293,9293,0,0,
};

const uint16_t apple[]={
	0,0,0,0,0,9293,9293,0,0,0,0,0,0,0,9293,9293,0,0,0,0,0,0,0,7936,7936,7936,7936,0,0,0,0,0,7936,7936,7936,7936,7936,7936,0,0,0,7936,7936,7936,7936,7936,65535,7936,7936,0,0,7936,7936,7936,7936,7936,7936,7936,7936,0,0,7936,7936,7936,7936,7936,7936,7936,7936,0,0,4096,7936,7936,7936,7936,7936,7936,7936,0,0,0,4096,7936,7936,7936,7936,7936,0,0,0,0,0,4096,4096,7936,7936,0,0,0,
};

// declare global variables for music
uint32_t start_melody[] = {E4, D4, C4, B3, A3, G3, F3, E3};
uint32_t eat_apple_melody[] = {C4, E4, G4, C4};

uint32_t prbs(void);
uint32_t random(uint32_t lower, uint32_t upper)
{
    return (prbs()%(upper-lower))+lower;
}


uint32_t shift_register=1234;
uint32_t prbs()
{
	// This is an unverified 31 bit PRBS generator
	// It should be maximum length but this has not been verified 
	unsigned long new_bit=0;
	static int busy=0; // need to prevent re-entrancy here
	if (!busy)
	{
		busy=1;
		new_bit= ((shift_register & (1<<27))>>27) ^ ((shift_register & (1<<30))>>30);
		new_bit= ~new_bit;
		new_bit = new_bit & 1;
		shift_register=shift_register << 1;
		shift_register=shift_register | (new_bit);
		busy=0;
	}
	return shift_register & 0x7fffffff; // return 31 LSB's 
}

uint32_t fruitX = 0;
uint32_t fruitY = 0;

void displayMenu() 
{
	// serial communication menu variable
	char menu_options[][20] = 
	{
	"Start Game (S)",
	"Settings",
	"Exit (E)"
	};

  eputs("\n\n** Snake Game v1.0 **\n");
  for (int i = 0; i < sizeof(menu_options) / sizeof(menu_options[0]); i++) 
  {
    eputs(menu_options[i]);
    eputs("\n");
  }
}

void playStartMusic() 
{
  for (int i = 0; i < sizeof(start_melody) / sizeof(start_melody[0]); i++) 
  {
    playNote(start_melody[i]);
    // Add a small delay between notes (adjust based on desired speed)
    delay(250);
  }
}

void playEatAppleMusic() {
  for (int i = 0; i < sizeof(eat_apple_melody) / sizeof(eat_apple_melody[0]); i++) {
    playNote(eat_apple_melody[i]);
    delay(125);
  }
}

int main()
{
	//int width = 11, height = 14;
	int hinverted = 0;
	int vinverted = 0;
	int hmoved = 0;
	int vmoved = 0;
	int velocityx = 0, velocityY = 0;
	int length = 0;
	int taily[SIZE] = {0}, tailx[SIZE] = {0};
	int ok,ok2=0,ok3;
	int prevX, prevY;
	volatile uint32_t score = 0;
	uint16_t x = 50;
	uint16_t y = 50;
	prevX = 0;
	prevY = 0;
	fruitX = random(1,11)*10;
	fruitY = random(1,14)*10;

	char key;
	
	initClock();
	initSysTick();
	setupIO();

	initSound();  // Initialize the sound module to make a music when the game starts

	initSerial();

	display_begin();

	

	while(1) 
	{
		
		//displayMenu();
		key = egetchar();
		if (key == 'S' || key == 's') 
		{
			// Start game logic (send signal to breadboard)
			eputs("\nStarting Game...\n");
			// Implement game logic here
			break;
		} 
		else 
		{
			eputs("\nInvalid option. Please select from the menu.\n");
		}
	}

	printTextX2("Welcome!", 20, 20, RGBToWord(0, 100, 255), 0);
	printText("To begin",38,50, RGBToWord(255, 255, 255), 0);
	printText("press any button",10, 60, RGBToWord(255, 255, 255), 0);
	printTextX2("SNAKE", 35, 80, RGBToWord(255, 0, 255), 0);

	// Call playStartMusic when the game starts (e.g., after displaying the main menu)
  	playStartMusic();
	playNote(0);


	// Wait for start button press to remove the "Welcome" text
	while(1)
	{
		if (((GPIOB->IDR & (1 << 4)) == 0) || ((GPIOB->IDR & (1 << 5)) == 0) || ((GPIOA->IDR & (1 << 11)) == 0) || ((GPIOA->IDR & (1 << 8)) == 0))
		{
			// Button pressed, clear the screen and break out of the loop
			fillRectangle(0, 0, 128, 160, 0); // Clear screen
			ok=0;

			break;
		}
	}

	

	//fruit placed
	fruitGenerate( prevX, prevY, x,  y, length, tailx, taily);

	while(1)
	{
		
		for (int k = 0; k < 12; k++)
		{
			prbs();//to help make it more random
			if ((GPIOB->IDR & (1 << 4))==0) // right pressed
			{                   
				velocityx = 10; 
				velocityY = 0; 
				hinverted=0;
				
				ok=1;
				ok2=1;
				            
			}
			if ((GPIOB->IDR & (1 << 5))==0) // left pressed
			{           
				velocityx = -10;    
				velocityY = 0;  
				hinverted=1;

				ok=1;
				ok2=1;
			}
			
			if ( (GPIOA->IDR & (1 << 11)) == 0) // down pressed
			{
				velocityY = 10; 
				velocityx = 0; 
				vinverted=0;
				ok=1;
				ok2=0;
				
			}
			if ( (GPIOA->IDR & (1 << 8)) == 0) // up pressed
			{           
				velocityY = -10;
				velocityx = 0;
				vinverted=1;

				ok=1;
				ok2=0;
			}
			// if ( (GPIOB->IDR & (1 << 0)) == 0)
			// {
			// 	if(ok==1)
			// 	{
			// 		printTextX2("Paused", 30, 20, RGBToWord(0,100,255), 0);
			// 	}
			// 	else
			// 	while(1){
			// 		delay(100);
			// 		if ( (GPIOB->IDR & (1 << 4))==0 || (GPIOB->IDR & (1 << 5))==0 || (GPIOA->IDR & (1 << 11)) == 0 || (GPIOA->IDR & (1 << 8)) == 0)
			// 			{
			// 				// Button pressed, clear the screen and break out of the loop
			// 				fillRectangle(30, 20, 100, 20, 0); // Clear screen
			// 				break;
			// 			}
					
			// 	}
					

			// 	ok=0;
			// }
			delay(50);
		}

	

		x = x + velocityx;//moving snake
		if (x > 110)
		{
			x = 10;
		}
		else if (x < 1)
		{
			x = 110;
		}

		y = y + velocityY;
		if (y > 140)
		{
			y = 10;
		}
		else if (y < 10)
		{
			y = 140;
		}
		hmoved = 1;

		ok3=0;

		if (((vmoved) || (hmoved)) && ok==1)
			{
				// only redraw if there has been some movement (reduces flicker)
				prevX = tailx[0];
				prevY = taily[0];
				int prev2X, prev2Y;
				tailx[0] = x;
				taily[0] = y;
				for (int i = 1; i < length + 1; i++)
				{
					prev2X = tailx[i];
					prev2Y = taily[i];
					tailx[i] = prevX;
					taily[i] = prevY;
					prevX = prev2X;
					prevY = prev2Y;
				}
				
				fillRectangle(prevX,prevY,10,10,0);

				// fillRectangle(x,y,10,10,4);
				//Check which image of the snake head to display
				if(ok2) putImage(x,y,10,10,snake_right,hinverted,vinverted);
				else
				putImage(x,y,10,10,snake_head,hinverted,vinverted);
				if (length > 0)
				{
					fillRectangle(tailx[1],taily[1],10,10,9293);
				}

				// Now check for an overlap by checking to see if ANY of the 4 corners of deco are within the target area
				if (isInside(fruitX,fruitY,1,1,x,y))
				{
					ledOn();
					delay(100);
					ledOff();

					playEatAppleMusic();
					playNote(0);

					fruitGenerate( prevX, prevY, x,  y, length, tailx, taily);
					length++;
					score++;
					ok3=1;
					
				}

				if (isInside(prevX,prevY,1,1,x,y))
				{
					fillRectangle(0, 0, 128, 160, 0); // Clear screen
					printTextX2("Game over", 15, 20, RGBToWord(0xff,0xff,0), 0);//make this a function
					printText("Press button", 25, 40, RGBToWord(200,100,150), 0);
					printText("to restart", 30, 50, RGBToWord(200,100,150), 0);

					eputs("Game over\n");

					return 0;
				}
				
				for (int i = 1; i < length+1; i++)
				{
					if (isInside(tailx[i], taily[i], 1, 1, x, y))
					{
						fillRectangle(0, 0, 128, 160, 0); // Clear screen
						printTextX2("Game over", 15, 20, RGBToWord(0xff,0xff,0), 0);
						printText("Press button", 25, 40, RGBToWord(200,100,150), 0);
						printText("to restart", 30, 50, RGBToWord(200,100,150), 0);

						eputs("Game over\n");
						return 0;
					}
				}
			}

		//score
		char scoreText[10];
		sprintf(scoreText, "Score:%lu", (unsigned long) score);
		printText(scoreText, 70, 5, RGBToWord(255, 255, 255), 0); 
		if (ok3){
			eputs(scoreText);
			eputs("\n");
		}
			
	}
	return 0;
}
void initSysTick(void)
{
	SysTick->LOAD = 48000;
	SysTick->CTRL = 7;
	SysTick->VAL = 10;
	__asm(" cpsie i "); // enable interrupts
}
void SysTick_Handler(void)
{
	milliseconds++;
}
void initClock(void)
{
// This is potentially a dangerous function as it could
// result in a system with an invalid clock signal - result: a stuck system
        // Set the PLL up
        // First ensure PLL is disabled
        RCC->CR &= ~(1u<<24);
        while( (RCC->CR & (1 <<25))); // wait for PLL ready to be cleared
        
// Warning here: if system clock is greater than 24MHz then wait-state(s) need to be
// inserted into Flash memory interface
				
        FLASH->ACR |= (1 << 0);
        FLASH->ACR &=~((1u << 2) | (1u<<1));
        // Turn on FLASH prefetch buffer
        FLASH->ACR |= (1 << 4);
        // set PLL multiplier to 12 (yielding 48MHz)
        RCC->CFGR &= ~((1u<<21) | (1u<<20) | (1u<<19) | (1u<<18));
        RCC->CFGR |= ((1<<21) | (1<<19) ); 

        // Need to limit ADC clock to below 14MHz so will change ADC prescaler to 4
        RCC->CFGR |= (1<<14);

        // and turn the PLL back on again
        RCC->CR |= (1<<24);        
        // set PLL as system clock source 
        RCC->CFGR |= (1<<1);
}
void delay(volatile uint32_t dly)
{
	uint32_t end_time = dly + milliseconds;
	while(milliseconds != end_time)
		__asm(" wfi "); // sleep
}

void enablePullUp(GPIO_TypeDef *Port, uint32_t BitNumber)
{
	Port->PUPDR = Port->PUPDR &~(3u << BitNumber*2); // clear pull-up resistor bits
	Port->PUPDR = Port->PUPDR | (1u << BitNumber*2); // set pull-up bit
}
void pinMode(GPIO_TypeDef *Port, uint32_t BitNumber, uint32_t Mode)
{
	/*
	*/
	uint32_t mode_value = Port->MODER;
	Mode = Mode << (2 * BitNumber);
	mode_value = mode_value & ~(3u << (BitNumber * 2));
	mode_value = mode_value | Mode;
	Port->MODER = mode_value;
}
int isInside(uint16_t x1, uint16_t y1, uint16_t w, uint16_t h, uint16_t px, uint16_t py)
{
	// checks to see if point px,py is within the rectange defined by x,y,w,h
	uint16_t x2,y2;
	x2 = x1+w;
	y2 = y1+h;
	int rvalue = 0;
	if ( (px >= x1) && (px <= x2))
	{
		// ok, x constraint met
		if ( (py >= y1) && (py <= y2))
			rvalue = 1;
	}
	return rvalue;
}

void setupIO()
{
	RCC->AHBENR |= (1 << 18) + (1 << 17); // enable Ports A and B
	display_begin();
	pinMode(GPIOB,0,1);
	pinMode(GPIOB,4,0);
	pinMode(GPIOB,5,0);
	pinMode(GPIOA,8,0);
	pinMode(GPIOA,11,0);
	enablePullUp(GPIOB,0);
	enablePullUp(GPIOB,4);
	enablePullUp(GPIOB,5);
	enablePullUp(GPIOA,11);
	enablePullUp(GPIOA,8);
}
void fruitGenerate(int prevX,int prevY,int x, int y,int length,int * tailx,int * taily)
{
	fruitX = random(1,11)*10;//while loop here
	fruitY = random(1,14)*10;
	if (isInside(prevX,prevY,1,1,x,y))
	{
		fruitGenerate( prevX, prevY, fruitX,  fruitY, length, tailx, taily);
	
	}
	
	for (int i = 1; i < length+1; i++)
	{
		if (isInside(tailx[i], taily[i], 1, 1, fruitX, fruitY))
		{
			fruitGenerate( prevX, prevY, x,  y, length, tailx, taily);
		}
	}
	putImage(fruitX,fruitY,10,10,apple,0,0);
	// fillRectangle(fruitX,fruitY,10,10,7936);
}


//port PB0
void ledOn()
{
	uint32_t original;
	original = GPIOB->ODR;
	original = original | (1 << 0);
	GPIOB->ODR = original;
}

//port PB0
void ledOff()
{
	uint32_t original;
	original = GPIOB->ODR;
	original = original & ~(1 << 0);
	GPIOB->ODR = original;
}