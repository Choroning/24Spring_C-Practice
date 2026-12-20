/**
 * @file    Example_CopyOverflow.c
 * @brief   strcpy into an 8-byte array overflows the stack buffer
 *          when the name is longer than 7 characters
 * @author  박철원 (Cheolwon Park)
 * @date    2026-12-20
 */

#include <stdio.h>
#include <string.h>

void greet(const char *name)
{
    char buf[8];

    strcpy(buf, name);                   // no size check
    printf("hello, %s\n", buf);
}

int main(void)
{
    greet("Kim");
    greet("Christopher");
    return 0;
}
