/*
 * flappy.h
 * Flappy Bird
 */

#ifndef INC_FLAPPY_H_
#define INC_FLAPPY_H_

#include <stdint.h>

/* LCD dimensions */
#define SCREEN_WIDTH        240
#define SCREEN_HEIGHT       320

/* Khu vực chơi */
#define GROUND_Y            280      // đường đất
#define BIRD_SIZE           12       // kích thước chim (vuông)

/* Thông số ống */
#define PIPE_WIDTH          26
#define PIPE_GAP_HEIGHT     70
#define PIPE_SPEED          2
#define PIPE_COUNT          3
#define PIPE_SPACING 		100

/* Vật lý */
#define FLAP_VELOCITY      -7
#define GRAVITY             1

/* Nút điều khiển (index trong button_count[]) */
#define FLAPPY_BUTTON_INDEX 1   // BTN2

/* Game states */
typedef enum {
    GAME_READY = 0,
    GAME_PLAYING,
    GAME_OVER
} E_GAME_STATE;

/* Structs */
typedef struct {
    int16_t x;
    int16_t y;
    int16_t vy;
} S_BIRD;

typedef struct {
    int16_t x;
    int16_t gap_y;
    uint8_t passed;
} S_PIPE;

typedef struct {
    uint32_t score;
    E_GAME_STATE state;
} S_GAME;

/* Public APIs */
void game_init(void);
void game_process(void);

/* Gọi từ software_timer / HAL_TIM_PeriodElapsedCallback */
void flappy_set_game_tick(void);

#endif /* INC_FLAPPY_H_ */
