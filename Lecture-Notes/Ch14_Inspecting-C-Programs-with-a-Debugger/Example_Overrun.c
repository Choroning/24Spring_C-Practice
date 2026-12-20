/**
 * @file    Example_Overrun.c
 * @brief   An off-by-one loop writes past data[3] and silently
 *          changes the neighboring member count
 * @author  박철원 (Cheolwon Park)
 * @date    2026-12-20
 */

#include <stdio.h>

struct buffer {
    int data[4];
    int count;
};

void fill(struct buffer *b, int n)
{
    for (int i = 0; i <= n; i++) {       // bug: should be i < n
        b->data[i] = i * 10;
    }
}

int main(void)
{
    struct buffer b = {{0}, 4};

    fill(&b, 4);
    printf("count = %d\n", b.count);
    return 0;
}
