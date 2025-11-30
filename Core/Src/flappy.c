/*
 * flappy.c
 * Flappy Bird – phiên bản mượt, dùng LCD của BKIT ARM4
 */

#include "flappy.h"
#include "lcd.h"
#include "button.h"
#include <stdio.h>
#include "led_7seg.h"

extern uint16_t button_count[16];

#define SKY_COLOR       LIGHTBLUE
#define GROUND_COLOR    BROWN
#define GRASS_COLOR     GREEN
#define PIPE_COLOR      GREEN
#define PIPE_DARK_COLOR DARKBLUE
#define BIRD_COLOR      YELLOW
#define BIRD_BEAK_COLOR BRRED
#define TEXT_COLOR      BLACK

static S_BIRD bird, prev_bird;
static S_PIPE pipes[PIPE_COUNT], prev_pipes[PIPE_COUNT];
static S_GAME game;

static volatile uint8_t game_tick_flag = 0;

static uint8_t first_frame = 1;
static uint32_t frame_count = 0;
static uint8_t gameover_drawn = 0;
static uint8_t ready_drawn = 0;

static void game_reset(void);
static void game_draw_init_background(void);
static void draw_message_ready(void);
static void draw_final_score(void);
static void draw_message_gameover(void);

static void input_process(void);
static uint8_t is_flap_pressed(void);

static void bird_update(void);
static void pipes_init(void);
static void pipes_update(void);
static void spawn_pipe(uint8_t idx);
static uint8_t check_collision(void);

static void erase_bird(const S_BIRD *b);
static void draw_bird(const S_BIRD *b);
static void erase_pipe(const S_PIPE *p);
static void draw_pipe(const S_PIPE *p);

static void update_score_7seg(void)
{
    int v = game.score;
    if (v < 0) v = 0;
    if (v > 9999) v = 9999;

    int d0 = v % 10;
    int d1 = (v / 10) % 10;
    int d2 = (v / 100) % 10;
    int d3 = (v / 1000) % 10;

    led_7seg_set_digit(d3, 0, 0);
    led_7seg_set_digit(d2, 1, 0);
    led_7seg_set_digit(d1, 2, 0);
    led_7seg_set_digit(d0, 3, 0);
}

void flappy_set_game_tick(void)
{
    game_tick_flag = 1;
    frame_count++;
}

void game_init(void)
{
    game.state = GAME_READY;
    game.score = 0;
    update_score_7seg();

    bird.x = SCREEN_WIDTH / 4;
    bird.y = SCREEN_HEIGHT / 2;
    bird.vy = 0;
    prev_bird = bird;

    pipes_init();
    for (uint8_t i = 0; i < PIPE_COUNT; i++)
        prev_pipes[i] = pipes[i];

    game_draw_init_background();

    for (uint8_t i = 0; i < PIPE_COUNT; i++)
        draw_pipe(&pipes[i]);

    draw_bird(&bird);
    draw_message_ready();
    ready_drawn = 1;
    gameover_drawn = 0;

    first_frame = 1;
    frame_count = 0;
}

void game_process(void)
{
    input_process();

    if (!game_tick_flag)
        return;
    game_tick_flag = 0;

    prev_bird = bird;
    for (uint8_t i = 0; i < PIPE_COUNT; i++)
        prev_pipes[i] = pipes[i];

    if (game.state == GAME_PLAYING) {
        bird_update();
        pipes_update();

        if (check_collision()) {
            game.state = GAME_OVER;
        }
    }

    if (!first_frame && game.state != GAME_OVER) {
        erase_bird(&prev_bird);
        for (uint8_t i = 0; i < PIPE_COUNT; i++)
            erase_pipe(&prev_pipes[i]);
    } else {
        first_frame = 0;
    }

    if (game.state != GAME_OVER) {
        for (uint8_t i = 0; i < PIPE_COUNT; i++)
            draw_pipe(&pipes[i]);
        draw_bird(&bird);
    }

    if (game.state == GAME_READY && !ready_drawn) {
        draw_message_ready();
        ready_drawn = 1;
    } else if (game.state == GAME_OVER && !gameover_drawn) {
        draw_message_gameover();
        draw_final_score();
        gameover_drawn = 1;
    }

    if (game.state == GAME_OVER) {
    	for (int i = 0; i < 4; i++) {
    	    led_7seg_set_digit(11, i, 0); // 11 đại diện cho dấu '-'
    	}
    }
}

static void game_reset(void)
{
    game.state = GAME_READY;
    game.score = 0;
    update_score_7seg();

    bird.x = SCREEN_WIDTH / 4;
    bird.y = SCREEN_HEIGHT / 2;
    bird.vy = 0;
    prev_bird = bird;

    pipes_init();
    for (uint8_t i = 0; i < PIPE_COUNT; i++)
        prev_pipes[i] = pipes[i];

    game_draw_init_background();

    for (uint8_t i = 0; i < PIPE_COUNT; i++)
        draw_pipe(&pipes[i]);
    draw_bird(&bird);
    draw_message_ready();

    first_frame = 1;
    gameover_drawn = 0;
    ready_drawn = 1;
}

static uint8_t is_flap_pressed(void)
{
    return (button_count[FLAPPY_BUTTON_INDEX] == 1);
}

static void input_process(void)
{
    if (is_flap_pressed()) {
        if (game.state == GAME_READY) {
            lcd_fill(20, 120, 220, 170, SKY_COLOR);
            game.state = GAME_PLAYING;
            bird.vy = FLAP_VELOCITY;
        } else if (game.state == GAME_PLAYING) {
            bird.vy = FLAP_VELOCITY;
        } else if (game.state == GAME_OVER) {
            game_reset();
        }
    }
}


static void bird_update(void)
{
    bird.vy += GRAVITY;
    bird.y  += bird.vy;

    if (bird.y < 4) {
        bird.y = 4;
        bird.vy = 0;
    }

    if (bird.y + BIRD_SIZE >= GROUND_Y) {
        bird.y = GROUND_Y - BIRD_SIZE;
        bird.vy = 0;
        game.state = GAME_OVER;
    }
}

static void pipes_init(void)
{
    for (uint8_t i = 0; i < PIPE_COUNT; i++)
        pipes[i].x = -SCREEN_WIDTH;

    for (uint8_t i = 0; i < PIPE_COUNT; i++)
        spawn_pipe(i);
}

static void spawn_pipe(uint8_t idx)
{
    int16_t max_x = -SCREEN_WIDTH;
    for (uint8_t i = 0; i < PIPE_COUNT; i++) {
        if (i != idx && pipes[i].x > max_x)
            max_x = pipes[i].x;
    }

    pipes[idx].x = (max_x < 0) ? SCREEN_WIDTH + idx * PIPE_SPACING : max_x + PIPE_SPACING;

    int16_t base = 80;
    int16_t span = 140;
    int16_t gy = base + ((frame_count + idx * 53) % span);
    if (gy < base + 10) gy = base + 10;
    if (gy > base + span - 10) gy = base + span - 10;

    pipes[idx].gap_y = gy;
    pipes[idx].passed = 0;
}

static void pipes_update(void)
{
    for (uint8_t i = 0; i < PIPE_COUNT; i++) {
        pipes[i].x -= PIPE_SPEED;

        if (pipes[i].x + PIPE_WIDTH < 0) {
            spawn_pipe(i);
        }

        if (!pipes[i].passed && (pipes[i].x + PIPE_WIDTH < bird.x)) {
            pipes[i].passed = 1;
            game.score++;
            update_score_7seg();
        }
    }
}

static uint8_t check_collision(void)
{
    for (uint8_t i = 0; i < PIPE_COUNT; i++) {
        if (bird.x + BIRD_SIZE > pipes[i].x &&
            bird.x < pipes[i].x + PIPE_WIDTH) {
            if (bird.y < pipes[i].gap_y - PIPE_GAP_HEIGHT / 2 ||
                bird.y + BIRD_SIZE > pipes[i].gap_y + PIPE_GAP_HEIGHT / 2)
                return 1;
        }
    }
    return 0;
}

static void game_draw_init_background(void)
{
    lcd_fill(0, 0, SCREEN_WIDTH, GROUND_Y, SKY_COLOR);
    lcd_fill(0, GROUND_Y, SCREEN_WIDTH, SCREEN_HEIGHT, GROUND_COLOR);
    lcd_fill(0, GROUND_Y - 4, SCREEN_WIDTH, GROUND_Y, GRASS_COLOR);
}

static void draw_message_ready(void)
{
    lcd_fill(20, 120, 220, 170, SKY_COLOR);
    lcd_show_string(50, 130, "Tap BTN2 to start", TEXT_COLOR, SKY_COLOR, 16, 1);
}

static void draw_final_score(void)
{
    char buf[16];
    sprintf(buf, "SCORE: %lu", (unsigned long)game.score);
    lcd_show_string(70, 110, buf, TEXT_COLOR, SKY_COLOR, 16, 1);
}


static void draw_message_gameover(void)
{
    uint16_t bg = WHITE;
    lcd_fill(30, 105, 200, 180, bg);
    lcd_show_string(70, 130, "GAME OVER", TEXT_COLOR, bg, 16, 1);
    lcd_show_string(35, 150, "Tap BTN2 to restart", TEXT_COLOR, bg, 16, 0);
}

static void erase_bird(const S_BIRD *b)
{
    int16_t x1 = b->x;
    int16_t y1 = b->y;
    int16_t x2 = b->x + BIRD_SIZE + 3;
    int16_t y2 = b->y + BIRD_SIZE;

    if (y2 <= GROUND_Y) {
        lcd_fill(x1, y1, x2, y2, SKY_COLOR);
    } else if (y1 >= GROUND_Y) {
        lcd_fill(x1, y1, x2, y2, GROUND_COLOR);
    } else {
        lcd_fill(x1, y1, x2, GROUND_Y, SKY_COLOR);
        lcd_fill(x1, GROUND_Y, x2, y2, GROUND_COLOR);
    }
}

static void draw_bird(const S_BIRD *b)
{
    uint8_t wing_up = ((frame_count / 4) % 2 == 0);
    int16_t x1 = b->x;
    int16_t y1 = b->y;
    int16_t x2 = b->x + BIRD_SIZE;
    int16_t y2 = b->y + BIRD_SIZE;

    lcd_fill(x1, y1, x2, y2, BIRD_COLOR);
    lcd_fill(x2, y1 + BIRD_SIZE / 2 - 1, x2 + 3, y1 + BIRD_SIZE / 2 + 1, BIRD_BEAK_COLOR);
    lcd_fill(x1 + BIRD_SIZE / 3, y1 + BIRD_SIZE / 3, x1 + BIRD_SIZE / 3 + 3, y1 + BIRD_SIZE / 3 + 3, WHITE);
    lcd_fill(x1 + BIRD_SIZE / 3 + 1, y1 + BIRD_SIZE / 3 + 1, x1 + BIRD_SIZE / 3 + 2, y1 + BIRD_SIZE / 3 + 2, BLACK);

    if (wing_up)
        lcd_fill(x1 + 1, y1 + BIRD_SIZE / 2 - 4, x1 + BIRD_SIZE / 2, y1 + BIRD_SIZE / 2 - 1, PIPE_DARK_COLOR);
    else
        lcd_fill(x1 + 1, y1 + BIRD_SIZE / 2 + 1, x1 + BIRD_SIZE / 2, y1 + BIRD_SIZE / 2 + 4, PIPE_DARK_COLOR);
}

static void erase_pipe(const S_PIPE *p)
{
    int16_t x = p->x;
    int16_t x2 = p->x + PIPE_WIDTH;
    if (x2 < 0 || x > SCREEN_WIDTH) return;

    int16_t gap_y = p->gap_y;
    int16_t gap_h = PIPE_GAP_HEIGHT;

    int16_t top_h = gap_y - gap_h / 2;
    if (top_h > 0)
        lcd_fill(x, 0, x2, top_h, SKY_COLOR);

    int16_t bottom_y = gap_y + gap_h / 2;
    if (bottom_y < GROUND_Y)
        lcd_fill(x, bottom_y, x2, GROUND_Y, SKY_COLOR);
}

static void draw_pipe(const S_PIPE *p)
{
    int16_t x = p->x;
    int16_t x2 = p->x + PIPE_WIDTH;
    if (x2 < 0 || x > SCREEN_WIDTH) return;

    int16_t gap_y = p->gap_y;
    int16_t gap_h = PIPE_GAP_HEIGHT;

    int16_t top_h = gap_y - gap_h / 2;
    if (top_h > 0) {
        lcd_fill(x, 0, x2, top_h, PIPE_COLOR);
        lcd_fill(x, top_h - 4, x2, top_h, PIPE_DARK_COLOR);
    }

    int16_t bottom_y = gap_y + gap_h / 2;
    if (bottom_y < GROUND_Y) {
        lcd_fill(x, bottom_y, x2, GROUND_Y, PIPE_COLOR);
        lcd_fill(x, bottom_y, x2, bottom_y + 4, PIPE_DARK_COLOR);
    }
}
