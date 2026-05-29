#include <mega328p.h>
#include <delay.h>
#include <stdlib.h> 

#define NUM_LEDS 60     

#define BUZZER_PIN   PORTB.0 
#define BTN_RED      PINC.0  
#define BTN_GREEN    PINC.1  
#define BTN_BLUE     PINC.2  

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
} RGB_t;

RGB_t leds[NUM_LEDS];

const RGB_t COLOR_RED   = {255, 0, 0};
const RGB_t COLOR_GREEN = {0, 255, 0};
const RGB_t COLOR_BLUE  = {0, 0, 255};
const RGB_t COLOR_WHITE = {255, 255, 255};
const RGB_t COLOR_BLACK = {0, 0, 0};
const RGB_t COLOR_YELLOW= {255, 255, 0};

enum GameState { PLAYING, GAME_OVER, LEVEL_WON };
enum GameState state = PLAYING;

int currentLevel = 1;
int score = 0;

#define MAX_BULLETS 5
typedef struct {
    int pos;
    RGB_t color;
    unsigned char active; 
} Bullet_t;
Bullet_t bullets[MAX_BULLETS];
int bulletMoveCounter = 0;

typedef struct {
    int pos;
    int life;
    unsigned char active; 
} Explosion_t;
Explosion_t explosion;

#define MAX_SNAKE 40
int snakeHeadPos = 0;
int snakeLength = 0;
int snakeColorOffset = 0;
RGB_t snakeColors[MAX_SNAKE];
int snakeMoveCounter = 0;
int currentEnemySpeed = 25; 

void WS2812_Show(void) {
    #asm
        cli
        push r20
        push r21
        push r22
        push r23
        push r24
        push r25
        ldi  r30, low(_leds)
        ldi  r31, high(_leds)
        ldi  r24, low(60 * 3)
        ldi  r25, high(60 * 3)
    asm_byte_loop:
        ld   r20, Z+
        ldi  r21, 8
    asm_bit_loop:
        sbi  0x0B, 5
        sbrs r20, 7
        cbi  0x0B, 5
        lsl  r20
        nop
        nop
        nop
        nop
        nop
        cbi  0x0B, 5
        nop
        nop
        nop
        dec  r21
        brne asm_bit_loop
        sbiw r24, 1
        brne asm_byte_loop
        pop  r25
        pop  r24
        pop  r23
        pop  r22
        pop  r21
        pop  r20
        sei
    #endasm
    delay_us(60);
}

void WS2812_Clear(void) {
    int i;
    for(i = 0; i < NUM_LEDS; i++) leds[i] = COLOR_BLACK;
}

void Sound_Shoot(void) {
    int m;
    for(m = 0; m < 30; m++) { BUZZER_PIN = !BUZZER_PIN; delay_us(150); }
}

void Sound_Hit(void) {
    int m;
    for(m = 0; m < 50; m++) { BUZZER_PIN = !BUZZER_PIN; delay_us(80); }
}

void Sound_Wrong(void) {
    int m;
    for(m = 0; m < 100; m++) { BUZZER_PIN = !BUZZER_PIN; delay_us(800); }
}

void Sound_WinTone(void) {
    int m;
    for(m = 0; m < 200; m++) { BUZZER_PIN = !BUZZER_PIN; delay_us(250); }
    delay_ms(50);
    for(m = 0; m < 300; m++) { BUZZER_PIN = !BUZZER_PIN; delay_us(150); }
}

void spawnSnake(void) {
    int i, rColor;
    snakeLength = 4 + currentLevel * 2;
    if(snakeLength > MAX_SNAKE) snakeLength = MAX_SNAKE;
    
    snakeHeadPos = NUM_LEDS - 1;
    snakeColorOffset = 0;

    for(i = 0; i < snakeLength; i++) {
        rColor = rand() % 3;
        if(rColor == 0)      snakeColors[i] = COLOR_RED;
        else if(rColor == 1) snakeColors[i] = COLOR_GREEN;
        else                 snakeColors[i] = COLOR_BLUE;
    }
}

void resetGame(void) {
    int i;
    state = PLAYING;
    currentLevel = 1;
    score = 0;
    currentEnemySpeed = 25;
    explosion.active = 0;
    for(i = 0; i < MAX_BULLETS; i++) bullets[i].active = 0;
    spawnSnake();
}

void fireBullet(RGB_t color) {
    int i;
    for(i = 0; i < MAX_BULLETS; i++) {
        if(!bullets[i].active) {
            bullets[i].active = 1;
            bullets[i].pos = 1; 
            bullets[i].color = color;
            Sound_Shoot();
            break;
        }
    }
}

void main(void)
{
    int i, j; 
    int drawPos;
    RGB_t currentHeadColor;

    DDRD = 0xFF;  PORTD = 0x00; 
    DDRB = 0x01;  PORTB = 0x00; 
    DDRC = 0x00;  PORTC = 0x07; 

    resetGame();

    while (1)
    {
        if(state == PLAYING) {
            if(BTN_RED == 0)   { fireBullet(COLOR_RED);   while(BTN_RED == 0); }
            if(BTN_GREEN == 0) { fireBullet(COLOR_GREEN); while(BTN_GREEN == 0); }
            if(BTN_BLUE == 0)  { fireBullet(COLOR_BLUE);  while(BTN_BLUE == 0); }

            snakeMoveCounter++;
            if(snakeMoveCounter >= currentEnemySpeed) {
                snakeHeadPos--;
                if(snakeHeadPos <= 0) {
                    state = GAME_OVER;
                    Sound_Wrong();
                }
                snakeMoveCounter = 0;
            }

            if(explosion.active) {
                explosion.life--;
                if(explosion.life <= 0) explosion.active = 0;
            }

            bulletMoveCounter++;
            if(bulletMoveCounter >= 2) { 
                for(i = 0; i < MAX_BULLETS; i++) {
                    if(bullets[i].active) {
                        bullets[i].pos++;
                        if(bullets[i].pos >= NUM_LEDS) {
                            bullets[i].active = 0;
                            continue;
                        }

                        if(bullets[i].pos >= snakeHeadPos) {
                            currentHeadColor = snakeColors[snakeColorOffset]; 
                            
                            if(bullets[i].color.r == currentHeadColor.r && 
                               bullets[i].color.g == currentHeadColor.g && 
                               bullets[i].color.b == currentHeadColor.b) {
                                
                                explosion.active = 1;
                                explosion.pos = snakeHeadPos;
                                explosion.life = 5; 
                                
                                Sound_Hit();
                                snakeLength--;
                                snakeColorOffset++;
                                snakeHeadPos++; 
                                score += 10;

                                if(snakeLength <= 0) {
                                    state = LEVEL_WON;
                                    Sound_WinTone();
                                }
                            } 
                            else {
                                Sound_Wrong();
                                snakeHeadPos -= 3; 
                                if(snakeHeadPos <= 0) state = GAME_OVER;
                            }
                            bullets[i].active = 0; 
                        }
                    }
                }
                bulletMoveCounter = 0;
            }

            WS2812_Clear();
            leds[0] = COLOR_WHITE; 

            for(i = 0; i < snakeLength; i++) {
                drawPos = snakeHeadPos + i; 
                if(drawPos < NUM_LEDS && drawPos > 0) {
                    leds[drawPos] = snakeColors[snakeColorOffset + i];
                }
            }

            for(i = 0; i < MAX_BULLETS; i++) {
                if(bullets[i].active) {
                    leds[bullets[i].pos] = bullets[i].color;
                }
            }

            if(explosion.active) {
                leds[explosion.pos] = (explosion.life % 2 == 0) ? COLOR_WHITE : COLOR_YELLOW;
            }
            WS2812_Show();
        }
        else if(state == GAME_OVER) {
            for(i = 0; i < NUM_LEDS; i++) leds[i] = COLOR_BLUE;
            WS2812_Show();
            delay_ms(400);
            WS2812_Clear();
            WS2812_Show();
            delay_ms(400);

            if(BTN_RED == 0 || BTN_GREEN == 0 || BTN_BLUE == 0) {
                resetGame();
            }
        }
        else if(state == LEVEL_WON) {
            currentLevel++;
            currentEnemySpeed = 25 - (currentLevel * 2); 
            if(currentEnemySpeed < 5) currentEnemySpeed = 5;
            
            for(j = 0; j < 3; j++) {
                for(i = 0; i < NUM_LEDS; i++) leds[i] = COLOR_GREEN;
                WS2812_Show(); delay_ms(250);
                WS2812_Clear(); WS2812_Show(); delay_ms(250);
            }
            
            state = PLAYING;
            for(i = 0; i < MAX_BULLETS; i++) bullets[i].active = 0;
            spawnSnake();
        }

        delay_ms(20); 
    }
}