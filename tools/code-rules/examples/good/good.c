/* This code obeys the rules, but it is near their limits. The word goto is permitted in a comment. */

#include <lvgl.h>
#include <stdio.h>
#include <string.h>

/* A data table has no length limit. */
static const int table[] = {
    0,
    3,
    6,
    9,
    12,
    15,
    18,
    21,
    24,
    27,
    30,
    33,
    36,
    39,
    42,
    45,
    48,
    51,
    54,
    57,
    60,
    63,
    66,
    69,
    72,
    75,
    78,
    81,
    84,
    87,
    90,
    93,
    96,
    99,
    102,
    105,
    108,
    111,
    114,
    117,
    120,
    123,
    126,
    129,
    132,
    135,
    138,
    141,
    144,
    147,
    150,
    153,
    156,
    159,
    162,
    165,
    168,
    171,
    174,
    177,
    180,
    183,
    186,
    189,
    192,
    195,
    198,
    201,
    204,
    207,
    210,
    213,
    216,
    219,
    222,
    225,
    228,
    231,
    234,
    237,
};

/* Another file has a static function with this name. The two are not one function. */
static int helper(int value)
{
    return value + table[0];
}

int emp_example_other(int value);
int emp_example_60_lines(int value);
int emp_example_calls(int value);

/* 60 lines, from brace to brace. */
int emp_example_60_lines(int value)
{
    int sum = 0;
    sum += value * 2;
    sum += value * 3;
    sum += value * 4;
    sum += value * 5;
    sum += value * 6;
    sum += value * 7;
    sum += value * 8;
    sum += value * 9;
    sum += value * 10;
    sum += value * 11;
    sum += value * 12;
    sum += value * 13;
    sum += value * 14;
    sum += value * 15;
    sum += value * 16;
    sum += value * 17;
    sum += value * 18;
    sum += value * 19;
    sum += value * 20;
    sum += value * 21;
    sum += value * 22;
    sum += value * 23;
    sum += value * 24;
    sum += value * 25;
    sum += value * 26;
    sum += value * 27;
    sum += value * 28;
    sum += value * 29;
    sum += value * 30;
    sum += value * 31;
    sum += value * 32;
    sum += value * 33;
    sum += value * 34;
    sum += value * 35;
    sum += value * 36;
    sum += value * 37;
    sum += value * 38;
    sum += value * 39;
    sum += value * 40;
    sum += value * 41;
    sum += value * 42;
    sum += value * 43;
    sum += value * 44;
    sum += value * 45;
    sum += value * 46;
    sum += value * 47;
    sum += value * 48;
    sum += value * 49;
    sum += value * 50;
    sum += value * 51;
    sum += value * 52;
    sum += value * 53;
    sum += value * 54;
    sum += value * 55;
    sum += value * 56;
    sum += value * 57;
    return sum;
}

int emp_example_calls(int value)
{
    char text[8];
    (void)memset(text, 0, sizeof(text));
    (void)puts("goto");
    lv_tick_inc(1);
    return emp_example_other(helper(value)) + text[0];
}
