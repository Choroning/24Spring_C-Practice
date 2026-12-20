/**
 * @file    Example_NullCrash.c
 * @brief   Looks up students by name and crashes when find()
 *          returns NULL for a name that is not in the list
 * @author  박철원 (Cheolwon Park)
 * @date    2026-12-20
 */

#include <stdio.h>
#include <string.h>

struct student {
    const char *name;
    int score;
};

const struct student *find(const struct student list[], int n,
                           const char *name)
{
    for (int i = 0; i < n; i++) {
        if (strcmp(list[i].name, name) == 0) {
            return &list[i];
        }
    }
    return NULL;                         // not found
}

void print_score(const struct student *s, const char *name)
{
    printf("%s: %d\n", name, s->score);  // crashes if s is NULL
}

int main(void)
{
    struct student list[] = {{"Kim", 90}, {"Lee", 75}, {"Park", 82}};
    const char *queries[] = {"Lee", "Choi"};

    for (int q = 0; q < 2; q++) {
        print_score(find(list, 3, queries[q]), queries[q]);
    }
    return 0;
}
