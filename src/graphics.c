// ============================================
// The Graphics class file
//
// Copyright 2026 Georgia Tech. All rights reserved.
// The materials provided by the instructor in this course are for
// the use of the students currently enrolled in the course.
// Copyrighted course materials may not be further disseminated.
// This file must NOT be made publicly available anywhere.
//==================================================================


#include "graphics.h"

void draw_nothing(int u, int v)
{
    uLCD_filled_rectangle(&myLCD, u, v, u+10, v+10, BLACK);
}

void draw_img(int u, int v, const char* img)
{
    int colors[11*11];
    for (int i = 0; i < 11*11; i++)
    {
        if (img[i] == 'R') colors[i] = RED;
        else if (img[i] == 'Y') colors[i] = YELLOW;
        else if (img[i] == 'G') colors[i] = GREEN;
        else if (img[i] == 'D') colors[i] = 0xD2691E;   // "Dirt"
        else if (img[i] == '5') colors[i] = LGREY;      // 50% grey
        else if (img[i] == '3') colors[i] = DGREY;
        else if (img[i] == 'W') colors[i] = WHITE;
        else if (img[i] == 'Z') colors[i] = BLACK;
        else if (img[i] == 'P') colors[i] = PURPLE;
        else colors[i] = BLACK;
    }
    uLCD_BLIT(&myLCD, u, v, 11, 11, colors);
    esp_rom_delay_us(250); // Recovery time!
}

// For each sprite, there is an array of 121 characters describing the color of each pixel of the tile where the sprite is drawn
// Characters describe colors according to draw_img
// Feel free to add more!
void draw_wall(int u, int v)
{
    uLCD_filled_rectangle(&myLCD, u, v, u+10, v+10, 0x8e8e8e8e);
}

void draw_nectar(int u, int v)
{
    // TODO (done): Implement
    // uLCD_filled_rectangle(&myLCD, u, v, u+10, v+10, YELLOW);
    char nectar_sprite[122] =
        "ZZDDDDZZZZZ"
        "ZDZZZDDZZZZ"
        "ZZZ55555ZZZ"
        "ZZ55YYY55ZZ"
        "ZZ5YYYYY5ZZ"
        "Z55YYYYY55Z"
        "Z5WYYYYYY5Z"
        "Z5WYYYYYY5Z"
        "ZZ5YYYYY5ZZ"
        "ZZZ55555ZZZ"
        "ZZZZZZZZZZZ";
    draw_img(u, v, nectar_sprite);
}

// TODO (done): Implement
// This is the only given sprite: it is intended to show how you can make one yourself
// Feel free to overwrite this one with your own buzz!

static const char BZZ_NEUT[122] =
    "ZZZZZZWZZZZ"
    "ZZZW5ZWWZZZ"
    "ZZZZW5Z5ZZZ"
    "ZZZZZWWWZZZ"
    "ZZZZYR3RZZZ"
    "ZZZYY333YZZ"
    "ZZY3YY3Y3YZ"
    "ZY3Z3YY3ZYZ"
    "Z3ZZ3Y3ZZ3Z"
    "ZZZ33333ZZZ"
    "ZZ3ZZZZ3ZZZ";

static const char BZZ_UP[122] =
    "ZZZ55WWWZZ3"
    "ZZWZZR3RZZY"
    "ZWZZ3333ZYZ"
    "5ZYYYY3YYZZ"
    "ZYZYYYYYZZZ"
    "YZZZYYYYZZZ"
    "3ZZZ3YY3ZZZ"
    "ZZZ333333ZZ"
    "ZZ33ZZZZZ3Z"
    "Z3ZZZZZZ3ZZ"
    "3ZZZZZZ3ZZZ";

static const char BZZ_DOWN[122] =
    "ZZ3ZZZZZZZZ"
    "ZZY3ZZZZWZZ"
    "ZZZY35WZWWZ"
    "3YZZYZW5Z5Z"
    "Z3YZ3YZWWWZ"
    "ZZ3YYYYR3RZ"
    "ZZZ3YYY333Z"
    "ZZZZYYYZ3ZZ"
    "ZZZZ3Y3ZZZZ"
    "ZZZ33333ZZZ"
    "ZZ3ZZZZ3ZZZ";

void draw_buzz_facing(int u, int v, int facing) {
    const char* sprite = BZZ_NEUT;
    if (facing == 1) {
        sprite = BZZ_UP;
    } else if (facing == 2) {
        sprite = BZZ_DOWN;
    }
    draw_img(u, v, sprite);
}

void draw_buzz(int u, int v) {
    draw_buzz_facing(u, v, 0);
}

void draw_heal(int u, int v)
{
    // TODO (done): Implement
    // uLCD_filled_rectangle(&myLCD, u, v, u+10, v+10, GREEN);
    char heal_sprite[122] = 
        "ZZZZZZZZZZZ"
        "ZZZZDDDZZZZ"
        "ZZZZDDDZZZZ"
        "ZZZ55555ZZZ"
        "ZZZ5ZZZ5ZZZ"
        "ZZ55RRR55ZZ"
        "ZZ5WRRRR5ZZ"
        "ZZ5WRRRR5ZZ"
        "ZZ5RRRRR5ZZ"
        "ZZZ55555ZZZ"
        "ZZZZZZZZZZZ";
    draw_img(u, v, heal_sprite);
}

void draw_poison(int u, int v)
{
    // TODO (done): Implement
    // uLCD_filled_rectangle(&myLCD, u, v, u+10, v+10, RED);
    char poison_sprite[122] =
        "ZZZZZZZZZZZ"
        "ZZZZDDDZZZZ"
        "ZZZGDDDGZZZ"
        "ZZZGGGGGZZZ"
        "ZZZZGGGZZZZ"
        "ZZZG333GZZZ"
        "ZZG33333GZZ"
        "ZZG3Z3Z3GZZ"
        "ZZGG333GGZZ"
        "ZZG3G3G3GZZ"
        "ZZZGGGGGZZZ";
    draw_img(u, v, poison_sprite);
}

void draw_stinger(int u, int v)
{
    // TODO (done): Implement
    // uLCD_filled_rectangle(&myLCD, u, v, u+10, v+10, PURPLE);
    char stinger_sprite[122] =
        "ZZZ33ZZZZZZ"
        "ZZ33D3ZZZZZ"
        "ZZ3YYD3ZZZZ"
        "Z33DYD3ZZZZ"
        "ZZ333DD3ZZZ"
        "ZZZZZ33D3ZZ"
        "ZZZZZZ33D3Z"
        "ZZZZZZZ3D3Z"
        "ZZZZZZZZ3D3"
        "ZZZZZZZZZ33"
        "ZZZZZZZZZZ3";
    draw_img(u, v, stinger_sprite);
}

void draw_spider(int u, int v)
{
    char spider_sprite[122] =
        "Z3ZZZZZZZ3Z"
        "Z33ZZZZZ33Z"
        "ZZ3333333ZZ"
        "ZZ3333333ZZ"
        "ZZZ33333ZZZ"
        "ZZZ3R3R3ZZZ"
        "ZZ3333333ZZ"
        "ZZ3Z3Z3Z3ZZ"
        "Z3ZZZZZZZ3Z"
        "Z3ZZZZZZZ3Z"
        "ZZZZZZZZZZZ";
    draw_img(u, v, spider_sprite);
}

void draw_spiderweb(int u, int v)
{
    char web_sprite[122] =
        "ZZ3ZZZZZZ3Z"
        "35ZZZZZZZZ5"
        "Z333Z3Z3Z3Z"
        "ZZ5Z53353ZZ"
        "Z333Z5333ZZ"
        "Z3Z53Z3Z53Z"
        "ZZ3Z5Z533ZZ"
        "Z3353335ZZZ"
        "Z53Z33Z355Z"
        "53ZZ3ZZZZZ3"
        "ZZ3ZZZZZZ3Z";
    draw_img(u, v, web_sprite);
}

void draw_bulldog(int u, int v)
{
    char dog_sprite[122] =
        "ZZZZZZZZZZZ"
        "ZZZZWWWWWZZ"
        "ZZZWW3W3WZZ"
        "ZZWWWWWWWWZ"
        "ZZWWWZWZWWZ"
        "ZZRWZZZZZZZ"
        "ZRRWWZWZWZZ"
        "ZRRRWWWWWWZ"
        "ZRRRRRRRRZZ"
        "ZZRRRRRRRZZ"
        "ZZWZWZWZWZZ";
    draw_img(u, v, dog_sprite);
}

void draw_gravity_orb(int u, int v)
{
    char gravity_orb_sprite[122] =
        "ZZZZPWPZZZZ"
        "ZZPPZWZPPZZ"
        "ZPZZ5W5ZZPZ"
        "ZPZ5PPP5ZPZ"
        "PZ5PP3PP5ZP"
        "WWWP333PWWW"
        "PZ5PP3PP5ZP"
        "ZPZ5PPP5ZPZ"
        "ZPZZ5W5ZZPZ"
        "ZZPPZWZPPZZ"
        "ZZZZPWPZZZZ";
    draw_img(u, v, gravity_orb_sprite);
}

/**
 * Draw the upper status bar.
 */
void draw_upper_status()
{
    uLCD_line(&myLCD, 0, 9, 127, 9, GREEN);
}

/**
 * Draw the lower status bar.
 */
void draw_lower_status()
{
    uLCD_line(&myLCD, 0, 118, 127, 118, GREEN);
}