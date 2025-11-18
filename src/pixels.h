#ifndef PIXELS_H_
#define PIXELS_H_

#include <stdio.h>

// 2.3
#define ARRAY_COUNT(X) (sizeof(X) / sizeof(*(X)))

typedef struct
{
    uint8_t x;
    uint8_t y;
} pixel_coor;

pixel_coor char_0_pixels[] = {
    {1, 0},
    {2, 0},
    {0, -1},
    {0, -2},
    {0, -3},
    {0, -4},
    {1, -5},
    {2, -5},
    {3, -1},
    {3, -2},
    {3, -3},
    {3, -4},
    {1, -2},
    {2, -3}};

pixel_coor char_1_pixels[] = {
    {1, -1},
    {2, 0},
    {2, -1},
    {2, -2},
    {2, -3},
    {2, -4},
    {2, -5}};

pixel_coor char_2_pixels[] = {
    {1, 0},
    {2, 0},
    {0, -1},
    {3, -1},
    {3, -2},
    {2, -3},
    {1, -3},
    {0, -4},
    {0, -5},
    {1, -5},
    {2, -5},
    {3, -5}};

pixel_coor char_3_pixels[] = {
    {0, 0},
    {1, 0},
    {2, 0},
    {3, -1},
    {0, -2},
    {1, -2},
    {2, -2},
    {3, -3},
    {3, -4},
    {0, -5},
    {1, -5},
    {2, -5}};

pixel_coor char_4_pixels[] = {
    {0, 0},
    {3, 0},
    {0, -1},
    {3, -1},
    {0, -2},
    {3, -2},
    {0, -3},
    {1, -3},
    {2, -3},
    {3, -3},
    {3, -4},
    {3, -5}};

pixel_coor char_5_pixels[] = {
    {0, 0},
    {1, 0},
    {2, 0},
    {3, 0},
    {0, -1},
    {0, -2},
    {1, -2},
    {2, -2},
    {3, -3},
    {3, -4},
    {0, -5},
    {1, -5},
    {2, -5}};

pixel_coor char_6_pixels[] = {
    {1, 0},
    {2, 0},
    {3, 0},
    {0, -1},
    {0, -2},
    {1, -2},
    {2, -2},
    {0, -3},
    {3, -3},
    {0, -4},
    {3, -4},
    {1, -5},
    {2, -5}};

pixel_coor char_7_pixels[] = {
    {0, 0},
    {1, 0},
    {2, 0},
    {3, 0},
    {3, -1},
    {2, -2},
    {1, -3},
    {1, -4},
    {1, -5}};

pixel_coor char_8_pixels[] = {
    {1, 0},
    {2, 0},
    {0, -1},
    {3, -1},
    {1, -2},
    {2, -2},
    {0, -3},
    {3, -3},
    {0, -4},
    {3, -4},
    {1, -5},
    {2, -5}};

pixel_coor char_9_pixels[] = {
    {1, 0},
    {2, 0},
    {0, -1},
    {0, -2},
    {1, -3},
    {2, -3},
    {3, -1},
    {3, -2},
    {3, -3},
    {3, -4},
    {3, -5},
};

pixel_coor q_letter_pixels[] = {
    {1, 0},
    {2, 0},
    {3, 0},
    {0, -1},
    {0, -2},
    {1, -3},
    {2, -3},
    {3, -1},
    {3, -2},
    {3, -3},
    {3, -4},
    {3, -5},
    {4, -4}};

pixel_coor b_letter_pixels[] = {
    {0, 0},
    {0, -1},
    {0, -2},
    {1, -2},
    {2, -2},
    {0, -3},
    {3, -3},
    {0, -4},
    {3, -4},
    {0, -5},
    {1, -5},
    {2, -5},
};

pixel_coor d_letter_pixels[] = {
    {3, 0},
    {3, -1},
    {3, -2},
    {2, -2},
    {1, -2},
    {0, -3},
    {3, -3},
    {0, -4},
    {3, -4},
    {1, -5},
    {2, -5}};

pixel_coor p_letter_pixels[] = {
    {1, 0},
    {2, 0},
    {0, -1},
    {3, -1},
    {0, -2},
    {3, -2},
    {0, -3},
    {1, -3},
    {2, -3},
    {0, -4},
    {0, -5},
};

const int char_0_pixels_len = ARRAY_COUNT(char_0_pixels);
const int char_1_pixels_len = ARRAY_COUNT(char_1_pixels);
const int char_2_pixels_len = ARRAY_COUNT(char_2_pixels);
const int char_3_pixels_len = ARRAY_COUNT(char_3_pixels);
const int char_4_pixels_len = ARRAY_COUNT(char_4_pixels);
const int char_5_pixels_len = ARRAY_COUNT(char_5_pixels);
const int char_6_pixels_len = ARRAY_COUNT(char_6_pixels);
const int char_7_pixels_len = ARRAY_COUNT(char_7_pixels);
const int char_8_pixels_len = ARRAY_COUNT(char_8_pixels);
const int char_9_pixels_len = ARRAY_COUNT(char_9_pixels);

const int q_letter_len = ARRAY_COUNT(q_letter_pixels);
const int d_letter_len = ARRAY_COUNT(d_letter_pixels);
const int b_letter_len = ARRAY_COUNT(b_letter_pixels);
const int p_letter_len = ARRAY_COUNT(p_letter_pixels);

#endif