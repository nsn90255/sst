/* sst.c
   Copyright (C) 2026 H.V

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.

   Written by H.V.
*/
#define _GNU_SOURCE
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "raylib/include/raylib.h"
#define SEC 1000000
#include <unistd.h>
#include <time.h>
#define ABS(x) (x) > 0 ? x : -x

size_t counter = 0;
int sH = 0;
int sW = 0;

struct pulse
{
    int x;
    int y;
};
/* these represent finite signals such that values not 
 * in the array of pulses are zero. */
struct DiscreteSignal
{
    int elements;
    struct pulse *pulses;
    int miny;
    int maxy; };

struct DiscreteSignal *c;

/* 
 * take in two discrete signals -> return their discrete convolution
 * in 1d, for each output : 
 * y[k] = sum [of n from -inf to +inf] of x[n]h[k-n]
 * => the non-zero values of x control n 
 * (ie, if the first and last non zero elements of x are -l and +p,
 * then n belongs to [-l, ..., +p])
 * => the non-zero bounds of x, h are used for the number of elements of y
 * (ie, if the first and last non zero elements of h are -j and +t,
 * then y contains [length(-l -> p) + length(-j -> t) - 1] number of elements
 * => similarly, the bounds of x, h tell the bounds of y
 * the indices of which are 
 * y_start = x_start + h_start
 * y_end = x_end + h_end
 * h slides butt-first from the left into the stationary x
 *
 * example :
 * let a (x, y) : { (-1, 5), (0, 4), (1, 3), (2, 5) }
 * let b (x, y) : { (-4, 3), (-3, 2) }
 * let c = a * b be the discrete convolution of a and b
 * It follows that each element in c will be the sum of (4 + 2 - 1 =) 5 products
 * And the first and last non-zero values of c will be -5 and -1
 * y = { (-5, 15), (-4, 22), (-3, 17), (-2, 21), (-1, 10) }
 */
struct DiscreteSignal *discrete_convolution(
    struct DiscreteSignal x, struct DiscreteSignal h) 
{
    struct DiscreteSignal *y = malloc(sizeof(struct DiscreteSignal));
    y->elements = 0;

    const int y_start = x.pulses[0].x + h.pulses[0].x;
    const int y_end = x.pulses[x.elements - 1].x + h.pulses[h.elements - 1].x;
    const int max_y_elements = y_end - y_start + 1;
//    printf("y_start %d\ny_end %d\n", y_start, y_end);
//    printf("max_y_elements %d\n", max_y_elements);

    y->pulses = malloc(sizeof(struct pulse) * max_y_elements);
    y->miny = INT_MAX;
    y->maxy = INT_MIN;
    
    for (int k = 0; k < max_y_elements ; k++)
    {
        int sum = 0;
        // prevent out of bounds read for h and x
        for (int n = 0; n < x.elements && k-n >= 0; n++)
        {
            // the discrete convolution may attempt to access a zero value
            // not represented in the h array.
            int hval = 0;
            if (k-n < h.elements) {
                hval = h.pulses[k-n].y;
            }
            
            sum += x.pulses[n].y * hval;
        }
        y->pulses[k] = (struct pulse){y_start + k, sum};
        y->elements += 1;
        if (sum < y->miny) {
            y->miny = sum;
        } else if (sum > y->maxy) {
            y->maxy = sum;
        }
        //printf("k = %d, y = %d\n", k, y->pulses[k].y);
    }
    return y;
}
struct Position
{
    int x;
    int y;
};
enum direction
{
    UP,
    DOWN,
    LEFT,
    RIGHT
};
void move(enum direction dir, struct Position *origin)
{
    switch (dir)
    {
        case UP :
            (origin->y - 10 < 0) ? (origin->y = 0) : (origin->y -= 10);
            break;
        case DOWN :
            (origin->y + 10 > sH) ? (origin->y = sH) : (origin->y += 10);
            break;
        case LEFT :
            (origin->x - 10 < 0) ? (origin->x = 0) : (origin->x -= 10);
            break;
        default :
            (origin->x + 10 > sW) ? (origin->x = sW) : (origin->x += 10);
            break;
    }
}
//void decrease_posy(int *posy)
//{
// (*posy - 10 < 0) ? (*posy = 0) : (*posy -= 10);   
//}
//void increase_posy(int *posy)
//{
//    (*posy + 10 > sH) ? (*posy = sH) : (*posy += 10);
//}
//void decrease_posx(int *posx)
//{
//    (*posx - 10 < 0) ? (*posx = 0) : (*posx -= 10);
//}
//void increase_posx(int *posx)
//{
//    (*posx + 10 > sW) ? (*posx = sW) : (*posx += 10);
//}
struct Position get_centre
    (const int minx, const int maxx,
     const int miny, const int maxy)
{
    double ratiox = (double)ABS(minx) / (double)(ABS(minx) + maxx);
    if (ratiox > 1.0) ratiox = 1.0;
    double ratioy = (double)ABS(miny) / (double)(ABS(miny) + maxy);
    if (ratioy > 1.0) ratioy = 0.0;
    //printf("ratiox %f, ratioy %f\n", ratiox, ratioy);
    // 1.0 - ratioy since the top of the screen is 0 and the bottom is sH
    struct Position centre = {sW * ratiox, sH * (1.0 - ratioy)};
    return centre;
}
void draw_signal
    (struct Position origin,
     const int ticks_on_screen,
     const int minx, const int maxx,
     bool *drawn_pulses)
{
    // girth of each pulse
    const int girth = 0.8 * (sW / ticks_on_screen);
    // iterator for the pulses
    int j = 0;
    // from the start to the end of the finite discrete signal draw the pulses
    for (int i = minx; i <= maxx; i++, j++)
    {
        // draw pulses one by one
        // if first pulse, or previous pulse has been fully erected...
        // otherwise, don't draw anything yet
        if (j == 0 || *(drawn_pulses + j - 1) == true) {
            const int xanchor = origin.x + i * (sW / ticks_on_screen) - girth / 2;
            const int yanchor = origin.y - c->pulses[j].y * (sH / ticks_on_screen);
            const int pulse_len = origin.y - yanchor;
            // if it's already been erected, just do a rectangle
            if (*(drawn_pulses + j)) {
                DrawRectangle(xanchor, yanchor, girth, pulse_len, BLUE);
            // otherwise, erect it frame by frame
            } else {
                // draw increasingly long rectangles until the whole pulse is covered
                const int speed = 1.5 * 60;
                // (pulse_len / speed) increase per frame
                // (counter % speed) iterator
                const int frac_pulse_len = (pulse_len / speed) * (counter % speed);
                const int frac_yanchor = yanchor + pulse_len - frac_pulse_len;
                DrawRectangle(xanchor, frac_yanchor, girth, frac_pulse_len, BLUE);
                // update array such that it's not erected more than once
                if (counter % speed == 0)
                    *(drawn_pulses + j) = true;
            }
        }
    }
}
void draw_graph
    (struct Position origin,
     const int ticks_on_screen)
{
    // number of ticks on screen
    //const int ticks_on_screen = tick_multiplier * 10;
    // girth of the lines making up the axises
    const int girth = 4;
    // length of the ticks along the axises
    const int ticklen = 20;
    // x axis
    DrawRectangle(0, origin.y - girth / 2, sW, girth, BLACK);
    // y axis
    DrawRectangle(origin.x - girth / 2, 0, girth, sH, BLACK);

    // draw ticks along the x axis
    // origin to right side
    int j = 0;
    for (int i = origin.x - girth / 2; i < sW; i += sW / ticks_on_screen, j++)
    {
        DrawRectangle(i, origin.y - ticklen / 2, girth, ticklen, BLACK);
        DrawText(TextFormat("%d", j), i, origin.y-ticklen/2 + 20, 20, BLACK);
    }
    // origin to left side
    j = 0;
    for (int i = origin.x - girth / 2; i > 0; i -= sW / ticks_on_screen, j--)
    {
        DrawRectangle(i, origin.y - ticklen / 2, girth, ticklen, BLACK);
        DrawText(TextFormat("%d", j), i, origin.y-ticklen/2 + 20, 20, BLACK);
    }
    // draw ticks along the y axis
    // origin down
    j = 0;
    for (int i = origin.y - girth / 2; i < sH; i += sH / ticks_on_screen, j--)
    {
        DrawRectangle(origin.x - ticklen / 2, i, ticklen, girth, BLACK);
        if (j != 0)
            DrawText(TextFormat("%d", j), origin.x - ticklen / 2 - 20, i, 20, BLACK);
    }
    // origin up
    j = 0;
    for (int i = origin.y - girth / 2; i > 0; i -= sH / ticks_on_screen, j++)
    {
        DrawRectangle(origin.x - ticklen / 2, i, ticklen, girth, BLACK);
        if (j != 0)
            DrawText(TextFormat("%d", j), origin.x - ticklen / 2 - 20, i, 20, BLACK);
    }
}
void zoom(const bool increase, int *tick_multiplier)
{
    if (increase) {
        *tick_multiplier += 1;
    } else if (*tick_multiplier - 1 >= 1) {
        *tick_multiplier -= 1;
    }
}
int get_ticks(const int tick_multiplier)
{
    int min = 0;
    if (c->miny <= 0 && c->maxy <= 0) {
        min = -c->miny;
    } else if (c->miny <= 0 && c->maxy >= 0) {
        min = -c->miny + c->maxy;
    } else {
        min = c->maxy;
    }

    return min * tick_multiplier;
}
void start_graphics()
{
    // Window initialization
    const int monitor = GetCurrentMonitor();
    InitWindow(800, 600, "Plotter");
    ToggleFullscreen();
    sW = GetMonitorWidth(monitor);
    sH = GetMonitorHeight(monitor);
    printf("monitor : %d\nsW : %d\nsH : %d\n", monitor, sW, sH);
    SetTargetFPS(60);

    const int minx = c->pulses[0].x;
    const int maxx = c->pulses[c->elements - 1].x;
    printf("sanity check; minx %d; maxx %d; miny %d, maxy %d\n", minx, maxx, c->miny, c->maxy);
    const struct Position default_centre = get_centre(minx, maxx, c->miny, c->maxy);
    printf("centre : x is %d, y is %d\n", default_centre.x, default_centre.y);
    struct Position origin = default_centre;
    int tick_multiplier = 1;
    bool *drawn_pulses = calloc(c->elements, sizeof(bool));

    // loop
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {
        const int ticks_on_screen = get_ticks(tick_multiplier);
        counter++;
        if (IsKeyDown(KEY_R)) {
            origin = default_centre;
            tick_multiplier = 1;
            for (int i = 0; i < c->elements; i++)
            {
                *(drawn_pulses + i) = false;
            }
        }
        if (IsKeyDown(KEY_W)) move((enum direction)UP, &origin);
        if (IsKeyDown(KEY_S)) move((enum direction)DOWN, &origin);
        if (IsKeyDown(KEY_A)) move((enum direction)LEFT, &origin);
        if (IsKeyDown(KEY_D)) move((enum direction)RIGHT, &origin);
        if (IsKeyDown(KEY_M) && counter % 30 == 0) zoom(true, &tick_multiplier);
        if (IsKeyDown(KEY_L) && counter % 30 == 0) zoom(false, &tick_multiplier);

        BeginDrawing();

            ClearBackground(RAYWHITE);
            DrawText("Press 'R' to reset origin\nHold 'L' / 'M' to zoom in and out", 0, 0, 20, BLACK);
            draw_signal(origin, ticks_on_screen, minx, maxx, drawn_pulses);
            draw_graph(origin, ticks_on_screen);

        EndDrawing();
    }
    free(drawn_pulses);
    CloseWindow();
}
int main(void)
{
    struct pulse _a[] = { {-1, 5}, {0, 4}, {1, 3}, {2, 5} };
    struct pulse _b[] = { {-4, 3}, {-3, 2} };
    struct DiscreteSignal a = {4, _a, 3, 5};
    struct DiscreteSignal b = {2, _b, 2, 3};

    c = discrete_convolution(a, b);

    printf("c elements : %d\n", c->elements);
    for (int i = 0; i < c->elements; i++)
    {
        printf("x = %d, y = %d\n", c->pulses[i].x, c->pulses[i].y);
    }
    start_graphics();
    free(c->pulses);
    free(c);    
    return 0;
}
