/**
 * @file    Example_Average.c
 * @brief   Averages five scores; average() hides an integer
 *          division that the debugger session in Chapter 14 finds
 * @author  박철원 (Cheolwon Park)
 * @date    2026-12-20
 */

#include <stdio.h>

#define N 5

int sum_scores(const int scores[], int n)
{
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum += scores[i];
    }
    return sum;
}

double average(const int scores[], int n)
{
    return sum_scores(scores, n) / n;    // bug: integer division
}

int main(void)
{
    int scores[N] = {70, 85, 90, 65, 98};
    double avg = average(scores, N);

    printf("average = %.2f\n", avg);
    return 0;
}
