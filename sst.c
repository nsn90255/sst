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
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "raylib/include/raylib.h"
#define SEC 1000000
#include <unistd.h>
#define ABS(x) (x) > 0 ? x : -x

struct pulse
{
    int x;
    int y;
};
/* these represent finite signals such that values not 
 * in the array of pulses are zero. */
struct DiscreteSignal
{
    size_t elements;
    struct pulse *pulses;
    int miny;
    int maxy;
};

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
    printf("y_start %d\ny_end %d\n", y_start, y_end);
    printf("max_y_elements %d\n", max_y_elements);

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
    int z;
};
void decrease_posy(int *posy)
{
    (*posy - 10 < 0) ? (*posy = 0) : (*posy -= 10);
}
void increase_posy(int *posy, int sHeight)
{
    (*posy + 10 > sHeight) ? (*posy = sHeight) : (*posy += 10);
}
void decrease_posx(int *posx)
{
    (*posx - 10 < 0) ? (*posx = 0) : (*posx -= 10);
}
void increase_posx(int *posx, int sWidth)
{
    (*posx + 10 > sWidth) ? (*posx = sWidth) : (*posx += 10);
}
struct Position get_centre
    (const int sW, const int sH,
     const int minx, const int maxx,
     const int miny, const int maxy)
{
    double ratiox = (double)ABS(minx) / (double)(ABS(minx) + maxx);
    if (ratiox > 1.0) ratiox = 1.0;
    double ratioy = (double)ABS(miny) / (double)(ABS(miny) + maxy);
    if (ratioy > 1.0) ratioy = 0.0;
    printf("ratiox %f, ratioy %f\n", ratiox, ratioy);
    // 1.0 - ratioy since the top of the screen is 0 and the bottom is sH
    struct Position centre = {sW * ratiox, sH * (1.0 - ratioy), 0};
    return centre;
}
void draw_signal
    (const int sW, const int sH,
     struct Position origin,
     const int tick_multiplier,
     const int minx, const int maxx)
{
    const int ticks_on_screen = tick_multiplier * 10;
    const int girth = 0.8 * (sW / ticks_on_screen);
    printf("girth : %d\n", girth);
    int j = 0;
    for (int i = minx; i <= maxx; i++, j++)
    {
        const int xanchor = origin.x + i * (sW / ticks_on_screen) - girth / 2;
        const int yanchor = origin.y - c->pulses[j].y * (sH / ticks_on_screen);
        const int pulse_len = origin.y - yanchor;
        //const int pulse_len = 40;
        DrawRectangle(xanchor, yanchor, girth, pulse_len, BLUE);
        printf("for i = %d, xanchor = %d, yanchor = %d\n", i, xanchor, yanchor);
    }
}
void draw_graph
    (const int sW, const int sH,
     struct Position origin,
     const int tick_multiplier)
//     const int minx, const int maxx,
//     const int miny, const int maxy)
{
    // number of ticks on screen
    const int ticks_on_screen = tick_multiplier * 10;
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
void start_graphics()
{
    // Initialization
    const int monitor = GetCurrentMonitor();
    InitWindow(800, 600, "Plotter");
    //SetWindowSize(sWidth, sHeight);
    ToggleFullscreen();
    const int sWidth  = GetMonitorWidth(monitor);
    const int sHeight = GetMonitorHeight(monitor);
    printf("monitor : %d\nsw : %d\nsh : %d\n", monitor, sWidth, sHeight);
    SetTargetFPS(60);

    const int minx = c->pulses[0].x;
    const int maxx = c->pulses[c->elements - 1].x;
    printf("sanity check; minx %d; maxx %d; miny %d, maxy %d\n", minx, maxx, c->miny, c->maxy);
    const struct Position default_centre = get_centre(sWidth, sHeight, minx, maxx, c->miny, c->maxy);
    printf("centre : x is %d, y is %d\n", default_centre.x, default_centre.y);
    struct Position origin = default_centre;
    int tick_multiplier = 1;
    size_t counter = 0;
    
    // Main game loop
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {
        counter++;
        // logic
        // origin position
        if (IsKeyDown(KEY_R)) {
            origin = default_centre;
            tick_multiplier = 1;
        }
        if (IsKeyDown(KEY_W)) decrease_posy(&origin.y);
        if (IsKeyDown(KEY_S)) increase_posy(&origin.y, sHeight);
        if (IsKeyDown(KEY_A)) decrease_posx(&origin.x);
        if (IsKeyDown(KEY_D)) increase_posx(&origin.x, sWidth);
        if (IsKeyDown(KEY_M) && counter % 30 == 0) zoom(true, &tick_multiplier);
        if (IsKeyDown(KEY_L) && counter % 30 == 0) zoom(false, &tick_multiplier);

        // Draw
        BeginDrawing();

            ClearBackground(RAYWHITE);
            DrawText("Press 'R' to reset origin\nHold 'L' / 'M' to zoom in and out", 0, 0, 20, BLACK);
            draw_signal(sWidth, sHeight, origin, tick_multiplier, minx, maxx);
            draw_graph(sWidth, sHeight, origin, tick_multiplier);////, minx, maxx, c->miny, c->maxy);

        EndDrawing();
    }

    CloseWindow();

    return;
}
int main(void)
{
    struct pulse _a[] = { {-1, 5}, {0, 4}, {1, 3}, {2, 5} };
    struct pulse _b[] = { {-4, 3}, {-3, 2} };
    struct DiscreteSignal a = {4, _a, 3, 5};
    struct DiscreteSignal b = {2, _b, 2, 3};

    c = discrete_convolution(a, b);

    printf("c elements : %ld\n", c->elements);
    for (size_t i = 0; i < c->elements; i++)
    {
        printf("x = %d, y = %d\n", c->pulses[i].x, c->pulses[i].y);
    }
    start_graphics();
    free(c->pulses);
    free(c);    
    return 0;
}
