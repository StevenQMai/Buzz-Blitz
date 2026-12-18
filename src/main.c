//=================================================================
// Copyright 2026 Georgia Tech.  All rights reserved.
// The materials provided by the instructor in this course are for
// the use of the students currently enrolled in the course.
// Copyrighted course materials may not be further disseminated.
// This file must not be made publicly available anywhere.
//=================================================================

#include "buzz.h"
#include "globals.h"
#include "map.h"
#include "graphics.h"

#define DEBUG 0

#define GRAVITY_DURATION_FRAMES 50
#define GRAVITY_FALL_RATE 2

/////////////////////////////////////////////////////////////////////////////////////////

// FUNCTION PROTOTYPES

int get_action(GameInputs inputs);
int update_game(int action, const GameInputs* in);
int get_object();
void init_main_map();
void update_stingers();
void draw_game();

static int buzz_trail_and_bulldog_update(void);
static void init_bulldog_chase(void);
static int buzz_east_is_blocked(void);
static void update_spiders(void);
static void apply_spider_hit(void);
static void apply_web_hit(void);

/////////////////////////////////////////////////////////////////////////////////////////

// GLOBAL VARS

Buzz buzz; // Initialize the Buzz player

// LCD screen object
uLCD_4DGL myLCD;

// Speaker object and its associated timer
sound speaker;
gptimer_handle_t gptimer = NULL;

Buttons buttons;    // Initialize the push buttons
Nav_Switch myNav;   // Initialize the navigation switch

static int scroll_period = 6;
static int scroll_counter = 0;
static int recenter_counter = 0;
static int fall_countdown = 0;

static int trail_x[5];
static int trail_y[5];
static int dog_x;
static int dog_y;
static int trail_last_buzz_x;
static int trail_last_buzz_y;
static int dog_catchup_mode;

static int invincibility_frames = 0; //to prevent multiple hits from same spider 

// start menu: 0 = easy, 1 = normal, 2 = hard
static int game_difficulty = 1;
static int win_target = 100;

// descending: best first
// never played: -1
static int top_scores[3] = { -1, -1, -1 };

static void add_high_score(int s) {
    for (int i = 0; i < 3; i++) {
        if (top_scores[i] < 0 || s > top_scores[i]) {
            for (int j = 2; j > i; j--) {
                top_scores[j] = top_scores[j - 1];
            }
            top_scores[i] = s;
            return;
        }
    }
}

static void apply_difficulty_settings(void) {
    map_set_difficulty(game_difficulty);
    if (game_difficulty == 0) {
        win_target = 50;
        scroll_period = 7;
    } else if (game_difficulty == 1) {
        win_target = 100;
        scroll_period = 6;
    } else {
        win_target = 150;
        scroll_period = 5;
    }
}

static void run_help_screen(void) {
    uLCD_cls(&myLCD);
    uLCD_text_string(&myLCD, "How to play", 0, 0, FONT_8X12, YELLOW);
    uLCD_text_string(&myLCD, "Nav: move", 0, 2, FONT_7X8, WHITE);
    uLCD_text_string(&myLCD, "L/R=speed up", 0, 3, FONT_7X8, WHITE);
    uLCD_text_string(&myLCD, "Center: stinger", 0, 4, FONT_7X8, WHITE);
    uLCD_text_string(&myLCD, "B0: pause game", 0, 5, FONT_7X8, WHITE);
    uLCD_text_string(&myLCD, "Nectar = points", 0, 6, FONT_7X8, WHITE);
    uLCD_text_string(&myLCD, "Avoid UGA!!", 0, 7, FONT_7X8, WHITE);
    uLCD_text_string(&myLCD, "B2: back to menu", 0, 9, FONT_7X8, YELLOW);
}

static void run_start_menu(GameInputs* in) {
    int choice = 1;
    int help_open = 0;
    int help_needs_redraw = 0;
    int menu_needs_redraw = 1;
    int prev_up = 0, prev_down = 0, prev_center = 0, prev_b2 = 0;
    while (1) {
        read_inputs(in, &buttons, &myNav);
        if (help_open) {
            if (help_needs_redraw) {
                run_help_screen();
                help_needs_redraw = 0;
            }
            if (in->b2 && !prev_b2) {
                help_open = 0;
                menu_needs_redraw = 1;
            }
            prev_b2 = in->b2;
            prev_up = in->up;
            prev_down = in->down;
            prev_center = in->center;
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        if (in->b2 && !prev_b2) {
            help_open = 1;
            help_needs_redraw = 1;
            prev_b2 = in->b2;
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        if (in->up && !prev_up) {
            choice = (choice + 2) % 3;
            menu_needs_redraw = 1;
        }
        if (in->down && !prev_down) {
            choice = (choice + 1) % 3;
            menu_needs_redraw = 1;
        }
        if (in->center && !prev_center) {
            game_difficulty = choice;
            apply_difficulty_settings();
            return;
        }
        prev_up = in->up;
        prev_down = in->down;
        prev_center = in->center;
        prev_b2 = in->b2;

        if (menu_needs_redraw) {
            uLCD_cls(&myLCD);
            uLCD_text_string(&myLCD, "Buzz Blitz", 0, 0, FONT_7X8, YELLOW);
            char top_scores_text[3][12];
            for (int rank = 0; rank < 3; rank++) {
                int top_score = top_scores[rank];
                if (top_score < 0) {
                    snprintf(top_scores_text[rank], sizeof(top_scores_text[0]), "--");
                } else {
                    snprintf(top_scores_text[rank], sizeof(top_scores_text[0]), "%d", top_score);
                }
            }
            char top_line[64];
            snprintf(top_line, sizeof(top_line), "TOP 1:%s 2:%s 3:%s", top_scores_text[0], top_scores_text[1], top_scores_text[2]);
            uLCD_text_string(&myLCD, top_line, 0, 1, FONT_7X8, CYAN);
            uLCD_text_string(&myLCD, "Difficulty", 0, 2, FONT_7X8, WHITE);
            uLCD_text_string(&myLCD, (choice == 0) ? "> EASY  " : "  EASY  ", 0, 3, FONT_7X8, GREEN);
            uLCD_text_string(&myLCD, (choice == 1) ? "> NORMAL" : "  NORMAL", 0, 4, FONT_7X8, GREEN);
            uLCD_text_string(&myLCD, (choice == 2) ? "> HARD  " : "  HARD  ", 0, 5, FONT_7X8, RED);
            uLCD_text_string(&myLCD, "U/D: select", 0, 6, FONT_7X8, WHITE);
            uLCD_text_string(&myLCD, "Center: start", 0, 7, FONT_7X8, WHITE);
            uLCD_text_string(&myLCD, "B2: how to play", 0, 8, FONT_7X8, YELLOW);
            menu_needs_redraw = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

static void reset_game_state(void) {
    scroll_period = 6;
    scroll_counter = 0;
    recenter_counter = 0;
    fall_countdown = 0;
    dog_catchup_mode = 0;
    invincibility_frames = 0;
}

static int buzz_east_is_blocked(void) {
    int map_w = map_width();
    int east_x = (buzz.loc_x + 1) % map_w;
    MapItem* east_item = get_current(east_x, buzz.loc_y);
    return east_item != NULL && !east_item->walkable;
}

static void init_bulldog_chase(void) {
    int map_w = map_width();
    for (int trail_index = 0; trail_index < 5; trail_index++) {
        trail_x[trail_index] = (buzz.loc_x - 4 + trail_index + map_w) % map_w;
        trail_y[trail_index] = buzz.loc_y;
    }
    trail_last_buzz_x = buzz.loc_x;
    trail_last_buzz_y = buzz.loc_y;
    dog_x = trail_x[0];
    dog_y = trail_y[0];
    dog_catchup_mode = 0;
}


static int buzz_trail_and_bulldog_update(void) {
    int map_w = map_width();
    if (buzz.loc_x != trail_last_buzz_x || buzz.loc_y != trail_last_buzz_y) {
        for (int i = 0; i < 4; i++) {
            trail_x[i] = trail_x[i + 1];
            trail_y[i] = trail_y[i + 1];
        }
        trail_x[4] = buzz.loc_x;
        trail_y[4] = buzz.loc_y;
        trail_last_buzz_x = buzz.loc_x;
        trail_last_buzz_y = buzz.loc_y;
    }

    if (!buzz_east_is_blocked()) {
        dog_x = trail_x[0];
        dog_y = trail_y[0];
        dog_catchup_mode = 0;
    } else {
        if (!dog_catchup_mode) {
            dog_x = trail_x[0];
            dog_y = trail_y[0];
            dog_catchup_mode = 1;
        } else {
            int gap = (buzz.loc_x - dog_x + map_w) % map_w;
            if (gap > 0) {
                dog_x = (dog_x + 1) % map_w;
            }
            gap = (buzz.loc_x - dog_x + map_w) % map_w;
            if (gap == 0) {
                if (dog_y < buzz.loc_y) {
                    dog_y++;
                } else if (dog_y > buzz.loc_y) {
                    dog_y--;
                }
            }
        }
    }
    if (dog_x == buzz.loc_x && dog_y == buzz.loc_y) {
        return 1;
    }
    return 0;
}

static void apply_spider_hit(void) {
    if (invincibility_frames > 0) {
        return;
    }
    buzz.lives--;
    invincibility_frames = 10;
}

static void apply_web_hit(void) {
    if (invincibility_frames > 0) {
        return;
    }
    buzz.lives--;
    int map_w = map_width();
    buzz.loc_x = (buzz.loc_x - 2 + map_w) % map_w;
    invincibility_frames = 10;
}

static void update_spiders(void) {
    int map_w = map_width();
    int map_h = map_height();
    int spider_x[40];
    int spider_y[40];
    int nspider = 0;
    for (int y = 0; y < map_h; y++) {
        for (int x = 0; x < map_w; x++) {
            MapItem* item = get_current(x, y);
            if (item && item->type == SPIDER && nspider < 40) {
                spider_x[nspider] = x;
                spider_y[nspider] = y;
                nspider++;
            }
        }
    }
    for (int spider_index = 0; spider_index < nspider; spider_index++) {
        int x = spider_x[spider_index];
        int y = spider_y[spider_index];
        MapItem* item = get_current(x, y);
        if (!item || item->type != SPIDER) {
            continue;
        }
        SpiderData* spider_item_data = (SpiderData*)item->data;
        if (!spider_item_data) {
            continue;
        }
        int new_x;
        int new_y;
        if (spider_item_data->mode == 0) {
            new_x = (x + spider_item_data->step_sign + map_w) % map_w;
            new_y = y;
        } else {
            new_x = x;
            new_y = y + spider_item_data->step_sign;
        }
        if (spider_item_data->mode == 1 && (new_y < 0 || new_y >= map_h)) {
            spider_item_data->step_sign = -spider_item_data->step_sign;
            continue;
        }
        if (new_x == buzz.loc_x && new_y == buzz.loc_y) {
            apply_spider_hit();
            spider_item_data->step_sign = -spider_item_data->step_sign;
            continue;
        }
        MapItem* dest_item = get_current(new_x, new_y);
        if (!dest_item) {
            int hp = spider_item_data->hp;
            int mode = spider_item_data->mode;
            int step_sign = spider_item_data->step_sign;
            map_erase(x, y);
            add_spider_with_state(new_x, new_y, mode, hp, step_sign);
        } else {
            spider_item_data->step_sign = -spider_item_data->step_sign;
        }
    }
}

static int wait_for_any_input(GameInputs* in) {
    while (1) {
        read_inputs(in, &buttons, &myNav);
        if (in->up || in->down || in->right || in->left || in->center || in->b0 || in->b1 || in->b2 || in->b3) {
            return 1;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

static void run_pre_game_countdown(void) {
    uLCD_cls(&myLCD);
    uLCD_text_string(&myLCD, "Ready...", 0, 2, FONT_7X8, YELLOW);
    for (int n = 3; n >= 1; n--) {
        char countdown_text[4];
        snprintf(countdown_text, sizeof(countdown_text), "%d", n);
        uLCD_text_string(&myLCD, countdown_text, 5, 5, FONT_7X8, GREEN);
        vTaskDelay(pdMS_TO_TICKS(1000));
        uLCD_filled_rectangle(&myLCD, 0, 40, 127, 80, BLACK);
    }
    uLCD_text_string(&myLCD, "GO!", 5, 5, FONT_7X8, GREEN);
    vTaskDelay(pdMS_TO_TICKS(400));
    uLCD_cls(&myLCD);
}

static void run_resume_countdown_large(void) {
    uLCD_cls(&myLCD);
    uLCD_text_string(&myLCD, "RESUME", 1, 2, FONT_8X12, YELLOW);
    vTaskDelay(pdMS_TO_TICKS(300));
    uLCD_cls(&myLCD);
    for (int n = 3; n >= 1; n--) {
        char countdown_text[4];
        snprintf(countdown_text, sizeof(countdown_text), "%d", n);
        uLCD_text_string(&myLCD, countdown_text, 4, 4, FONT_12X16, GREEN);
        vTaskDelay(pdMS_TO_TICKS(1000));
        uLCD_cls(&myLCD);
    }
    uLCD_text_string(&myLCD, "GO!", 4, 4, FONT_12X16, GREEN);
    vTaskDelay(pdMS_TO_TICKS(400));
    uLCD_cls(&myLCD);
}

/////////////////////////////////////////////////////////////////////////////////////////

/**
 * Program entry point! This is where it all begins.
 * This function is for all the parts of the game. Most of your
 * implementation should be elsewhere - this holds the game loop, and should
 * read like a road map for the rest of the code.
 */
void app_main(void) {
    //////////////////////////////////////////////////////////////////////////////////////

    // INITIALIZE HARDWARE

    configure_sound(&speaker, &gptimer);

    led_strip_handle_t rgb_led = configure_led(LED_GPIO_PIN); // Configure the RGB LED
    led_strip_clear(rgb_led);
    led_strip_set_pixel(rgb_led, 0, 0x80, 0, 0  ); // First sign of life for app -- turn on LED as 50% red
    led_strip_refresh(rgb_led); // Refresh strip to send data

    init_Buttons(&buttons, PB0_GPIO_PIN, PB1_GPIO_PIN, PB2_GPIO_PIN, PB3_GPIO_PIN);
    init_Nav_Switch(&myNav, NAV_UP_GPIO_PIN, NAV_DOWN_GPIO_PIN, NAV_LEFT_GPIO_PIN, NAV_RIGHT_GPIO_PIN, NAV_CENTER_GPIO_PIN);

    esp_rom_delay_us(1000000); // Delay to allow time to open serial monitor
    esp_rom_printf("%s", "\nStarting...\n");  // Unless the serial monitor is connected very quickly,

    // Initialize the uLCD -- nothing will be visible for three seconds!!
    // Do not call any uLCD functions until uLCD_init and uLCD_reset are complete
    uLCD_init(&myLCD, UART_NUM_1, LCD_RESET_GPIO_PIN, LCD_TX_GPIO_PIN, LCD_RX_GPIO_PIN); 
    esp_rom_printf("\nResetting LCD (requires 3 seconds to complete)\n");
    uLCD_reset(&myLCD);
    if (DEBUG) printf("LCD reset! \n");
    led_strip_set_pixel(rgb_led, 0, 0, 0, 0xFF  );      // Give a blue flicker to show life after LCD reset
    led_strip_refresh(rgb_led); // Refresh strip to send data

    // Clear the LCD screen
    uLCD_cls(&myLCD);
    if (DEBUG) printf("LCD screen cleared!\n");

    // Change the LCD baud rate to 115200 for faster drawing
    // Note that there are limitations on the LCD side for max baud rate. Even at 115200,
    // the effective speed is about 40000 baud due to processing delays in the LCD.
    uLCD_baudrate(&myLCD, 115200);
    if (DEBUG) printf("LCD Baudrate changed!\n");

    uLCD_locate(&myLCD, 0, 0);
    if (DEBUG) { // In debug mode, pause 2 seconds to see some text on LCD before demo starts
        uLCD_puts(&myLCD, "Wait...\r\n", 0);
        vTaskDelay(pdMS_TO_TICKS(2000)); 
    }
    led_strip_set_pixel(rgb_led, 0, 0, 0x7F, 0 ); // Finished initialization -- LED turns 50% green
    led_strip_refresh(rgb_led); // Refresh strip to send data

    //////////////////////////////////////////////////////////////////////////////////////

    GameInputs inputs;

    while (1) {
        run_start_menu(&inputs);
        uLCD_cls(&myLCD);

        buzz_init(&buzz);
        srand((unsigned)time(NULL));
        reset_game_state();
        apply_difficulty_settings();
        init_main_map();
        run_pre_game_countdown();

        TickType_t t = xTaskGetTickCount();
        int game_paused = 0;
        int prev_b0 = 0;
        int pause_screen_drawn = 0;

        while (1) {
            read_inputs(&inputs, &buttons, &myNav);

            if (inputs.b0 && !prev_b0) {
                if (game_paused) {
                    run_resume_countdown_large();
                    t = xTaskGetTickCount();
                    game_paused = 0;
                    pause_screen_drawn = 0;
                    prev_b0 = inputs.b0;
                    continue;
                }
                game_paused = 1;
                pause_screen_drawn = 0;
            }
            prev_b0 = inputs.b0;

            if (game_paused) {
                if (!pause_screen_drawn) {
                    draw_game();
                    uLCD_filled_rectangle(&myLCD, 0, 0, 127, 18, BLACK);
                    uLCD_text_string(&myLCD, "PAUSED", 1, 0, FONT_12X16, YELLOW);
                    uLCD_text_string(&myLCD, "B0=go", 0, 3, FONT_7X8, WHITE);
                    pause_screen_drawn = 1;
                }
                vTaskDelay(pdMS_TO_TICKS(100));
                continue;
            }

            if (invincibility_frames > 0) {
                invincibility_frames--;
            }

            int action = get_action(inputs);

            int result = update_game(action, &inputs);
            if (buzz.gravity_timer > 0) {
                buzz.gravity_timer--;
            }
            if (result != GAME_OVER && result != WIN) {
                if (buzz_trail_and_bulldog_update()) {
                    buzz.lives = 0;
                    result = GAME_OVER;
                }
            }

            uLCD_filled_rectangle(&myLCD, 0, 0, 127, 0, BLACK);
            uLCD_filled_rectangle(&myLCD, 0, 1, 127, 8, BLACK);
            char str[256];
            snprintf(str, sizeof(str), "H:%d S:%d E:%d G:%d", buzz.lives, buzz.score, buzz.attack_energy, buzz.gravity_timer);
            uLCD_text_string(&myLCD, str, 0, 0, FONT_7X8, RED);

            if (result == GAME_OVER) {
                add_high_score(buzz.score);
                uLCD_cls(&myLCD);
                uLCD_text_string(&myLCD, "GAME OVER", 2, 4, FONT_7X8, RED);
                snprintf(str, sizeof(str), "SCORE:%d", buzz.score);
                uLCD_text_string(&myLCD, str, 2, 6, FONT_7X8, RED);
                uLCD_text_string(&myLCD, "Any btn: replay", 0, 8, FONT_7X8, YELLOW);
                wait_for_any_input(&inputs);
                vTaskDelay(pdMS_TO_TICKS(200));
                break;
            }
            if (result == WIN) {
                add_high_score(buzz.score);
                uLCD_cls(&myLCD);
                uLCD_text_string(&myLCD, "YOU WIN!", 2, 4, FONT_7X8, RED);
                snprintf(str, sizeof(str), "SCORE:%d", buzz.score);
                uLCD_text_string(&myLCD, str, 2, 6, FONT_7X8, RED);
                uLCD_text_string(&myLCD, "Any btn: replay", 0, 8, FONT_7X8, YELLOW);
                wait_for_any_input(&inputs);
                vTaskDelay(pdMS_TO_TICKS(200));
                break;
            }

            update_stingers();
            update_spiders();
            if (buzz.lives <= 0 && result != WIN) {
                result = GAME_OVER;
            }

            draw_game();

            vTaskDelayUntil(&t, pdMS_TO_TICKS(100));
        }
    }
}

/**
 * Given the game inputs, determine what kind of update needs to happen.
 * Possible return values are defined below.
 * Get Actions from User (pushbuttons, and nav_switch)
 * Based on push button and navigation switch inputs, determine which action
 * needs to be performed (may be no action).
 */
int get_action(GameInputs inputs)
{
    // TODO (done): Implement
    // 1. Check your action and menu button inputs and return the corresponding action value
    if (inputs.b1) return B1;
    if (inputs.b2) return B2;
    if (inputs.b3) return B3;

    // 2. Check for your navigation switch inputs and return the corresponding action value
    if (inputs.up) return GO_UP;
    if (inputs.down) return GO_DOWN;
    if (inputs.left) return GO_LEFT;
    if (inputs.right) return GO_RIGHT;
    if (inputs.center) return CENTER_PRESSED;
    
    // If no button is pressed, just return no action value
    return NO_ACTION;
}

static int try_buzz_step_down(void) {
    MapItem* south = get_south(buzz.loc_x, buzz.loc_y);
    buzz.loc_y += 1;
    if (buzz.loc_y >= map_height() || (south && !south->walkable)) {
        buzz.loc_y = buzz.loc_y_prev;
        return NO_RESULT;
    }
    get_object();
    if (buzz.lives <= 0) return GAME_OVER;
    buzz.facing = 2;
    return MOVED;
}

/**
 * This function is called by update game to check when the buzz collects an object. 
 * We update the buzz and game conditions as needed based on the object type.
 */
int get_object(){
    //TODO (done): Implement
    
    // 1. Get item at current location
    MapItem* item = get_current(buzz.loc_x, buzz.loc_y);
    // 2. Initialize a return value variable to denote the item type we got
    int return_value = NO_RESULT;
    // 3. Check if item is valid and is a nectar
    if (item && item->type == NECTAR) {
    //    3a. if so, increment the score
        buzz.score += 5;
        buzz.attack_energy += 3;
    //    3b. Remove the nectar item
        map_erase(buzz.loc_x, buzz.loc_y);
    //    3c. Spawn a new nectar item at a random empty location
        for (int refresh_attempts = 0; refresh_attempts < 20; refresh_attempts++) {
            int nectar_x = (get_map_start() + 2 + rand() % 10) % map_width();
            int nectar_y = 1 + rand() % (map_height() - 2);
            if (get_current(nectar_x, nectar_y) == NULL) {
                add_nectar(nectar_x, nectar_y);
                break;
            }
        }
        return_value = GOT_OBJ;
    // 4. Else, check if the item is a valid heal or poison item
    //    4a. Handle this accordingly, updating necessary variables for the buzz struct
    //    4b. If consumable, remove the heal/poison item and set the return value variable to GOT_OBJ
    } else if (item && item->type == HEAL) {
        buzz.lives++;
        map_erase(buzz.loc_x, buzz.loc_y);
        for (int refresh_attempts = 0; refresh_attempts < 20; refresh_attempts++) {
            int heal_x = (get_map_start() + 2 + rand() % 10) % map_width();
            int heal_y = 1 + rand() % (map_height() - 2);
            if (get_current(heal_x, heal_y) == NULL) {
                add_heal(heal_x, heal_y);
                break;
            }
        }
        return_value = GOT_OBJ;

    } else if (item && item->type == POISON) {
        buzz.lives--;
        map_erase(buzz.loc_x, buzz.loc_y);
        for (int refresh_attempts = 0; refresh_attempts < 20; refresh_attempts++) {
            int poison_x = (get_map_start() + 2 + rand() % 10) % map_width();
            int poison_y = 1 + rand() % (map_height() - 2);
            if (get_current(poison_x, poison_y) == NULL) {
                add_poison(poison_x, poison_y);
                break;
            }
        }
        return_value = GOT_OBJ;

    } else if (item && item->type == GRAVITY_ORB) {
        map_erase(buzz.loc_x, buzz.loc_y);
        buzz.gravity_timer = GRAVITY_DURATION_FRAMES;
        buzz.gravity_skip_autofall = 1;
        for (int refresh_attempts = 0; refresh_attempts < 20; refresh_attempts++) {
            int gravity_orb_x = (get_map_start() + 2 + rand() % 10) % map_width();
            int gravity_orb_y = 1 + rand() % (map_height() - 2);
            if (get_current(gravity_orb_x, gravity_orb_y) == NULL) {
                add_gravity_orb(gravity_orb_x, gravity_orb_y);
                break;
            }
        }
        return_value = GOT_OBJ;
    } else if (item && item->type == SPIDER) {
        apply_spider_hit();
    } else if (item && item->type == SPIDERWEB) {
        apply_web_hit();
    }
    
    return return_value;
    // 5. Erase the "old" version of your character based on previous location and return the return value variable
    //    Note that erasing the old version does not need to strictly happen here; it can be done elsewhere instead
}

/**
 * Update the game state based on the user action. For example, if the user
 * requests GO_UP, then this function should determine if that is possible by
 * consulting the map, and update buzz's position accordingly.
 */
int update_game(int action, const GameInputs* in) // updates the game with all changes
{
    // TODO (done): Implement
    // 1. Append a new random map panel to keep the scrolling map populated
    //    1a. Do this only if necessary, hint: use diff_map_start_end()
    //    1b. Consider also that you may want to respawn items that go out of frame
    //    as we scroll, depending on your desired game feel

    if (diff_map_start_end() < 20) {
        // all functionality in append_random_panel()

        // respawn a nectar item near the edge of the map
        // respawn a heal item near the edge of the map
        // respawn a poison item near the edge of the map
        append_random_panel();
    }

    if (action == GO_LEFT) {
        if (scroll_period < 20) scroll_period++;
        buzz.facing = 0;
        return NO_RESULT;
    }
    if (action == GO_RIGHT) {
        if (scroll_period > 2) scroll_period--;
        buzz.facing = 0;
        return NO_RESULT;
    }

    // scroll the map automatically
    scroll_counter++;

    if (scroll_counter >= scroll_period) {
        increment_map_start();
        scroll_counter = 0;
        // if map has scrolled past buzz, push buzz forward to stay on screen
        MapItem* curr = get_current(buzz.loc_x, buzz.loc_y);
        if (!curr || curr->walkable) {
            int next_x = (buzz.loc_x + 1) % map_width();
            MapItem* next = get_current(next_x, buzz.loc_y);
            if (!next || next->walkable) {
                buzz.loc_x = next_x;
                buzz.facing = 0;
                buzz.score += 1;
                get_object();
            }
        }
    }

    int recenter_period = scroll_period / 2;
    if (recenter_period < 1) {
        recenter_period = 1;
    }
    
    int map_w = map_width();
    int start_x = get_map_start();
    int relative_x = ((buzz.loc_x - start_x) % map_w + map_w) % map_w;

    if (relative_x < 5) {
        int next_x = (buzz.loc_x + 1) % map_w;
        MapItem* next = get_current(next_x, buzz.loc_y);
        if (!next || next->walkable) {
            recenter_counter++;
            if (recenter_counter >= recenter_period) {
                recenter_counter = 0;
                buzz.loc_x = next_x;
                buzz.facing = 0;
                buzz.score += 1;
                get_object();
                if (buzz.lives <= 0) {
                    return GAME_OVER;
                }
            }
        } else {
            recenter_counter = 0;
        }
    } else {
        recenter_counter = 0;
    }

    //    You can do game over checks here as well depending on your design choices
    if (buzz.lives <= 0) return GAME_OVER;
    if (buzz.score >= win_target) return WIN;

    // 2. Update the previous buzz position to the current position
    buzz.loc_x_prev = buzz.loc_x;
    buzz.loc_y_prev = buzz.loc_y;

    // 3. Check if action is to go up
    if (action == GO_UP) {
        //      3a. Get item north of the current buzz position
        MapItem* north = get_north(buzz.loc_x, buzz.loc_y);
        //      3b. Update the current buzz position upwards
        buzz.loc_y -= 1;

        //      3c. Check if the item exists and item is walkable
        if (buzz.loc_y < 0 || (north && !north->walkable)) {
            //          2c1. Otherwise, update buzz position back to its original position
            //               and return no result.
            buzz.loc_y = buzz.loc_y_prev;
            return NO_RESULT;
        }
        //      3d. Check if the buzz gets an object by calling another function
        get_object();
        if (buzz.lives <= 0) return GAME_OVER;
        buzz.facing = 1;
        //      3e. Finally, return moved since the buzz has moved
        return MOVED;

    // 4. Else check if action is to go left, right, and down
    //    NOTE: Repeat same general steps as in go up 
    } else if (action == GO_DOWN) {
        if (buzz.gravity_timer > 0) {
            return NO_RESULT;
        }
        return try_buzz_step_down();
    // 5. Else check for other actions (like button presses) and handle accordingly  
    } else if (action == CENTER_PRESSED) {
        buzz.facing = 0;
        if (buzz.attack_energy >= 1) {
            int spawn_x = (buzz.loc_x + 1) % map_w;
            int spawn_y = buzz.loc_y;

            MapItem* front = get_current(spawn_x, spawn_y);
            buzz.attack_energy -= 1;

            if (!front) {
                add_stinger(spawn_x, spawn_y);
            } else if (!front->walkable) {
                map_erase(spawn_x, spawn_y);
                buzz.score += 5;
            } else {
                int second_spawn_x = (spawn_x + 1) % map_w;
                if (!get_current(second_spawn_x, spawn_y)) {
                    add_stinger(second_spawn_x, spawn_y);
                }
            }
        }
        return NO_RESULT;
    }

    if (buzz.gravity_timer == 0) {
        fall_countdown = 0;
    } else if (in && in->up) {
        fall_countdown = 0;
    } else if (buzz.gravity_timer > 0 && in) {
        if (buzz.gravity_skip_autofall) {
            buzz.gravity_skip_autofall = 0;
        } else {
            fall_countdown++;
            if (fall_countdown >= GRAVITY_FALL_RATE) {
                fall_countdown = 0;
                int step_result = try_buzz_step_down();
                if (step_result == GAME_OVER) return GAME_OVER;
                if (step_result == MOVED) return MOVED;
            }
        }
    }

    // NOTE: The map scrolls automatically. Each call to update_game should check
    // whether it is time to advance the map (call increment_map_start()) and
    // move buzz forward with it. You may use a cycle counter, a timer, or any
    // other approach to control the scroll rate relative to loop iterations. The 
    // purpose of this is so that it is possible to have movements within the game 
    // that are independent of the map scrolling.

    // If no action was given, then we simply return no result
    return NO_RESULT;
}


/**
 * This function is called once per iteration of the game loop to update the
 * positions of stingers on the map and handle their interactions with other items.
 */
void update_stingers() {
    // 1. Iterate over all visible map tiles
    for (int i  = 11; i >= 0; i--) {
        for (int j = 0; j < map_height(); j++) {
            int x = (get_map_start() + i) % map_width();
            MapItem* item = get_current(x, j);

            // 2. If there is a stinger, erase old stringer
            if (!item || item->type != STINGER) continue;
            map_erase(x, j);
            int next_x = (x + 1) % map_width();
            MapItem* next_item = get_current(next_x, j);
            // 3. Move stinger to the right if there's nothing there
            if (!next_item) {
                add_stinger(next_x, j);
            } else if (next_item->type == SPIDERWEB) {
                map_erase(next_x, j);
                add_stinger(next_x, j);
            } else if (next_item->type == SPIDER) {
                SpiderData* spider_item_data = (SpiderData*) next_item->data;
                if (spider_item_data) {
                    spider_item_data->hp -= 1;
                    if (spider_item_data->hp <= 0) {
                        map_erase(next_x, j);
                        buzz.score += 5;
                    }
                }
            } else if (!next_item->walkable) {
            // 4. If there's a non-walkable item to the right, destroy it and increment score
                map_erase(next_x, j);
                buzz.score += 5;
            }
        }
    }
}

/**
 * Entry point for frame drawing. This should be called once per iteration of
 * the game loop. This draws all tiles on the screen, followed by the status bars.
 */
void draw_game() {
    // Iterate over all visible map tiles
    map_erase(buzz.loc_x_prev, buzz.loc_y_prev); // Erase the buzz's previous position on the map
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 9; j++) {
            int x = (get_map_start() + i) % map_width();
            int y = j;

            // Compute u,v coordinates for drawing
            int u = i*11 + 3;
            int v = j*11 + 15;

            // If the current tile is the buzz's location, draw the buzz
            if (x == buzz.loc_x && y == buzz.loc_y) {
                draw_buzz_facing(u, v, buzz.facing);
                continue;
            }
            if (x == dog_x && y == dog_y) {
                draw_bulldog(u, v);
                continue;
            }

            // Figure out what to draw based on lighting level
            DrawFunc draw = NULL;

            // Get the current item at this tile and set the draw function accordingly
            MapItem* curr_item = get_current(x, y);
            draw = curr_item ? curr_item->draw : NULL;
            if (draw) {
                draw(u, v);
            }
            else {
                draw_nothing(u, v);
            }
        }
    }
    // Update the upper and lower status bars with current info
    draw_upper_status();
    draw_lower_status();
}

/**
 * Initialize the main world map with walls and other items.
 */
void init_main_map() {
    map_init();
    add_buzz(buzz.loc_x, buzz.loc_y);
    // Define the 4 panels that will be randomly appended to the map as it scrolls
    // You can modify these panels as you see fit, but make sure they maintain a walkable path
    // 1s represent walls and 0s represent empty space
    bool panels[4][MAP_PANEL_HEIGHT][MAP_PANEL_WIDTH] = 
    {
        {
            {1,1,1,1,1,1,1,0,0,1,1,1,1,1,1},
            {0,1,1,1,1,1,0,0,0,1,1,1,1,1,0},
            {0,0,1,1,1,0,0,0,0,0,1,1,1,1,0},
            {0,0,0,0,0,0,0,0,0,0,0,0,1,1,0},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
            {0,0,0,0,0,0,0,1,1,0,0,0,0,0,0},
            {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0},
            {0,0,0,1,1,1,1,1,1,1,1,0,0,0,0},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        },
        {
            {0,0,0,0,0,0,0,0,0,0,1,1,1,1,1},
            {0,0,0,0,0,0,0,0,0,0,1,1,1,1,1},
            {0,0,0,0,0,0,0,0,0,0,1,1,1,1,1},
            {1,1,1,1,1,0,0,0,0,0,1,1,1,1,1},
            {1,1,1,1,1,0,0,0,0,0,1,1,1,1,1},
            {1,1,1,1,1,0,0,0,0,0,1,1,1,1,1},
            {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0},
            {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0},
            {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0}
        },
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,1,1,1,1,1,1,1,0,0,0,0,0,0,1},
            {1,1,1,1,1,1,1,1,0,0,0,0,0,0,1},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,0,0}
        },
        {
            {1,1,1,1,1,0,0,0,0,0,1,1,1,1,1},
            {1,1,0,0,0,0,0,0,0,0,0,0,0,1,1},
            {1,0,0,0,0,0,0,1,0,0,0,0,0,0,1},
            {0,0,0,0,0,0,1,1,1,0,0,0,0,0,0},
            {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0},
            {0,0,0,0,0,0,1,1,1,0,0,0,0,0,0},
            {1,0,0,0,0,0,0,1,0,0,0,0,0,0,1},
            {1,1,0,0,0,0,0,0,0,0,0,0,0,1,1},
            {1,1,1,1,1,0,0,0,0,0,1,1,1,1,1}
        }
    };
    // 1. Add the panels to the map panels
    for (int i = 0; i < 4; i++) {
        add_map_panel(panels[i]);
    }
    // 2. TODO (done): Append two random panels to the map to start
    append_random_panel();
    append_random_panel();

    // 3. TODO (done): Add some heal, nectar, and poison items
    add_nectar(5, 4);
    add_nectar(10, 2);
    add_heal(8, 6);
    add_poison(3, 3);
    add_stinger(12, 5);
    add_gravity_orb(11, 3);

    print_map(); // Print the map to the console for testing

    init_bulldog_chase();
}