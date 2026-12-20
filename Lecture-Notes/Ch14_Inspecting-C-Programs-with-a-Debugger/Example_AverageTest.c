/**
 * @file    Example_AverageTest.c
 * @brief   Regression tests for average(); building with
 *          -DUSE_INT_DIVISION restores the bug of Example_Average.c
 * @author  박철원 (Cheolwon Park)
 * @date    2026-12-20
 */

#include <assert.h>
#include <math.h>
#include <stdio.h>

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
#ifdef USE_INT_DIVISION
    return sum_scores(scores, n) / n;            // the old bug
#else
    return (double)sum_scores(scores, n) / n;    // the fix
#endif
}

static int near(double x, double y)
{
    return fabs(x - y) < 1e-9;
}

int main(void)
{
    const int five[] = {70, 85, 90, 65, 98};
    const int one[] = {100};
    const int two[] = {1, 2};

    assert(near(average(one, 1), 100.0));     // a single score
    assert(near(average(two, 2), 1.5));       // needs a fraction
    assert(near(average(five, 5), 81.6));     // the failing input

    printf("all tests passed\n");
    return 0;
}
