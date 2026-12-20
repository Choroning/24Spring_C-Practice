# Chapter 14 — Inspecting C Programs with a Debugger

[Repository Guide](../../README.md) | [English](Concepts_Lecture.md) | [한국어](Concepts_Lecture.ko.md)

> **Last Updated:** 2026-12-20

> **Learning Objectives:**
> 1. Explain how debug information and the optimization level affect debugging, and choose build options for debugging
> 2. Stop execution where you want and follow it with breakpoints, conditional breakpoints, and stepping commands
> 3. Check the state of a stopped program by inspecting variables, expressions, arrays, memory, and the call stack
> 4. Find the cause of crashes and of values that change silently with a debugger, watchpoints, and sanitizers
> 5. Map LLDB commands, GDB commands, and the features of IDE debuggers to one another
> 6. Confirm a fix with a small input that reproduces the bug and a regression test

---

## Table of Contents

- [1. Role of a Debugger and Preparation](#1-role-of-a-debugger-and-preparation)
  - [1.1 What a Debugger Does](#11-what-a-debugger-does)
  - [1.2 Debug Information and Optimization Level](#12-debug-information-and-optimization-level)
  - [1.3 The First Example and the LLDB Command Form](#13-the-first-example-and-the-lldb-command-form)
- [2. Stopping and Following Execution](#2-stopping-and-following-execution)
  - [2.1 Breakpoints](#21-breakpoints)
  - [2.2 Stepping Line by Line](#22-stepping-line-by-line)
  - [2.3 Conditional Breakpoints](#23-conditional-breakpoints)
- [3. Inspecting Program State](#3-inspecting-program-state)
  - [3.1 Variables and Expressions](#31-variables-and-expressions)
  - [3.2 Arrays and Memory](#32-arrays-and-memory)
  - [3.3 The Call Stack and Frames](#33-the-call-stack-and-frames)
- [4. Finding the Cause of a Bug](#4-finding-the-cause-of-a-bug)
  - [4.1 Finding Where a Program Crashed](#41-finding-where-a-program-crashed)
  - [4.2 Finding the Write with a Watchpoint](#42-finding-the-write-with-a-watchpoint)
  - [4.3 Using Sanitizers Together](#43-using-sanitizers-together)
- [5. Other Debuggers and IDEs](#5-other-debuggers-and-ides)
  - [5.1 LLDB and GDB Commands](#51-lldb-and-gdb-commands)
  - [5.2 IDE Debuggers](#52-ide-debuggers)
- [6. Checking After the Fix](#6-checking-after-the-fix)
  - [6.1 Inputs That Reproduce a Bug](#61-inputs-that-reproduce-a-bug)
  - [6.2 Regression Tests](#62-regression-tests)
- [Concept Applications](#concept-applications)
- [Summary](#summary)
- [Self-Check Questions](#self-check-questions)
- [References](#references)

---

<br>

## 1. Role of a Debugger and Preparation

[Chapter 1, Section 3.4](../Ch01_Programming-and-C-Language/Concepts_Lecture.md#34-debugging) found an error in which the average of three scores printed as 81.00 instead of 81.67, by printing intermediate values with `printf`. This chapter finds the same kind of error with a **debugger** without changing the code, and then turns to errors that are hard to find with `printf`, such as crashes and out-of-bounds writes. The examples in this chapter were run on macOS arm64 with Apple clang 21 and LLDB. The addresses and process numbers in the output change from run to run.

### 1.1 What a Debugger Does

A debugger is a program that runs another program under its control. A debugger does three main things.

| Task | Content | Sections |
|:-----|:-----|:-----|
| Stop | Stops execution when a chosen line or function is reached, or when a chosen condition is true | Sections 2.1, 2.3, 4.2 |
| Follow | From the stopping point, runs line by line, stepping into functions or over them | Section 2.2 |
| Inspect | Prints the variables, expressions, memory, and call stack at the moment of the stop | Section 3 |

*Table 1. The three things a debugger does*

With `printf` debugging you decide in advance what to print, change the code, and compile again. With a debugger you decide what to look at while the program is stopped, and when the program crashes the debugger shows its state at the very moment of the crash (Section 4.1). On the other hand, for an error that appears only after many iterations, it is faster to narrow the range first with a conditional breakpoint (Section 2.3) or with `printf`. The two methods do not replace each other; they are used together.

This chapter uses the command-line debugger **LLDB**. LLDB is the debugger of the LLVM project and the default debugger in Xcode on macOS [1]. It differs from **GDB**, which is widely used with gcc on Linux, only slightly in command names, and the concepts are the same; the LLDB project provides a map between the commands of the two debuggers [2]. Section 5.1 summarizes the mapping. The debuggers of Visual Studio and Visual Studio Code provide the same concepts through buttons and windows on screen (Section 5.2).

### 1.2 Debug Information and Optimization Level

> **Definition:** **Debug information.** Information that links positions in the machine code of an executable to the files, lines, and variable names of the source code. It is produced when the program is compiled with the `-g` option [3].

For a debugger to work in the terms of the source code, as in "stop at line 17" or "show the value of the variable `sum`", debug information is required. On Linux the debug information goes into the executable itself; on macOS, when compiling and linking are done in one command, it goes into a separate `.dSYM` directory created next to the executable (`average.dSYM` for this chapter's executable `average`), which LLDB finds and reads. In an executable compiled without debug information you can still set a breakpoint by function name, but the stopping point appears only as machine code and variables cannot be shown. The following is the result of compiling the example of Section 1.3 without `-g` and stopping in the function `sum_scores` (partly omitted). `frame variable` is the command that prints the variables of the current function (Section 3.1), and it prints nothing.

```text
(lldb) breakpoint set --name sum_scores
Breakpoint 1: where = average_nog`sum_scores, address = 0x00000001000004b0
(lldb) run
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
       frame #0: 0x00000001000004b0 average_nog`sum_scores
average_nog`sum_scores:
->  0x1000004b0 <+0>:  sub    sp, sp, #0x20
    0x1000004b4 <+4>:  str    x0, [sp, #0x18]
(lldb) frame variable
(lldb) continue
```

The optimization level also affects debugging. In optimized code, some declared variables may not exist at all, the flow of control may briefly move where you did not expect it, and some statements may not be executed [3]. This is because the compiler keeps variables only in registers or removes them, expands functions at their call sites (inlining), and computes in advance values that are known at compile time. The clang documentation explains that `-O0` produces the most debuggable code and that clang's debug information works best at `-O0` [4]. Building the same example in three ways and setting a breakpoint on `sum_scores` gives Table 2.

| Build | Options | Breakpoint on `sum_scores` | Inspecting variables |
|:-----|:-----|:-----|:-----|
| No debug information | `-O0` | Stops, but shows machine code | Not possible |
| For debugging | `-g -O0` | Stops at a source line | Possible |
| Optimized | `-g -O2` | Resolves to 2 locations but never stops during the run | Not possible because it never stops |

*Table 2. Debugging the same program built in three ways*

With `-O2`, `sum_scores` is inlined into `average`, so the breakpoint resolves to two locations: the original function and the inlined site. However, because the array that `main` passes is constant, the compiler computed the average 81.0 at compile time, and the machine code of `main` only passes that constant to `printf`. So neither location is executed, and the program simply ends. There is also an optimization level meant for debugging, `-Og`. The gcc documentation recommends `-Og` together with `-g` if you are not using some other optimization option [3], and the Makefiles that Stanford's CS107 provides all use `-g -Og` [5]. However, clang's `-Og` runs the same optimizations as `-O1` and only slightly improves the visibility of variables [4], so when this example was built with clang's `-g -Og`, the breakpoint again resolved to 2 locations and never stopped, as with `-O2`. Therefore all examples in this chapter are compiled with `-g -O0`, as follows.

```text
$ clang -std=c17 -Wall -Wextra -g -O0 Example_Average.c -o average
```

`-Wall -Wextra` are options that turn on common warnings ([Chapter 12, Section 9.1](../Ch12_File-IO-and-Program-Structure/Concepts_Lecture.md#91-compiler-options)). Fix all compiler warnings before you run the code [6]. A warning often already points to the location of a bug, as with an uninitialized variable (Self-Check Question 7). In Visual Studio you debug by building the project in the Debug configuration [7]. The MSVC options that correspond to `-g` and `-O0` are `/Zi` and `/Od` (Table 17 in Chapter 12, Section 9.1).

### 1.3 The First Example and the LLDB Command Form

The first example of this chapter, [Example_Average.c](Example_Average.c), computes the average of five scores. The correct average is (70 + 85 + 90 + 65 + 98) / 5 = 408 / 5 = 81.6, but the program prints `average = 81.00`. The following starts at line 9 of the file (lines 1-7 are the comment at the head of the file, and line 8 is blank). The line numbers in the debugger output are the line numbers of this file: line 17 is `sum += scores[i];` and line 24 is the `return` statement of `average`.

```c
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
```

LLDB commands have the following form [8].

```text
<noun> <verb> [-options [option-value]] [argument [argument...]]
```

The noun is the object to work on (`breakpoint`, `thread`, `frame`, `watchpoint`, `memory`, and so on), and the verb is the action (`set`, `list`, `delete`, `select`, and so on). LLDB matches command names by the shortest unique prefix, so `breakpoint set -n average` can be shortened to `br s -n average` [8]. Frequently used commands have aliases with the same names as in GDB (`b`, `s`, `n`, `finish`, `bt`) [8], [2]. This chapter mostly uses the long forms so that their meaning is visible, and Table 4 (Section 5.1) lists the short forms as well.

LLDB is an interactive tool that you start with `lldb ./average` and that takes one command at a time at the `(lldb)` prompt. You can also write the commands in advance and run them at once. `-o` gives a command to run after the executable is loaded, `-k` gives a command to run if the program crashes, and `--batch` quits LLDB after running those commands (`lldb --help`). The output in this chapter was obtained as follows.

```text
$ lldb --batch -o "breakpoint set --name average" -o run \
      -o "frame variable" ./average
```

---

<br>

## 2. Stopping and Following Execution

### 2.1 Breakpoints

> **Definition:** **Breakpoint.** A location at which the program stops whenever execution reaches it [9]. It is given by a function name or by a file and line number.

Set a breakpoint on the function `average` and run. `run` starts the program inside the debugger, and `frame variable` prints the parameters and local variables of the current function (partly omitted).

```text
(lldb) breakpoint set --name average
Breakpoint 1: where = average`average + 20 at Example_Average.c:24:23, address = 0x0000000100000528
(lldb) run
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
       frame #0: 0x0000000100000528 average`average(scores=0x000000016fdfe760, n=5) at Example_Average.c:24:23
-> 24       return sum_scores(scores, n) / n;    // bug: integer division
                              ^
(lldb) frame variable
(const int *) scores = 0x000000016fdfe760
(int) n = 5
```

The stop reason (`stop reason`) is breakpoint 1, and the `frame #0` line shows the function where execution stopped, its arguments, and the position (file:line:column). Line 24, marked by `->`, is the next line to execute and has not run yet. The `^` below it marks the part of that line that runs next, here the call to `sum_scores`. Since the parameter `n` is 5, `average` was called with the correct arguments.

You can set several breakpoints. `breakpoint list` lists the breakpoints, and `breakpoint delete 1` deletes breakpoint 1. To set one by file and line, write `breakpoint set --file Example_Average.c --line 17`, or in short `b Example_Average.c:17` [2].

### 2.2 Stepping Line by Line

After stopping, advance execution little by little with the commands in Table 3 [10], [2]. Harvard's CS50x also devotes separate debugging segments to following execution line by line (stepping through) and entering a function (stepping into) in Week 2, which covers arrays [11].

| LLDB (short form) | GDB | What it does |
|:-----|:-----|:-----|
| `step` (`s`) | `step` | Runs until control reaches a different source line. If that line calls a function that has debug information, stops at the first line inside the function |
| `next` (`n`) | `next` | Runs to the next line of the current function. Function calls in the line run to completion without stopping |
| `finish` | `finish` | Runs until the current function returns and prints the returned value |
| `continue` (`c`) | `continue` | Runs until the next breakpoint is reached or the program ends |

*Table 3. Commands that advance execution*

`step` does not enter a function that has no debug information [10]. So running `step` on a line that calls a library function such as `printf` does not stop inside that function. The following is the result of entering `sum_scores` with `step` from line 24 of Section 2.1, running `next` twice, and leaving with `finish` (partly omitted).

```text
(lldb) step
* thread #1, queue = 'com.apple.main-thread', stop reason = step in
       frame #0: 0x00000001000004bc average`sum_scores(scores=0x000000016fdfe760, n=5) at Example_Average.c:15:9
-> 15       int sum = 0;
                ^
(lldb) next
-> 16       for (int i = 0; i < n; i++) {
                     ^
(lldb) next
-> 17           sum += scores[i];
                       ^
(lldb) frame variable
(const int *) scores = 0x000000016fdfe760
(int) n = 5
(int) sum = 0
(int) i = 0
(lldb) finish
* thread #1, queue = 'com.apple.main-thread', stop reason = step out
Return value: (int) $0 = 408

       frame #0: 0x0000000100000534 average`average(scores=0x000000016fdfe760, n=5) at Example_Average.c:24:36
-> 24       return sum_scores(scores, n) / n;    // bug: integer division
                                           ^
```

When `step` entered the function, the function name in `frame #0` changed to `sum_scores`. At line 17 both `sum` and `i` are 0; line 17 has not run yet, so nothing has been added to `sum`. The value 408 that `finish` reported equals the sum computed by hand, so `sum_scores` is correct and the error lies in the division after the return. That the `^` on line 24, where `finish` returned, points to the division operator `/` shows the same thing.

The difference between `step` and `next` appears only when the line where execution stopped contains a function call. On a line that calls a suspicious function, enter it with `step`; step over a function already confirmed to be correct with `next`. If you entered a function by mistake, leave it with `finish`.

### 2.3 Conditional Breakpoints

A breakpoint on a line inside a loop stops on every iteration. With many iterations you would have to repeat `continue` until the iteration you want, so attach a condition to the breakpoint to stop only on the iterations where the condition is true. Each time the debugger reaches that line it evaluates the condition and stops only if the value is nonzero [12]. The following is the result of setting a breakpoint on line 17 that stops only on the iteration where `i == 3` (partly omitted).

```text
(lldb) breakpoint set --file Example_Average.c --line 17 --condition 'i == 3'
(lldb) run
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
       frame #0: 0x00000001000004dc average`sum_scores(scores=0x000000016fdfe760, n=5) at Example_Average.c:17:16
-> 17           sum += scores[i];
                       ^
(lldb) frame variable sum i
(int) sum = 245
(int) i = 3
```

Line 17 of the iteration where `i` is 3 has not run yet, so `sum` is the sum of the first three scores, 70 + 85 + 90 = 245. In GDB the same breakpoint is set with `break Example_Average.c:17 if i == 3` [12]. The condition is a C expression and can use the program's variables and function calls. To compare strings, write something like `--condition '(int)strcmp(name, "Choi") == 0'` [2]. LLDB does not know the return type of a library function without debug information, so if you leave out `(int)` it reports the error `'strcmp' has unknown return type; cast the call to its declared return type`.

---

<br>

## 3. Inspecting Program State

### 3.1 Variables and Expressions

`frame variable` (GDB's `info locals` and `info args`) prints the parameters and local variables of the current function, and given names, as in `frame variable sum i`, it prints only those variables [2]. This command is specialized for reading variables and supports only a few simple operations [8]. To see the value of an expression that contains a function call, use the `expression` command or its alias `p` [2]. Computing the division directly at line 24, where `finish` returned in Section 2.2, gives the following.

```text
(lldb) p sum_scores(scores, n) / n
(int) 81
(lldb) p sum_scores(scores, n) / (double)n
(double) 81.599999999999994
```

The result of the first expression is 81 of type `int`. Both the return value of `sum_scores` and `n` have type `int`, so integer division takes place and the fractional part is discarded ([Chapter 4, Section 2.2](../Ch04_Operators/Concepts_Lecture.md#22-integer-division-vs-float-division)); that result 81 was then converted to the return type `double`, and 81.00 was printed. The expression with one operand converted to `double` gives 81.599999999999994, the `double` value nearest to 81.6 ([Chapter 3, Section 2.3](../Ch03_Data-Types-and-Variables/Concepts_Lecture.md#23-floating-point-representation-ieee-754)). So the fix is `return (double)sum_scores(scores, n) / n;`. By trying expressions inside the debugger, you can check in advance whether a fix is right without changing the code and compiling again.

Adding `/x`, as in `p/x scores[4]`, prints the value in hexadecimal. The 98 in `scores[4]` is printed as `(const int) 0x00000062`.

> **Note:** **LLDB's expression language.** LLDB evaluates expressions as C++ expressions even for a C program. When an expression has an error, the message `note: Expression evaluation in pure C not supported. Ran expression as 'ISO C++'.` appears with it. Expressions whose meaning differs between C and C++ are rare, but GDB-only syntax such as `p *scores@5`, which prints an array in GDB, becomes an error in LLDB with this message, so use `parray` from Section 3.2.

### 3.2 Arrays and Memory

An array received as a function parameter is a pointer ([Chapter 8, Section 3.4](../Ch08_Pointers/Concepts_Lecture.md#34-passing-arrays-to-functions)), so `frame variable` shows only the address in `scores`, as in Section 2.1. To see several elements that a pointer points to, use `parray count pointer`. In GDB this is `p *scores@5` [2].

```text
(lldb) parray 5 scores
(const int *) $0 = 0x000000016fdfe760 {
  [0] = 70
  [1] = 85
  [2] = 90
  [3] = 65
  [4] = 98
}
```

For an array whose size is known, such as a local array of `main`, `frame variable` shows all elements (Section 3.3). To look at memory directly by address, use `memory read` [2]. The following reads 5 values (`--count 5`) of 4 bytes each (`--size 4`) in decimal (`--format d`), starting at the address that `scores` points to.

```text
(lldb) memory read --size 4 --format d --count 5 scores
0x16fdfe760: 70
0x16fdfe764: 85
0x16fdfe768: 90
0x16fdfe76c: 65
0x16fdfe770: 98
```

The addresses increase by 4 because an `int` is 4 bytes and the elements of an array lie in memory one after another with no gaps ([Chapter 7, Section 1.6](../Ch07_Arrays/Concepts_Lecture.md#16-memory-layout-of-an-array-and-element-addresses)). In GDB the same thing is done with `x/5dw scores`, and LLDB also accepts this form and gives the same result [2].

### 3.3 The Call Stack and Frames

Each time a function is called, a **stack frame** for that call is created on the call stack, and the frame disappears when the function returns ([Chapter 6, Section 3.5](../Ch06_Functions/Concepts_Lecture.md#35-the-call-stack-and-the-creation-and-destruction-of-local-variables)). The debugger identifies these frames by number.

> **Definition:** **Backtrace.** A summary of how the program got where it is. It lists one frame per line, starting with the frame of the currently executing function (frame 0), followed by the frame of the function that called it (frame 1), and on up the call stack [13].

Running `thread backtrace` (in short, `bt`) while stopped at the conditional breakpoint of Section 2.3 gives the following.

```text
(lldb) thread backtrace
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
   * frame #0: 0x00000001000004dc average`sum_scores(scores=0x000000016fdfe760, n=5) at Example_Average.c:17:16
     frame #1: 0x0000000100000534 average`average(scores=0x000000016fdfe760, n=5) at Example_Average.c:24:12
     frame #2: 0x0000000100000590 average`main at Example_Average.c:30:18
     frame #3: 0x00000001826c4f90 dyld`start + 6652
```

Frame 0 is `sum_scores`, which is running now; frame 1 is `average`, which called it; and frame 2 is `main`, which called `average`. The positions of frames 1 and 2 are where the calls took place. `24:12` in frame 1 points to the call to `sum_scores` on line 24, and `30:18` in frame 2 points to the call to `average` on line 30. Frame 3 is the system's start-up code that called `main`. The `*` in front marks the frame being inspected.

`up` and `down` move the frame being inspected one step toward the caller and the callee, and `frame select 2` selects a frame by number [2]. Moving between frames does not change where execution is; it only makes the following `frame variable` and `p` look at the variables of that frame. The following selects the frame of `main` and shows its variables (partly omitted).

```text
(lldb) frame select 2
frame #2: 0x0000000100000590 average`main at Example_Average.c:30:18
-> 30       double avg = average(scores, N);
                         ^
(lldb) frame variable
(int[5]) scores = ([0] = 70, [1] = 85, [2] = 90, [3] = 65, [4] = 98)
(double) avg = 5.3049894774131808E-315
```

The `scores` of `main` is an array of known size, so all its elements are shown. `avg` holds a meaningless value, because `average` has not returned yet and nothing has been assigned. This is the same as an uninitialized local variable keeping whatever value was in memory before ([Chapter 3, Section 3.1](../Ch03_Data-Types-and-Variables/Concepts_Lecture.md#31-declaration-and-initialization)). When you look at a variable in the debugger, judge from the stopping position whether the variable has already received a value.

---

<br>

## 4. Finding the Cause of a Bug

### 4.1 Finding Where a Program Crashed

[Example_NullCrash.c](Example_NullCrash.c) looks up students by name and prints their scores. `find` returns `NULL` when the name is not in the list, but `main` passes the return value to `print_score` without checking it. The following starts at line 9 of the file.

```c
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
```

This program prints `Lee: 75` and then crashes, and the exit status reported to the shell is 139. 139 is 128 + 11, meaning that the program was killed by signal 11, SIGSEGV ([Chapter 12, Section 1.7](../Ch12_File-IO-and-Program-Structure/Concepts_Lecture.md#17-exit-status)). The exit status alone does not tell on which line what happened. Run inside a debugger, the program does not end but stops at the moment of the error (partly omitted).

```text
(lldb) run
Lee: 75
* thread #1, queue = 'com.apple.main-thread', stop reason = EXC_BAD_ACCESS (code=1, address=0x8)
       frame #0: 0x0000000100000560 crash`print_score(s=0x0000000000000000, name="Choi") at Example_NullCrash.c:30:33
-> 30       printf("%s: %d\n", name, s->score);  // crashes if s is NULL
                                        ^
(lldb) frame variable
(const student *) s = NULL
(const char *) name = 0x0000000100000699 "Choi"
```

`EXC_BAD_ACCESS` is the name macOS gives to an invalid memory access; GDB on Linux reports the same situation as `Program received signal SIGSEGV, Segmentation fault.` [5]. `address=0x8` is the address the program tried to access. `s` is `NULL` and the member `score` is 8 bytes from the start of the structure (on this platform `offsetof(struct student, score)` is 8, [Chapter 10, Section 1.8](../Ch10_Structures/Concepts_Lecture.md#18-structure-layout-checked-with-offsetof)), so `s->score` tried to read address 0 + 8. When the accessed address is a small value close to 0, you can guess that a member was accessed through a null pointer.

The cause is not where execution stopped. `print_score` only used the pointer it received, and the caller is the one that passed `NULL`. The CS61C lab likewise points out that the bug may not be in the suspicious function itself [6]. Move up to the calling frame with `up` and check the arguments of the call.

```text
(lldb) up
frame #1: 0x0000000100000610 crash`main at Example_NullCrash.c:39:9
-> 39           print_score(find(list, 3, queries[q]), queries[q]);
                ^
(lldb) frame variable q
(int) q = 1
(lldb) p find(list, 3, "Choi")
(const student *) NULL
```

The cause is that the name of the second query (`q` is 1), `"Choi"`, is not in the list, so `find` returned `NULL`. Therefore fix `main` to keep the return value of `find`, check whether it is `NULL`, and print that the name was not found if it is ([Chapter 8, Section 3.7](../Ch08_Pointers/Concepts_Lecture.md#37-common-mistakes-with-pointers)). As in this example, for a crash you go back from the stopping position toward the callers in the order `run`, `thread backtrace`, `up`, `frame variable`, and find where the wrong value first appeared.

> **Caution:** Dereferencing a null pointer is undefined behavior, so there is no guarantee that it always crashes. In an optimized build the compiler may assume that a dereferenced pointer is not null and remove a later `NULL` check ([Chapter 13, Section 6.5](../Ch13_Standard-Library-and-Modern-C/Concepts_Lecture.md#65-compiler-optimization-and-defensive-habits)). That a crash reproduces in a debug build does not mean that a release build shows the same symptom.

### 4.2 Finding the Write with a Watchpoint

> **Definition:** **Watchpoint.** A special breakpoint that stops the program when the value of an expression changes [9]. It can be used without predicting where the value will change [14].

In [Example_Overrun.c](Example_Overrun.c), `fill` writes the loop condition wrongly as `i <= n` and writes up to `data[4]`. `data` has only 4 elements, so `data[4]` is outside the array ([Chapter 7, Section 3.3](../Ch07_Arrays/Concepts_Lecture.md#33-index-out-of-bounds)). The following starts at line 9 of the file.

```c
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
```

This program does not crash and prints `count = 40`. There is no statement anywhere that assigns 40 to `count`. To find where the value changed, set a watchpoint on `count`. A watchpoint requires the variable to be in memory, and `b` is a local variable of `main`, so it exists only while `main` is running. Entering `watchpoint set variable b.count` before running the program gives the error `error: Command requires a current process.` So first stop at line 27, which calls `fill`, and then set the watchpoint (partly omitted).

```text
(lldb) breakpoint set --file Example_Overrun.c --line 27
(lldb) run
-> 27       fill(&b, 4);
            ^
(lldb) watchpoint set variable b.count
Watchpoint created: Watchpoint 1: addr = 0x16fdfe770 size = 4 state = enabled type = m
    watchpoint spec = 'b.count'
(lldb) continue

Watchpoint 1 hit:
old value: 4
new value: 40
* thread #1, queue = 'com.apple.main-thread', stop reason = watchpoint 1
       frame #0: 0x00000001000004f0 overrun`fill(b=0x000000016fdfe760, n=4) at Example_Overrun.c:20:5
-> 20       }
            ^
(lldb) frame variable i
(int) i = 4
```

The watchpoint stopped inside `fill` at the moment the value of `count` changed from 4 to 40, and `i` was 4 then. Therefore `b->data[4] = 40` overwrote `count`. The address of `b`, `0x16fdfe760`, and the address of `count`, `0x16fdfe770`, differ by 16 bytes, so `count` lies right after `data`, which consists of four 4-byte elements, and the one slot past the end of the array is exactly `count`. The stopping line appears as line 20 rather than line 19, where the write took place, because a watchpoint stops after the instruction that wrote the value has run. The fix is to change the loop condition to `i < n`.

A hardware watchpoint, implemented with a feature of the CPU, hardly slows the program down. If a hardware watchpoint cannot be used, GDB uses a software watchpoint, which runs the program one instruction at a time and compares the value, and execution then becomes hundreds of times slower than normal [14]. In GDB a watchpoint is set with `watch b.count`, and there are also `rwatch`, which stops on reads, and `awatch`, which stops on reads or writes [14].

> **Caution:** Do not leave a watchpoint on a local variable after its function returns. If another function reuses that address for its own local variables, the program stops at unrelated places. In this example, continuing without deleting the watchpoint printed `count = 40`, and after `main` returned, execution stopped again when the system code that ends the program (`exit`) wrote a different value to the same stack address. GDB automatically deletes watchpoints on local variables when execution leaves the block where the variables were defined [14], but in LLDB you delete it with `watchpoint delete 1` after getting the information you need.

### 4.3 Using Sanitizers Together

In Section 4.2, seeing that `count` had changed told us which variable to watch. When you do not know which variable was corrupted, it is faster to catch the error first with the sanitizers of [Chapter 11, Section 3.4](../Ch11_Dynamic-Memory-and-Advanced-Pointers/Concepts_Lecture.md#34-tools-for-finding-errors). `-fsanitize=undefined` of UndefinedBehaviorSanitizer (UBSan) checks out-of-bounds indexing of arrays whose bound can be determined at compile time [15].

```text
$ clang -std=c17 -Wall -Wextra -g -O0 -fsanitize=undefined \
      Example_Overrun.c -o overrun_ub
$ ./overrun_ub
Example_Overrun.c:19:9: runtime error: index 4 out of bounds for type 'int[4]'
SUMMARY: UndefinedBehaviorSanitizer: undefined-behavior Example_Overrun.c:19:9
count = 40
```

For most checks UBSan reports the error and continues execution [15], so the last line was printed. The report says that index 4 was used on an array of type `int[4]` on line 19. Running the same executable inside LLDB makes LLDB stop with `stop reason = Out of bounds index` at the moment UBSan reports. Frames 0-4 of the backtrace are then functions of the UBSan runtime and frame 5 is `fill`, but LLDB selects and shows frame 5, so you can check right away with `frame variable i` that `i` is 4. When the same program was built with AddressSanitizer (ASan, `-fsanitize=address`), this error was not reported. The slot of `data[4]` is `count` inside the same structure, so the write did not leave the structure, which is a single object.

The second example, [Example_CopyOverflow.c](Example_CopyOverflow.c), copies a name into an 8-byte array with `strcpy` ([Chapter 9, Section 2.2](../Ch09_Strings/Concepts_Lecture.md#22-strcpy--strncpy)). `"Christopher"` has 11 characters, so it needs 12 bytes including the null character. The following starts at line 9 of the file.

```c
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
```

Built with `-g -O0` and run, it prints `hello, Kim` and then crashes. The backtrace in LLDB shows that the `strcpy` on line 16 was compiled into `__strcpy_chk`, a C library function that checks the size of the copy, and that this function detected the overflow and stopped the program. Built with ASan, the write that overflowed is itself reported as follows (partly omitted).

```text
$ clang -std=c17 -Wall -Wextra -g -O0 -fsanitize=address \
      Example_CopyOverflow.c -o copy_asan
$ ./copy_asan
hello, Kim
==8276==ERROR: AddressSanitizer: stack-buffer-overflow on address 0x00016dd7a948 at pc 0x000102af2af4 bp 0x00016dd7a910 sp 0x00016dd7a0c0
WRITE of size 12 at 0x00016dd7a948 thread T0
    #0 0x000102af2af0 in strcpy+0x458 (libclang_rt.asan_osx_dynamic.dylib:arm64e+0x3aaf0)
    #1 0x000102084924 in greet Example_CopyOverflow.c:16
    #2 0x000102084a08 in main Example_CopyOverflow.c:23

Address 0x00016dd7a948 is located in stack of thread T0 at offset 40 in frame
    #0 0x000102084814 in greet Example_CopyOverflow.c:13

  This frame has 1 object(s):
    [32, 40) 'buf' (line 14) <== Memory access at offset 40 overflows this variable
SUMMARY: AddressSanitizer: stack-buffer-overflow Example_CopyOverflow.c:16 in greet
```

`stack-buffer-overflow` means that an array on the stack overflowed, and `WRITE of size 12` means that the program tried to write 12 bytes. In the backtrace of the report, `#1` is line 16 of `greet`, the user code. `[32, 40) 'buf'` means that `buf` occupies the 8 bytes from byte 32 up to, but not including, byte 40 in the frame of `greet`, and the write reached byte 40, its end, and overflowed. Running this executable inside LLDB makes it stop with `stop reason = Stack buffer overflow` at the moment ASan reports and shows the frame of `greet`, so you can check `name` with `frame variable`.

The real fix for the overflow is to check the length before copying, or to use a function that takes the buffer size, such as `snprintf(buf, sizeof buf, "%s", name)` ([Chapter 13, Section 3.1](../Ch13_Standard-Library-and-Modern-C/Concepts_Lecture.md#31-snprintf)). With this fix the second call does not overflow; only 7 characters are copied and `hello, Christo` is printed. Sanitizers increase the running time. ASan typically makes execution about 2x slower [16], and the checks of UBSan have a small runtime cost [15]. So sanitizers are turned on in builds for debugging and testing.

> **[Software Security]** When an array on the stack overflows, other local variables in the same frame and the address to which the function returns can be overwritten. If the overflowing content can be chosen through input, an attacker can change the return address and take over the program's flow of execution, so a stack buffer overflow is a typical memory-safety vulnerability.

---

<br>

## 5. Other Debuggers and IDEs

### 5.1 LLDB and GDB Commands

C/C++ debugging in Visual Studio Code uses GDB on Linux, LLDB or GDB on macOS, and the Visual Studio Windows Debugger or GDB on Windows [17]. The concepts are the same and only the command names differ, so once you learn one debugger you can easily use another. Table 4 selects the commands used in this chapter from the LLDB project's command map [2] and rewrites them for this chapter's examples.

| Task | GDB | LLDB (short form) |
|:-----|:-----|:-----|
| Run the program | `run` | `run` (`r`) |
| Breakpoint on a function | `break average` | `breakpoint set --name average` (`b average`) |
| Breakpoint on a line | `break Example_Average.c:17` | `breakpoint set --file Example_Average.c --line 17` (`b Example_Average.c:17`) |
| Conditional breakpoint | `break Example_Average.c:17 if i == 3` | `breakpoint set --file Example_Average.c --line 17 --condition 'i == 3'` |
| List and delete breakpoints | `info break`, `delete 1` | `breakpoint list`, `breakpoint delete 1` (`br l`, `br del 1`) |
| Step one line | `step`, `next` | `thread step-in`, `thread step-over` (`s`, `n`) |
| Leave a function | `finish` | `thread step-out` (`finish`) |
| Backtrace | `bt` | `thread backtrace` (`bt`) |
| Select a frame | `up`, `down`, `frame 2` | `up`, `down`, `frame select 2` (`f 2`) |
| Parameters and local variables | `info args`, `info locals` | `frame variable` (`fr v`) |
| One variable | `p sum` | `frame variable sum` (`p sum`) |
| Print in hexadecimal | `p/x sum` | `frame variable --format x sum` (`fr v -f x sum`) |
| Array a pointer points to | `p *scores@5` | `parray 5 scores` |
| Read memory | `x/5dw scores` | `memory read --size 4 --format d --count 5 scores` (`x/5dw scores`) |
| Write watchpoint | `watch b.count` | `watchpoint set variable b.count` (`wa s v b.count`) |

*Table 4. Mapping between GDB and LLDB commands*

### 5.2 IDE Debuggers

IDEs such as Visual Studio, Xcode, and Visual Studio Code provide the same features in the editor. You set a breakpoint by clicking in the margin to the left of a line, advance execution with toolbar buttons or keyboard shortcuts, and see variables and the call stack in windows [7]. Table 5 maps the commands of this chapter to features of Visual Studio and Visual Studio Code.

| Command in this chapter | Visual Studio | Visual Studio Code |
|:-----|:-----|:-----|
| `breakpoint set` | Breakpoints set by clicking the margin, conditional breakpoints, function breakpoints | Conditional breakpoints, function breakpoints |
| `step`, `next`, `finish` | Step Into, Step Over, Step Out | Stepping |
| `frame variable` | Autos window (variables used near the current line), Locals window (variables in scope) | Variables section of the Run and Debug view |
| `p` | Watch window | Watch section (re-evaluated at each breakpoint hit), Debug Console (evaluated once) |
| `thread backtrace`, `frame select` | Call Stack window (top line is the current function) | Call Stack section (call stacks of all threads) |

*Table 5. Mapping between the commands of this chapter and IDE features*

The Autos window of Visual Studio shows the variables used on the current line and the preceding line (in C++, the preceding three lines), and the Locals window shows the variables currently in scope. In the Call Stack window the top line is the current function and the line below it is the function that called it; double-clicking a line moves to the source and variables of that function but does not advance execution [7]. This is the same as `frame select` in Section 3.3. An expression placed in the Watch section of Visual Studio Code is evaluated each time a breakpoint is hit, and an expression typed in the Debug Console is evaluated only once [17]. The screens differ, but the three tasks of stopping, following, and inspecting (Table 1) are the same, so the routine learned with a command-line debugger carries over to an IDE as it is.

---

<br>

## 6. Checking After the Fix

### 6.1 Inputs That Reproduce a Bug

To find a cause with a debugger, you first need an input and a way of running that reproduce the bug at any time. If you do not know which input gives a wrong result, you cannot even decide where to set a breakpoint. Finding a bug usually follows these steps.

1. **Reproduce:** Record the input and the command that give the wrong result, and check that running with the same input gives the same result every time.
2. **Shrink the input:** Make the input smaller while the bug remains. The average bug of Section 1.3 already shows with two scores, `{1, 2}`, which give 1.00 instead of 1.5. The smaller the input, the fewer steps there are to follow in the debugger.
3. **Form and check hypotheses:** Form candidate causes such as "the sum is wrong" and "the division is wrong", and check them one by one in the debugger. `finish` in Section 2.2 confirmed that the sum was right, and `p` in Section 3.1 confirmed that the division was wrong.
4. **Fix and run again:** After the fix, run again with the same input to check that the result is right, and keep that input as a test as in Section 6.2.

### 6.2 Regression Tests

> **Definition:** **Regression test.** A test that checks that a bug already fixed does not reappear when the code is changed later.

After fixing a bug, keep the input that revealed it as a test. [Example_AverageTest.c](Example_AverageTest.c) checks the fixed `average` with `assert` ([Chapter 13, Section 4.1](../Ch13_Standard-Library-and-Modern-C/Concepts_Lecture.md#41-assert)). Compiling with `USE_INT_DIVISION` defined selects the code before the fix, so you can also check that the test really catches the bug. The following starts at line 22 of the file.

```c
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
```

```text
$ clang -std=c17 -Wall -Wextra -g -O0 Example_AverageTest.c \
      -o avgtest
$ ./avgtest
all tests passed
$ clang -std=c17 -Wall -Wextra -g -O0 -DUSE_INT_DIVISION \
      Example_AverageTest.c -o avgtest_bug
$ ./avgtest_bug
Assertion failed: (near(average(two, 2), 1.5)), function main, file Example_AverageTest.c, line 43.
```

The test inputs were chosen to have three characteristics. A single score is the smallest boundary case, `{1, 2}` is the smallest input whose sum is not divisible by the count, and `five` is the input that first revealed the bug. With the code before the fix, the first check passes because 100 / 1 divides evenly, and the second check fails. This means that a test with only evenly dividing inputs could pass completely even with the integer-division bug. When `assert` fails, the program ends with `abort`, so the exit status is 134 (Chapter 12, Section 1.7). The floating-point comparison uses `near`, which allows a small error, instead of `==` because 81.6 cannot be represented exactly as a `double` (Section 3.1).

`assert` does nothing when `NDEBUG` is defined (Chapter 13, Section 4.1), so test programs are compiled without `-DNDEBUG`. If you rerun this test each time you change the function, the test tells you before you even start a debugger when the same bug comes back.

---

<br>

## Concept Applications

**True/False Check:**

| Statement | Judgment and Reason |
|:-----|:-----|
| You cannot set a breakpoint with LLDB in a program compiled without `-g`. | **F.** You can set one by function name, but the stopping point appears as machine code and variables cannot be shown (Section 1.2). |
| `next` does not enter a function called on the current line. | **T.** Function calls in that line run to completion without stopping (Section 2.2). |
| The condition of a conditional breakpoint is evaluated each time the breakpoint location is reached. | **T.** It stops only if the value is nonzero (Section 2.3). |
| Frame 0 of a backtrace is always `main`. | **F.** Frame 0 is the function running now, and higher numbers are its callers (Section 3.3). |
| Selecting a frame with `frame select 2` also moves execution back to that function. | **F.** Only the frame being inspected changes; the execution position stays the same (Section 3.3). |
| The bug is always in the function where the program crashed. | **F.** As in Section 4.1, the cause can be in the caller that passed a wrong value. |
| A watchpoint can be used only if you know in advance which statement changes the value. | **F.** It stops at the moment the value changes, without knowing where (Section 4.2). |
| UBSan can continue execution after reporting an out-of-bounds index. | **T.** Most checks continue execution after reporting (Section 4.3). |

---

<br>

## Summary

| Concept | Key Summary |
|:-----|:-----|
| Debugger | A tool that stops execution, follows it, and inspects state without changing the code. |
| Debug information and optimization | `-g` links machine code to the source and works best at `-O0`; with optimization, variables may disappear or breakpoints may never stop. |
| LLDB command form | Commands take the form `noun verb options arguments`, and you can write a unique prefix or use aliases that match GDB. |
| Breakpoint | Set by function name or by file and line; the line marked by `->` is the next line, which has not run yet. |
| Stepping | `step` enters functions, `next` steps over calls, and `finish` leaves the function showing its return value. |
| Conditional breakpoint | Stops only on iterations where the condition is true, to look at a specific iteration of a loop directly. |
| Variables and expressions | `frame variable` shows variables and `p` evaluates expressions including function calls; LLDB evaluates expressions as C++. |
| Arrays and memory | An array a pointer points to is shown with `parray`, and memory with `memory read` (`x`). |
| Call stack | A backtrace shows the current function as frame 0 followed by its callers in order; `up`, `down`, and `frame select` choose the frame to inspect. |
| Crash | Run inside a debugger, the program stops at the moment of the error, and you follow the backtrace to the caller where the wrong value arose. |
| Watchpoint | Stops at the moment a value changes to find statements, such as out-of-bounds writes, that silently change other variables; delete watchpoints on local variables before their function returns. |
| Sanitizers | LLDB stops at the moment UBSan or ASan reports an error, so the tools are used together; a stack buffer overflow is fixed with a function that takes the size. |
| GDB and IDEs | They provide the same concepts with different command names or with windows on screen. |
| Reproduction and regression tests | Find the smallest input that triggers the bug, and after the fix keep that input as an `assert` test. |

---

<br>

## Self-Check Questions

1. **Build options:** In the example of Section 1.3 compiled with `clang -g -O2`, a breakpoint on `sum_scores` resolved to 2 locations, but the program ended without ever stopping. Give the reason and the fix.

   <details>
   <summary>Answer</summary>

   Optimization inlined `sum_scores` into `average`, so the breakpoint resolved to two locations, and because the array is constant the compiler computed the average at compile time, so that code never ran. Compiling again with `-g -O0` makes execution stop at the source line, and variables can be shown as well.

   </details>

2. **Conditional breakpoint:** Line 42 of `prog.c` is the loop body `total += f(k);`. Write the LLDB command and the GDB command that stop only on the iteration where `k` is 999.

   <details>
   <summary>Answer</summary>

   In LLDB it is `breakpoint set --file prog.c --line 42 --condition 'k == 999'`, and in GDB it is `break prog.c:42 if k == 999`. Both debuggers evaluate `k == 999` each time they reach line 42 and stop only when it is true.

   </details>

3. **`step` and `next`:** As in Section 2.1, execution stopped at line 24 of `average`, `return sum_scores(scores, n) / n;`. From there, state where execution stops when you run (a) `step` and (b) `next`.

   <details>
   <summary>Answer</summary>

   (a) `step` enters `sum_scores` and stops at its first line, line 15 (`int sum = 0;`). (b) `next` runs the call to `sum_scores`, the division, and the return. `average` has no next line and returns, so execution goes back to line 30 of the caller `main` and stops where the return value is assigned to `avg`.

   </details>

4. **Reading a backtrace:** In the following backtrace, (a) give the function and line that called `parse_line`, and (b) give the commands to run to see the local variables of that function.

   ```text
   * frame #0: prog`parse_line(line="x=3") at prog.c:51:9
     frame #1: prog`load_config(path="app.conf") at prog.c:88:13
     frame #2: prog`main(argc=2, argv=0x000000016fdfe8b8) at prog.c:120:5
   ```

   <details>
   <summary>Answer</summary>

   (a) `load_config` called `parse_line` at line 88 of `prog.c`. (b) Select frame 1 with `up` (or `frame select 1`) and then run `frame variable`. The execution position does not change.

   </details>

5. **Order for a watchpoint:** In Section 4.2, entering `watchpoint set variable b.count` right after starting LLDB, that is, before `run`, gives an error. Give the reason and the correct order.

   <details>
   <summary>Answer</summary>

   `b` is a local variable of `main`, so it exists in memory only after the program runs and the frame of `main` is created. With no running process, LLDB reports `error: Command requires a current process.` Set a breakpoint on a line inside `main` (line 27), `run` to stop there, set the watchpoint, and `continue`.

   </details>

6. **Reading an ASan report:** Interpret `WRITE of size 12`, `[32, 40) 'buf'`, and `offset 40` in the report of Section 4.3, and state how many bytes were written outside the array.

   <details>
   <summary>Answer</summary>

   `strcpy` tried to write 12 bytes, the 11 characters of `"Christopher"` plus the null character. `buf` occupies the 8 bytes from byte 32 through byte 39 of the frame, and the write reached byte 40 and overflowed. The bytes written outside the array are 12 - 8 = 4 bytes.

   </details>

7. **Find the bug:** The following function sometimes returns a strange value. Describe how to find the cause and how to fix it.

   ```c
   int count_positive(const int a[], int n)
   {
       int count;
       for (int i = 0; i < n; i++) {
           if (a[i] > 0) {
               count++;
           }
       }
       return count;
   }
   ```

   <details>
   <summary>Answer</summary>

   `count` is not initialized, so the function adds to whatever value was in memory before. With `-Wall`, clang reveals this before you start a debugger with the warning `variable 'count' is uninitialized when used here`. In the debugger, set a breakpoint in the function and run `frame variable count` before the loop starts, and an indeterminate value appears (it may happen to be 0). Fix it with `int count = 0;`.

   </details>

8. **Inputs of a regression test:** If the test of Section 6.2 had only `average(one, 1)` and not `average(two, 2)`, what problem would arise?

   <details>
   <summary>Answer</summary>

   100 / 1 divides evenly, so even code with the integer-division bug gives 100 and passes the check. With the check on `five` still there the bug is caught, but without `{1, 2}`, the smallest input whose sum is not divisible by the count, the input that triggers the failure is longer and the cause is harder to follow. A test made only of evenly dividing inputs can pass completely even when the bug is present.

   </details>

---

<br>

## References

1. LLVM Project, "LLDB," *LLDB Documentation*. https://lldb.llvm.org/
2. LLVM Project, "GDB to LLDB command map," *LLDB Documentation*. https://lldb.llvm.org/use/map.html
3. GNU Project, "Options for Debugging Your Program," *Using the GNU Compiler Collection (GCC)*. https://gcc.gnu.org/onlinedocs/gcc/Debugging-Options.html
4. LLVM Project, "clang - the Clang C, C++, and Objective-C compiler," *Clang Documentation*. https://clang.llvm.org/docs/CommandGuide/clang.html
5. Stanford University, "CS107 GDB and Debugging," *CS107 Computer Organization and Systems*, accessed Dec. 20, 2026. https://web.stanford.edu/class/archive/cs/cs107/cs107.1266/resources/gdb
6. University of California, Berkeley, "Lab 2: C Debugging," *CS 61C Great Ideas in Computer Architecture*, Fall 2026, accessed Dec. 20, 2026. https://cs61c.org/fa26/labs/lab02/
7. Microsoft, "Overview of the debugger - Visual Studio (Windows)," *Microsoft Learn*, Oct. 2026. https://learn.microsoft.com/en-us/visualstudio/debugger/debugger-feature-tour
8. LLVM Project, "Tutorial," *LLDB Documentation*. https://lldb.llvm.org/use/tutorial.html
9. Free Software Foundation, "Breakpoints, Watchpoints, and Catchpoints," in *Debugging with GDB*. https://sourceware.org/gdb/current/onlinedocs/gdb.html/Breakpoints.html
10. Free Software Foundation, "Continuing and Stepping," in *Debugging with GDB*. https://sourceware.org/gdb/current/onlinedocs/gdb.html/Continuing-and-Stepping.html
11. Harvard University, "Week 2 Arrays," *CS50x 2026*, accessed Dec. 20, 2026. https://cs50.harvard.edu/x/weeks/2/
12. Free Software Foundation, "Setting Breakpoints," in *Debugging with GDB*. https://sourceware.org/gdb/current/onlinedocs/gdb.html/Set-Breaks.html
13. Free Software Foundation, "Backtraces," in *Debugging with GDB*. https://sourceware.org/gdb/current/onlinedocs/gdb.html/Backtrace.html
14. Free Software Foundation, "Setting Watchpoints," in *Debugging with GDB*. https://sourceware.org/gdb/current/onlinedocs/gdb.html/Set-Watchpoints.html
15. LLVM Project, "UndefinedBehaviorSanitizer," *Clang Documentation*. https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html
16. LLVM Project, "AddressSanitizer," *Clang Documentation*. https://clang.llvm.org/docs/AddressSanitizer.html
17. Microsoft, "Debug C++ in Visual Studio Code," *Visual Studio Code Documentation*. https://code.visualstudio.com/docs/cpp/cpp-debug
