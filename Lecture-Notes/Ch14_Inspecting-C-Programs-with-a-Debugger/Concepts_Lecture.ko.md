# 14장 — 디버거로 C 프로그램 들여다보기

[레포지토리 안내](../../README.ko.md) | [English](Concepts_Lecture.md) | [한국어](Concepts_Lecture.ko.md)

> **최종 수정일:** 2026-12-20

> **학습 목표:**
> 1. 디버그 정보와 최적화 수준이 디버깅에 주는 영향을 설명하고 디버깅용 빌드 옵션을 고를 수 있다
> 2. 중단점, 조건부 중단점, 한 줄 실행 명령으로 실행을 원하는 곳에서 멈추고 따라갈 수 있다
> 3. 변수, 식, 배열, 메모리, 호출 스택을 살펴보아 멈춘 시점의 프로그램 상태를 확인할 수 있다
> 4. 비정상 종료와 값이 몰래 바뀌는 버그의 원인을 디버거, 감시점, 새니타이저로 찾을 수 있다
> 5. lldb와 gdb의 명령, IDE 디버거의 기능을 서로 대응시킬 수 있다
> 6. 버그를 다시 일으키는 작은 입력과 회귀 테스트로 수정 결과를 확인할 수 있다

---

## 목차

- [1. 디버거의 역할과 준비](#1-디버거의-역할과-준비)
  - [1.1 디버거가 하는 일](#11-디버거가-하는-일)
  - [1.2 디버그 정보와 최적화 수준](#12-디버그-정보와-최적화-수준)
  - [1.3 첫 예제와 lldb의 명령 형식](#13-첫-예제와-lldb의-명령-형식)
- [2. 실행을 멈추고 따라가기](#2-실행을-멈추고-따라가기)
  - [2.1 중단점](#21-중단점)
  - [2.2 한 줄씩 실행하기](#22-한-줄씩-실행하기)
  - [2.3 조건부 중단점](#23-조건부-중단점)
- [3. 프로그램의 상태 살펴보기](#3-프로그램의-상태-살펴보기)
  - [3.1 변수와 식](#31-변수와-식)
  - [3.2 배열과 메모리](#32-배열과-메모리)
  - [3.3 호출 스택과 프레임](#33-호출-스택과-프레임)
- [4. 버그의 원인 찾기](#4-버그의-원인-찾기)
  - [4.1 비정상 종료한 위치 찾기](#41-비정상-종료한-위치-찾기)
  - [4.2 감시점으로 값을 바꾼 곳 찾기](#42-감시점으로-값을-바꾼-곳-찾기)
  - [4.3 새니타이저와 함께 쓰기](#43-새니타이저와-함께-쓰기)
- [5. 다른 디버거와 IDE](#5-다른-디버거와-ide)
  - [5.1 lldb와 gdb의 명령 대응](#51-lldb와-gdb의-명령-대응)
  - [5.2 IDE의 디버거](#52-ide의-디버거)
- [6. 고친 뒤에 확인하기](#6-고친-뒤에-확인하기)
  - [6.1 버그를 다시 일으키는 입력](#61-버그를-다시-일으키는-입력)
  - [6.2 회귀 테스트](#62-회귀-테스트)
- [개념 적용](#개념-적용)
- [요약](#요약)
- [점검 문제](#점검-문제)
- [참고 문헌](#참고-문헌)

---

<br>

## 1. 디버거의 역할과 준비

[1장 3.4절](../Ch01_Programming-and-C-Language/Concepts_Lecture.ko.md#34-디버깅)에서는 세 점수의 평균이 81.67이 아니라 81.00으로 출력되는 오류를, 중간값을 `printf`로 출력하여 찾았다. 이 장에서는 같은 종류의 오류를 코드를 고치지 않고 **디버거(debugger)** 로 찾고, 이어서 비정상 종료와 범위 밖 쓰기처럼 `printf`로는 찾기 어려운 오류를 다룬다. 이 장의 예제는 macOS arm64에서 Apple clang 21과 lldb로 실행하였다. 실행 결과에 나오는 주소와 프로세스 번호는 실행할 때마다 달라진다.

### 1.1 디버거가 하는 일

디버거는 다른 프로그램을 자신의 통제 아래에서 실행하는 프로그램이다. 디버거가 하는 일은 크게 세 가지이다.

| 일 | 내용 | 이 장의 절 |
|:-----|:-----|:-----|
| 멈추기 | 정한 줄이나 함수에 이르면, 또는 정한 조건이 참이면 실행을 멈춘다 | 2.1절, 2.3절, 4.2절 |
| 따라가기 | 멈춘 곳에서 한 줄씩, 함수 안으로 들어가거나 함수를 건너뛰며 실행한다 | 2.2절 |
| 살펴보기 | 멈춘 시점의 변수, 식, 메모리, 호출 스택을 출력한다 | 3절 |

*표 1. 디버거가 하는 세 가지 일*

`printf` 디버깅은 무엇을 출력할지 미리 정하고 코드를 고쳐 다시 컴파일해야 한다. 디버거는 프로그램을 멈춘 상태에서 무엇을 볼지 그때그때 정할 수 있고, 프로그램이 비정상 종료하면 종료하는 바로 그 순간의 상태를 보여 준다(4.1절). 반대로 수많은 반복 끝에 드러나는 오류는 조건부 중단점(2.3절)이나 `printf`로 범위를 먼저 좁히는 편이 빠르다. 두 방법은 서로를 대신하지 않고 함께 쓰인다.

이 장은 명령행 디버거 **lldb** 를 쓴다. lldb는 LLVM 프로젝트의 디버거이며 macOS의 Xcode가 기본으로 쓰는 디버거이다[1]. Linux에서 gcc와 함께 널리 쓰는 **gdb** 와는 명령의 이름만 조금 다르고 개념은 같으며, LLDB 프로젝트가 두 디버거의 명령 대응표를 제공한다[2]. 대응은 5.1절에서 정리한다. Visual Studio와 Visual Studio Code의 디버거도 같은 개념을 화면의 버튼과 창으로 제공한다(5.2절).

### 1.2 디버그 정보와 최적화 수준

> **용어 정의:** **디버그 정보(debug information).** 실행 파일의 기계어 위치를 소스 코드의 파일, 줄, 변수 이름과 잇는 정보이다. 컴파일할 때 `-g` 옵션을 주면 만들어진다[3].

디버거가 "17번 줄에서 멈춘다", "변수 `sum`의 값을 보인다"처럼 소스 코드의 말로 동작하려면 디버그 정보가 있어야 한다. Linux에서는 디버그 정보가 실행 파일 안에 들어가고, macOS에서 컴파일과 링크를 한 명령으로 하면 실행 파일 옆에 따로 만들어지는 `.dSYM` 디렉터리(이 장의 실행 파일 `average`이면 `average.dSYM`)에 들어가며 lldb가 이를 찾아 읽는다. 디버그 정보 없이 컴파일한 실행 파일에서도 함수 이름으로 중단점을 걸 수는 있지만, 멈춘 곳이 기계어로만 보이고 변수를 볼 수 없다. 다음은 1.3절의 예제를 `-g` 없이 컴파일하여 `sum_scores` 함수에서 멈춘 결과이다(일부 생략). `frame variable`은 현재 함수의 변수를 출력하는 명령인데(3.1절) 아무것도 출력하지 않는다.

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

최적화 수준도 디버깅에 영향을 준다. 최적화된 코드에서는 선언한 변수가 아예 없을 수 있고, 실행 흐름이 예상하지 못한 곳으로 잠시 옮겨 갈 수 있으며, 어떤 문장은 실행되지 않을 수 있다[3]. 컴파일러가 변수를 레지스터에만 두거나 없애고, 함수를 호출하는 자리에 펼쳐 넣고(인라인), 컴파일 시점에 알 수 있는 값을 미리 계산하기 때문이다. clang의 문서는 `-O0`이 가장 디버깅하기 쉬운 코드를 만들고 clang의 디버그 정보가 `-O0`에서 가장 잘 동작한다고 설명한다[4]. 같은 예제를 세 가지로 빌드하여 `sum_scores`에 중단점을 걸어 보면 표 2와 같다.

| 빌드 | 옵션 | `sum_scores`에 건 중단점 | 변수 보기 |
|:-----|:-----|:-----|:-----|
| 디버그 정보 없음 | `-O0` | 멈추지만 기계어로 보인다 | 불가 |
| 디버깅용 | `-g -O0` | 소스의 줄에서 멈춘다 | 가능 |
| 최적화 | `-g -O2` | 위치가 2개로 잡히지만 실행 중에 한 번도 멈추지 않는다 | 멈추지 않으므로 볼 수 없다 |

*표 2. 같은 프로그램을 세 가지로 빌드했을 때의 디버깅*

`-O2`에서는 `sum_scores`가 `average` 안에 인라인되어 중단점의 위치가 원래 함수와 인라인된 자리의 두 곳으로 잡힌다. 그런데 `main`이 넘기는 배열이 상수여서 컴파일러가 평균 81.0을 컴파일 시점에 계산해 두었고, `main`의 기계어는 그 상수를 `printf`에 넘기는 일만 한다. 그래서 두 위치 모두 실행되지 않고 프로그램이 그대로 끝난다. 디버깅을 위한 최적화 수준 `-Og`도 있다. gcc의 문서는 다른 최적화 옵션을 쓰지 않는다면 `-g`와 함께 `-Og`를 쓰라고 권하고[3], Stanford의 CS107이 제공하는 Makefile은 모두 `-g -Og`를 쓴다[5]. 그러나 clang의 `-Og`는 `-O1`과 같은 최적화를 수행하고 변수를 볼 수 있는 범위만 조금 넓히므로[4], 이 예제를 clang의 `-g -Og`로 빌드했을 때에도 `-O2`처럼 중단점의 위치가 2개로 잡히고 멈추지 않았다. 따라서 이 장의 예제는 모두 다음처럼 `-g -O0`으로 컴파일한다.

```text
$ clang -std=c17 -Wall -Wextra -g -O0 Example_Average.c -o average
```

`-Wall -Wextra`는 흔한 경고를 켜는 옵션이다([12장 9.1절](../Ch12_File-IO-and-Program-Structure/Concepts_Lecture.ko.md#91-컴파일-옵션)). 코드를 실행하기 전에 컴파일러 경고부터 모두 고친다[6]. 초기화하지 않은 변수처럼 경고가 이미 버그의 위치를 가리키는 경우가 많기 때문이다(점검 문제 7). Visual Studio에서는 프로젝트를 디버그(Debug) 구성으로 빌드하여 디버깅한다[7]. MSVC에서 `-g`와 `-O0`에 대응하는 옵션은 `/Zi`와 `/Od`이다(12장 9.1절의 표 17).

### 1.3 첫 예제와 lldb의 명령 형식

이 장의 첫 예제 [Example_Average.c](Example_Average.c)는 점수 다섯 개의 평균을 구한다. 올바른 평균은 (70 + 85 + 90 + 65 + 98) / 5 = 408 / 5 = 81.6이지만 프로그램은 `average = 81.00`을 출력한다. 다음은 파일의 9번 줄부터이다(1\~7번 줄은 파일 머리의 주석이고 8번 줄은 빈 줄이다). 디버거의 출력에 나오는 줄 번호는 이 파일의 줄 번호이며, 17번 줄이 `sum += scores[i];`이고 24번 줄이 `average`의 `return` 문이다.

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

lldb의 명령은 다음 형식이다[8].

```text
<noun> <verb> [-options [option-value]] [argument [argument...]]
```

명사(noun)는 다룰 대상(`breakpoint`, `thread`, `frame`, `watchpoint`, `memory` 등)이고 동사(verb)는 할 일(`set`, `list`, `delete`, `select` 등)이다. lldb는 명령의 이름을 다른 명령과 구별되는 가장 짧은 앞부분으로 찾으므로 `breakpoint set -n average`를 `br s -n average`로 줄여 쓸 수 있다[8]. 자주 쓰는 명령에는 gdb와 같은 이름의 별칭(`b`, `s`, `n`, `finish`, `bt`)이 있다[8], [2]. 이 장은 뜻이 드러나도록 긴 형식을 주로 쓰고, 표 4(5.1절)에 짧은 형식을 함께 적는다.

lldb는 `lldb ./average`로 시작하여 `(lldb)` 프롬프트에 명령을 하나씩 입력하는 대화형 도구이다. 명령을 미리 적어 한 번에 실행할 수도 있다. `-o`는 실행 파일을 연 뒤 실행할 명령을, `-k`는 프로그램이 비정상 종료했을 때 실행할 명령을 지정하고, `--batch`는 그 명령들을 실행한 뒤 lldb를 끝낸다(`lldb --help`). 이 장의 출력은 다음처럼 얻었다.

```text
$ lldb --batch -o "breakpoint set --name average" -o run \
      -o "frame variable" ./average
```

---

<br>

## 2. 실행을 멈추고 따라가기

### 2.1 중단점

> **용어 정의:** **중단점(breakpoint).** 프로그램의 실행이 그 지점에 이르면 멈추도록 지정한 위치이다[9]. 함수 이름이나 파일과 줄 번호로 지정한다.

`average` 함수에 중단점을 걸고 실행한다. `run`은 프로그램을 디버거 안에서 시작하고, `frame variable`은 현재 함수의 매개변수와 지역 변수를 출력한다(일부 생략).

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

멈춘 이유(`stop reason`)는 1번 중단점이고, `frame #0` 줄은 멈춘 함수와 그 인수, 위치(파일:줄:열)를 보인다. `->`가 가리키는 24번 줄은 다음에 실행할 줄이며 아직 실행되지 않았다. 그 아래의 `^`는 그 줄 안에서 다음에 실행할 부분, 여기서는 `sum_scores` 호출을 가리킨다. 매개변수 `n`이 5이므로 `average`는 올바른 인수로 호출되었다.

중단점은 여러 개 걸 수 있다. `breakpoint list`는 중단점의 목록을, `breakpoint delete 1`은 1번 중단점을 지운다. 파일과 줄로 걸 때는 `breakpoint set --file Example_Average.c --line 17`이라고 쓰고, 짧게는 `b Example_Average.c:17`이라고 쓴다[2].

### 2.2 한 줄씩 실행하기

멈춘 뒤에는 표 3의 명령으로 실행을 조금씩 진행한다[10], [2]. Harvard의 CS50x도 배열을 다루는 2주차에서 한 줄씩 따라가기(step through)와 함수 안으로 들어가기(step into)를 디버깅 단원으로 따로 다룬다[11].

| lldb (짧은 형식) | gdb | 하는 일 |
|:-----|:-----|:-----|
| `step` (`s`) | `step` | 소스의 다른 줄에 이를 때까지 실행한다. 그 줄에 함수 호출이 있고 그 함수에 디버그 정보가 있으면 함수 안의 첫 줄에서 멈춘다 |
| `next` (`n`) | `next` | 현재 함수의 다음 줄까지 실행한다. 그 줄의 함수 호출은 멈추지 않고 끝까지 실행한다 |
| `finish` | `finish` | 현재 함수가 반환할 때까지 실행하고 반환값을 출력한다 |
| `continue` (`c`) | `continue` | 다음 중단점에 이르거나 프로그램이 끝날 때까지 실행한다 |

*표 3. 실행을 진행하는 명령*

`step`은 디버그 정보가 없는 함수 안으로는 들어가지 않는다[10]. 그래서 `printf` 같은 라이브러리 함수를 호출하는 줄에서 `step`을 실행해도 그 함수 안에서 멈추지 않는다. 2.1절의 24번 줄에서 `step`으로 `sum_scores`에 들어간 뒤, `next`를 두 번 실행하고, `finish`로 빠져나온 결과는 다음과 같다(일부 생략).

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

`step`이 함수 안으로 들어가자 `frame #0`의 함수 이름이 `sum_scores`로 바뀌었다. 17번 줄에서 `sum`과 `i`는 모두 0이며, 17번 줄은 아직 실행되지 않았으므로 `sum`에는 아직 아무것도 더해지지 않았다. `finish`가 보인 반환값 408은 손으로 계산한 합과 같으므로 `sum_scores`는 올바르고, 오류는 반환된 뒤의 나눗셈에 있다. `finish`가 돌아온 24번 줄에서 `^`가 나눗셈 연산자 `/`를 가리키는 것도 이를 보여 준다.

`step`과 `next`의 차이는 멈춘 줄에 함수 호출이 있을 때만 드러난다. 의심스러운 함수를 호출하는 줄에서는 `step`으로 들어가고, 이미 올바르다고 확인한 함수는 `next`로 건너뛴다. 잘못 들어갔으면 `finish`로 빠져나온다.

### 2.3 조건부 중단점

반복문 안의 줄에 중단점을 걸면 반복할 때마다 멈춘다. 반복 횟수가 많으면 원하는 회차까지 `continue`를 거듭해야 하므로, 중단점에 조건을 붙여 조건이 참인 회차에만 멈추게 한다. 디버거는 그 줄에 이를 때마다 조건식을 계산하고 값이 0이 아닐 때만 멈춘다[12]. 다음은 17번 줄에 `i == 3`인 회차에만 멈추는 중단점을 건 결과이다(일부 생략).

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

`i`가 3인 회차의 17번 줄은 아직 실행되지 않았으므로 `sum`은 앞의 세 점수의 합 70 + 85 + 90 = 245이다. gdb에서는 같은 중단점을 `break Example_Average.c:17 if i == 3`으로 건다[12]. 조건식은 C의 식이고 프로그램의 변수와 함수 호출을 쓸 수 있다. 문자열을 비교하려면 `--condition '(int)strcmp(name, "Choi") == 0'`처럼 쓴다[2]. lldb는 디버그 정보가 없는 라이브러리 함수의 반환형을 알지 못하므로, `(int)`를 빼면 `'strcmp' has unknown return type; cast the call to its declared return type`이라는 오류를 낸다.

---

<br>

## 3. 프로그램의 상태 살펴보기

### 3.1 변수와 식

`frame variable`(gdb의 `info locals`와 `info args`)은 현재 함수의 매개변수와 지역 변수를 출력하고, `frame variable sum i`처럼 이름을 주면 그 변수만 출력한다[2]. 이 명령은 변수를 읽는 데 특화되어 있어 몇 가지 간단한 연산만 지원한다[8]. 함수 호출이 들어간 식의 값을 보려면 `expression` 명령이나 그 별칭 `p`를 쓴다[2]. 2.2절에서 `finish`로 돌아온 24번 줄에서 나눗셈을 직접 계산해 보면 다음과 같다.

```text
(lldb) p sum_scores(scores, n) / n
(int) 81
(lldb) p sum_scores(scores, n) / (double)n
(double) 81.599999999999994
```

첫 식의 결과는 `int`형의 81이다. `sum_scores`의 반환값과 `n`이 모두 `int`형이므로 정수 나눗셈이 일어나 소수 부분이 버려지고([4장 2.2절](../Ch04_Operators/Concepts_Lecture.ko.md#22-정수-나눗셈-vs-실수-나눗셈)), 그 결과 81이 반환형 `double`로 변환되어 81.00이 출력된 것이다. 피연산자 하나를 `double`로 바꾼 식은 81.6에 가장 가까운 `double` 값인 81.599999999999994를 준다([3장 2.3절](../Ch03_Data-Types-and-Variables/Concepts_Lecture.ko.md#23-실수의-2진-표현-ieee-754)). 따라서 `return (double)sum_scores(scores, n) / n;`으로 고치면 된다. 디버거 안에서 식을 바꿔 가며 계산해 보면 코드를 고쳐 다시 컴파일하지 않고도 수정이 맞는지 미리 확인할 수 있다.

`p/x scores[4]`처럼 `/x`를 붙이면 값을 16진수로 출력한다. `scores[4]`의 98은 `(const int) 0x00000062`로 출력된다.

> **참고:** **lldb의 식 언어.** lldb는 C 프로그램의 식도 C++ 식으로 계산한다. 식에 오류가 있으면 `note: Expression evaluation in pure C not supported. Ran expression as 'ISO C++'.`라는 안내가 함께 나온다. C와 C++에서 뜻이 다른 식은 드물지만, gdb에서 배열을 출력하는 `p *scores@5` 같은 gdb 전용 문법은 lldb에서 이 안내와 함께 오류가 되므로 3.2절의 `parray`를 쓴다.

### 3.2 배열과 메모리

함수의 매개변수로 받은 배열은 포인터이므로([8장 3.4절](../Ch08_Pointers/Concepts_Lecture.ko.md#34-함수에-배열-전달)) `frame variable`은 2.1절처럼 `scores`의 주소만 보여 준다. 포인터가 가리키는 원소 여러 개를 보려면 `parray 개수 포인터`를 쓴다. gdb에서는 `p *scores@5`이다[2].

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

`main`의 지역 배열처럼 크기를 아는 배열은 `frame variable`이 원소를 모두 보여 준다(3.3절). 메모리를 주소 단위로 직접 보려면 `memory read`를 쓴다[2]. 다음은 `scores`가 가리키는 주소부터 4바이트(`--size 4`)씩 5개(`--count 5`)를 10진수(`--format d`)로 읽은 결과이다.

```text
(lldb) memory read --size 4 --format d --count 5 scores
0x16fdfe760: 70
0x16fdfe764: 85
0x16fdfe768: 90
0x16fdfe76c: 65
0x16fdfe770: 98
```

주소가 4씩 늘어나는 것은 `int`가 4바이트이고 배열의 원소가 메모리에 빈틈없이 이어서 놓이기 때문이다([7장 1.6절](../Ch07_Arrays/Concepts_Lecture.ko.md#16-배열의-메모리-배치와-원소의-주소)). gdb에서는 같은 일을 `x/5dw scores`로 하며, lldb도 이 형식을 받아들여 같은 결과를 낸다[2].

### 3.3 호출 스택과 프레임

함수가 호출될 때마다 호출 스택에 그 호출의 **스택 프레임** 이 만들어지고, 함수가 반환하면 프레임이 사라진다([6장 3.5절](../Ch06_Functions/Concepts_Lecture.ko.md#35-호출-스택과-지역-변수의-생성과-소멸)). 디버거는 이 프레임들을 번호로 구별한다.

> **용어 정의:** **백트레이스(backtrace).** 프로그램이 지금의 위치에 어떻게 이르렀는지를 보여 주는 요약이다. 현재 실행 중인 함수의 프레임(프레임 0)부터 그 함수를 호출한 함수의 프레임(프레임 1)을 거쳐 호출 스택을 거슬러 올라가며 한 줄에 프레임 하나씩 나열한다[13].

2.3절의 조건부 중단점에서 멈춘 상태에서 `thread backtrace`(짧게는 `bt`)를 실행하면 다음과 같다.

```text
(lldb) thread backtrace
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
   * frame #0: 0x00000001000004dc average`sum_scores(scores=0x000000016fdfe760, n=5) at Example_Average.c:17:16
     frame #1: 0x0000000100000534 average`average(scores=0x000000016fdfe760, n=5) at Example_Average.c:24:12
     frame #2: 0x0000000100000590 average`main at Example_Average.c:30:18
     frame #3: 0x00000001826c4f90 dyld`start + 6652
```

프레임 0은 지금 실행 중인 `sum_scores`이고, 프레임 1은 그것을 호출한 `average`, 프레임 2는 `average`를 호출한 `main`이다. 프레임 1과 2의 위치는 호출이 일어난 곳이다. 프레임 1의 `24:12`는 24번 줄의 `sum_scores` 호출을, 프레임 2의 `30:18`은 30번 줄의 `average` 호출을 가리킨다. 프레임 3은 `main`을 호출한 시스템의 시작 코드이다. 앞의 `*`는 지금 살펴보고 있는 프레임을 표시한다.

`up`과 `down`은 살펴볼 프레임을 호출한 쪽과 호출된 쪽으로 한 단계씩 옮기고, `frame select 2`는 번호로 고른다[2]. 프레임을 옮겨도 실행 위치는 바뀌지 않으며, 그 뒤의 `frame variable`과 `p`가 그 프레임의 변수를 보게 될 뿐이다. 다음은 `main`의 프레임을 골라 변수를 본 결과이다(일부 생략).

```text
(lldb) frame select 2
frame #2: 0x0000000100000590 average`main at Example_Average.c:30:18
-> 30       double avg = average(scores, N);
                         ^
(lldb) frame variable
(int[5]) scores = ([0] = 70, [1] = 85, [2] = 90, [3] = 65, [4] = 98)
(double) avg = 5.3049894774131808E-315
```

`main`의 `scores`는 크기를 아는 배열이므로 원소가 모두 보인다. `avg`는 `average`가 아직 반환하지 않아 대입되기 전이므로 의미 없는 값이 들어 있다. 초기화하지 않은 지역 변수에 이전에 메모리에 있던 값이 남는 것과 같은 현상이다([3장 3.1절](../Ch03_Data-Types-and-Variables/Concepts_Lecture.ko.md#31-선언과-초기화)). 디버거로 변수를 볼 때는 그 변수가 이미 값을 받았는지를 멈춘 위치로 판단해야 한다.

---

<br>

## 4. 버그의 원인 찾기

### 4.1 비정상 종료한 위치 찾기

[Example_NullCrash.c](Example_NullCrash.c)는 이름으로 학생을 찾아 점수를 출력한다. `find`는 이름이 목록에 없으면 `NULL`을 반환하는데, `main`은 반환값을 검사하지 않고 `print_score`에 넘긴다. 다음은 파일의 9번 줄부터이다.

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

이 프로그램은 `Lee: 75`를 출력한 뒤 비정상 종료하며, 셸에 보고되는 종료 상태는 139이다. 139는 128 + 11로, 시그널 11번인 SIGSEGV로 강제 종료되었다는 뜻이다([12장 1.7절](../Ch12_File-IO-and-Program-Structure/Concepts_Lecture.ko.md#17-종료-상태)). 종료 상태만으로는 어느 줄에서 무슨 일이 있었는지 알 수 없다. 디버거 안에서 실행하면 프로그램이 끝나지 않고 오류가 난 순간에 멈춘다(일부 생략).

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

`EXC_BAD_ACCESS`는 macOS가 잘못된 메모리 접근에 붙이는 이름이며, Linux의 gdb는 같은 상황을 `Program received signal SIGSEGV, Segmentation fault.`로 알린다[5]. `address=0x8`은 접근하려 한 주소이다. `s`가 `NULL`이고 `score` 멤버는 구조체의 시작에서 8바이트 떨어져 있으므로(이 플랫폼에서 `offsetof(struct student, score)`는 8, [10장 1.8절](../Ch10_Structures/Concepts_Lecture.ko.md#18-offsetof로-확인하는-구조체의-배치)), `s->score`는 주소 0 + 8을 읽으려 하였다. 접근한 주소가 0에 가까운 작은 값이면 널 포인터를 통해 멤버에 접근했다고 짐작할 수 있다.

멈춘 곳에 원인이 있는 것은 아니다. `print_score`는 받은 포인터를 그대로 썼을 뿐이고, `NULL`을 넘긴 것은 호출한 쪽이다. CS61C의 실습도 버그가 의심스러운 함수 자체에 있지 않을 수 있다는 점을 짚는다[6]. `up`으로 호출한 프레임에 올라가 어떤 인수로 불렀는지 확인한다.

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

두 번째 질의(`q`가 1)의 이름 `"Choi"`가 목록에 없어 `find`가 `NULL`을 반환한 것이 원인이다. 따라서 `main`에서 `find`의 반환값을 받아 `NULL`인지 검사하고, `NULL`이면 찾지 못했다고 출력하도록 고친다([8장 3.7절](../Ch08_Pointers/Concepts_Lecture.ko.md#37-포인터의-흔한-실수)). 이 예처럼 비정상 종료에서는 `run`, `thread backtrace`, `up`, `frame variable`의 순서로 멈춘 위치에서 호출한 쪽으로 거슬러 올라가며 잘못된 값이 처음 생긴 곳을 찾는다.

> **주의:** 널 포인터 역참조는 정의되지 않은 동작이므로 언제나 비정상 종료한다는 보장이 없다. 최적화된 빌드에서는 컴파일러가 역참조한 포인터는 널이 아니라고 보고 뒤의 `NULL` 검사를 없앨 수도 있다([13장 6.5절](../Ch13_Standard-Library-and-Modern-C/Concepts_Lecture.ko.md#65-컴파일러-최적화와-방어-습관)). 디버깅용 빌드에서 비정상 종료가 재현된다고 해서 배포용 빌드에서도 같은 증상이 나는 것은 아니다.

### 4.2 감시점으로 값을 바꾼 곳 찾기

> **용어 정의:** **감시점(watchpoint).** 식의 값이 바뀔 때 프로그램을 멈추는 특별한 중단점이다[9]. 값이 어디서 바뀔지 미리 알지 못해도 쓸 수 있다[14].

[Example_Overrun.c](Example_Overrun.c)의 `fill`은 반복 조건을 `i <= n`으로 잘못 써서 `data[4]`까지 쓴다. `data`의 원소는 4개뿐이므로 `data[4]`는 배열 밖이다([7장 3.3절](../Ch07_Arrays/Concepts_Lecture.ko.md#33-인덱스-범위-초과)). 다음은 파일의 9번 줄부터이다.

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

이 프로그램은 비정상 종료하지 않고 `count = 40`을 출력한다. `count`에 40을 대입하는 문장은 어디에도 없다. 값이 바뀐 곳을 찾으려면 `count`에 감시점을 건다. 감시점을 걸려면 그 변수가 메모리에 있어야 하는데, `b`는 `main`의 지역 변수이므로 `main`이 실행되는 동안에만 존재한다. 프로그램을 실행하기 전에 `watchpoint set variable b.count`를 입력하면 `error: Command requires a current process.`라는 오류가 난다. 그래서 먼저 `fill`을 호출하는 27번 줄에서 멈춘 뒤 감시점을 건다(일부 생략).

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

감시점은 `count`의 값이 4에서 40으로 바뀐 순간 `fill` 안에서 멈추었고, 그때 `i`는 4이다. 그러므로 `b->data[4] = 40`이 `count`를 덮어썼다. `b`의 주소 `0x16fdfe760`과 `count`의 주소 `0x16fdfe770`의 차이는 16바이트이므로, `count`는 4바이트 원소 4개로 된 `data`의 바로 뒤에 놓여 있고 배열 밖 한 칸이 정확히 `count`이다. 멈춘 줄이 쓰기를 한 19번 줄이 아니라 20번 줄로 보이는 것은, 감시점이 값을 쓴 명령을 실행한 다음에 멈추기 때문이다. 고치는 방법은 반복 조건을 `i < n`으로 바꾸는 것이다.

CPU의 기능으로 구현되는 하드웨어 감시점은 프로그램의 속도를 거의 늦추지 않는다. 하드웨어 감시점을 쓸 수 없으면 gdb는 프로그램을 한 명령씩 실행하며 값을 비교하는 소프트웨어 감시점을 쓰며, 이때 실행은 보통보다 수백 배 느려진다[14]. gdb에서는 `watch b.count`로 걸고, 읽을 때 멈추는 `rwatch`와 읽거나 쓸 때 멈추는 `awatch`도 있다[14].

> **주의:** 지역 변수에 건 감시점은 그 함수가 반환한 뒤에 남겨 두지 않는다. 그 주소를 다른 함수가 지역 변수 자리로 다시 쓰면 관계없는 곳에서 멈추기 때문이다. 이 예에서 감시점을 지우지 않고 `continue`하면, `count = 40`이 출력되고 `main`이 반환한 뒤 프로그램을 끝내는 시스템 코드(`exit`)가 같은 스택 주소에 다른 값을 쓸 때 다시 멈추었다. gdb는 지역 변수를 감시하는 감시점을 그 변수가 정의된 블록을 벗어날 때 자동으로 지우지만[14], lldb에서는 필요한 정보를 얻은 뒤 `watchpoint delete 1`로 지운다.

### 4.3 새니타이저와 함께 쓰기

4.2절에서는 `count`가 바뀐 것을 보고 감시점을 걸 변수를 정할 수 있었다. 어떤 변수가 망가졌는지 모를 때는 [11장 3.4절](../Ch11_Dynamic-Memory-and-Advanced-Pointers/Concepts_Lecture.ko.md#34-오류를-찾는-도구)의 새니타이저로 오류를 먼저 잡는 편이 빠르다. UndefinedBehaviorSanitizer(UBSan)의 `-fsanitize=undefined`는 크기를 컴파일 시점에 알 수 있는 배열의 범위 밖 인덱스를 검사한다[15].

```text
$ clang -std=c17 -Wall -Wextra -g -O0 -fsanitize=undefined \
      Example_Overrun.c -o overrun_ub
$ ./overrun_ub
Example_Overrun.c:19:9: runtime error: index 4 out of bounds for type 'int[4]'
SUMMARY: UndefinedBehaviorSanitizer: undefined-behavior Example_Overrun.c:19:9
count = 40
```

UBSan은 대부분의 검사에서 오류를 보고한 뒤 실행을 계속하므로[15] 마지막 줄이 출력되었다. 보고서는 19번 줄에서 `int[4]`형 배열에 인덱스 4를 썼다고 알려 준다. 같은 실행 파일을 lldb 안에서 실행하면 UBSan이 보고하는 순간 lldb가 `stop reason = Out of bounds index`로 멈춘다. 이때 백트레이스의 프레임 0\~4는 UBSan 런타임의 함수이고 프레임 5가 `fill`인데, lldb는 프레임 5를 골라서 보여 주므로 바로 `frame variable i`로 `i`가 4임을 확인할 수 있다. 같은 프로그램을 AddressSanitizer(ASan, `-fsanitize=address`)로 빌드했을 때에는 이 오류가 보고되지 않았다. `data[4]`의 자리가 같은 구조체 안의 `count`여서, 쓰기가 구조체라는 하나의 객체 밖으로는 벗어나지 않았기 때문이다.

두 번째 예 [Example_CopyOverflow.c](Example_CopyOverflow.c)는 8바이트 배열에 이름을 `strcpy`로 복사한다([9장 2.2절](../Ch09_Strings/Concepts_Lecture.ko.md#22-strcpy--strncpy)). `"Christopher"`는 11자이므로 널 문자를 포함해 12바이트가 필요하다. 다음은 파일의 9번 줄부터이다.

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

`-g -O0`으로 빌드하여 실행하면 `hello, Kim`을 출력한 뒤 비정상 종료한다. lldb에서 백트레이스를 보면 16번 줄의 `strcpy`가 복사할 크기를 검사하는 C 라이브러리 함수 `__strcpy_chk`로 컴파일되어 있고, 이 함수가 넘침을 발견하여 프로그램을 멈추었다. ASan으로 빌드하면 넘침이 일어난 쓰기 자체를 다음과 같이 보고한다(일부 생략).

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

`stack-buffer-overflow`는 스택에 있는 배열이 넘쳤다는 뜻이고, `WRITE of size 12`는 12바이트를 쓰려 했다는 뜻이다. 보고서의 백트레이스에서 `#1`이 사용자 코드인 `greet`의 16번 줄이다. `[32, 40) 'buf'`는 `greet`의 프레임 안에서 `buf`가 32번째 바이트부터 40번째 바이트 앞까지 8바이트를 차지한다는 뜻이며, 쓰기가 그 끝인 40번째 바이트에 닿아 넘쳤다. 이 실행 파일을 lldb 안에서 실행하면 ASan이 보고하는 순간 `stop reason = Stack buffer overflow`로 멈추고 `greet`의 프레임을 보여 주므로, `frame variable`로 `name`을 확인할 수 있다.

넘침의 근본적인 수정은 복사하기 전에 길이를 확인하거나, `snprintf(buf, sizeof buf, "%s", name)`처럼 버퍼의 크기를 지정하는 함수를 쓰는 것이다([13장 3.1절](../Ch13_Standard-Library-and-Modern-C/Concepts_Lecture.ko.md#31-snprintf)). 이렇게 고치면 두 번째 호출은 넘치지 않고 7자까지만 복사되어 `hello, Christo`를 출력한다. 새니타이저는 실행 시간을 늘린다. ASan은 보통 실행을 약 2배 느리게 하고[16], UBSan의 검사는 실행 비용이 작다[15]. 그래서 새니타이저는 디버깅과 테스트용 빌드에서 켠다.

> **[소프트웨어보안]** 스택의 배열이 넘치면 같은 프레임의 다른 지역 변수와, 함수가 반환할 때 돌아갈 주소가 덮어써질 수 있다. 넘치는 내용을 입력으로 정할 수 있으면 공격자가 돌아갈 주소를 바꾸어 프로그램의 실행 흐름을 빼앗을 수 있으므로, 스택 버퍼 오버플로는 대표적인 메모리 안전성 취약점이다.

---

<br>

## 5. 다른 디버거와 IDE

### 5.1 lldb와 gdb의 명령 대응

Visual Studio Code의 C/C++ 디버깅은 Linux에서 gdb를, macOS에서 lldb나 gdb를, Windows에서 Visual Studio의 Windows 디버거나 gdb를 쓴다[17]. 개념은 같고 명령의 이름만 다르므로 한 디버거를 익히면 다른 디버거도 쉽게 쓸 수 있다. 표 4는 LLDB 프로젝트의 대응표[2]에서 이 장이 쓴 명령을 골라 이 장의 예제로 바꾸어 정리한 것이다.

| 하는 일 | gdb | lldb (짧은 형식) |
|:-----|:-----|:-----|
| 프로그램 실행 | `run` | `run` (`r`) |
| 함수에 중단점 | `break average` | `breakpoint set --name average` (`b average`) |
| 줄에 중단점 | `break Example_Average.c:17` | `breakpoint set --file Example_Average.c --line 17` (`b Example_Average.c:17`) |
| 조건부 중단점 | `break Example_Average.c:17 if i == 3` | `breakpoint set --file Example_Average.c --line 17 --condition 'i == 3'` |
| 중단점 목록과 삭제 | `info break`, `delete 1` | `breakpoint list`, `breakpoint delete 1` (`br l`, `br del 1`) |
| 한 줄 실행 | `step`, `next` | `thread step-in`, `thread step-over` (`s`, `n`) |
| 함수에서 나오기 | `finish` | `thread step-out` (`finish`) |
| 백트레이스 | `bt` | `thread backtrace` (`bt`) |
| 프레임 고르기 | `up`, `down`, `frame 2` | `up`, `down`, `frame select 2` (`f 2`) |
| 매개변수와 지역 변수 | `info args`, `info locals` | `frame variable` (`fr v`) |
| 변수 하나 | `p sum` | `frame variable sum` (`p sum`) |
| 16진수로 출력 | `p/x sum` | `frame variable --format x sum` (`fr v -f x sum`) |
| 포인터가 가리키는 배열 | `p *scores@5` | `parray 5 scores` |
| 메모리 읽기 | `x/5dw scores` | `memory read --size 4 --format d --count 5 scores` (`x/5dw scores`) |
| 쓰기 감시점 | `watch b.count` | `watchpoint set variable b.count` (`wa s v b.count`) |

*표 4. gdb와 lldb의 명령 대응*

### 5.2 IDE의 디버거

Visual Studio, Xcode, Visual Studio Code 같은 IDE는 같은 기능을 편집기 화면에서 제공한다. 줄 번호 왼쪽의 여백을 눌러 중단점을 걸고, 도구 모음의 버튼이나 단축키로 실행을 진행하며, 변수와 호출 스택은 창으로 보여 준다[7]. 표 5는 이 장의 명령을 Visual Studio와 Visual Studio Code의 기능에 대응시킨 것이다.

| 이 장의 명령 | Visual Studio | Visual Studio Code |
|:-----|:-----|:-----|
| `breakpoint set` | 여백을 눌러 거는 중단점, 조건부 중단점, 함수 중단점 | 조건부 중단점, 함수 중단점 |
| `step`, `next`, `finish` | Step Into, Step Over, Step Out | 한 줄씩 실행(stepping) |
| `frame variable` | Autos 창(현재 줄 근처에서 쓰는 변수), Locals 창(유효 범위 안의 변수) | Run and Debug 보기의 Variables 영역 |
| `p` | Watch 창 | Watch 영역(중단점에 멈출 때마다 다시 계산), Debug Console(한 번 계산) |
| `thread backtrace`, `frame select` | Call Stack 창(맨 위가 현재 함수) | Call Stack 영역(모든 스레드의 호출 스택) |

*표 5. 이 장의 명령과 IDE 기능의 대응*

Visual Studio의 Autos 창은 현재 줄과 그 앞의 줄에서 쓰는 변수를 보여 주고(C++에서는 앞의 세 줄), Locals 창은 현재 유효 범위에 있는 변수를 보여 준다. Call Stack 창은 맨 위 줄이 현재 함수이고 그 아래가 그 함수를 호출한 함수이며, 줄을 두 번 누르면 그 함수의 소스와 변수로 옮겨 가지만 실행은 진행되지 않는다[7]. 이는 3.3절의 `frame select`와 같다. Visual Studio Code의 Watch 영역에 넣은 식은 중단점에 멈출 때마다 다시 계산되고, Debug Console에 입력한 식은 한 번만 계산된다[17]. 화면은 달라도 멈추기, 따라가기, 살펴보기의 세 가지 일(표 1)은 같으므로, 명령행 디버거에서 익힌 순서를 IDE에서도 그대로 쓸 수 있다.

---

<br>

## 6. 고친 뒤에 확인하기

### 6.1 버그를 다시 일으키는 입력

디버거로 원인을 찾으려면 먼저 버그를 언제든 다시 일으키는 입력과 실행 방법이 있어야 한다. 어떤 입력에서 틀린 결과가 나오는지 모르면 중단점을 어디에 걸지도 정할 수 없다. 버그를 찾는 과정은 대개 다음 순서를 따른다.

1. **재현:** 틀린 결과가 나오는 입력과 실행 명령을 기록하고, 같은 입력으로 몇 번을 실행해도 같은 결과가 나오는지 확인한다.
2. **입력 줄이기:** 버그가 남는 범위에서 입력을 줄인다. 1.3절의 평균 버그는 점수 두 개 `{1, 2}`만으로도 1.5 대신 1.00이 나와 드러난다. 입력이 작을수록 디버거로 따라갈 단계가 적다.
3. **가설 세우고 확인하기:** "합이 틀렸다"와 "나눗셈이 틀렸다"처럼 원인의 후보를 세우고 디버거로 하나씩 확인한다. 2.2절의 `finish`가 합이 맞음을, 3.1절의 `p`가 나눗셈이 틀렸음을 확인하였다.
4. **고치고 다시 실행하기:** 고친 뒤 같은 입력으로 다시 실행하여 결과가 맞는지 확인하고, 그 입력을 6.2절의 테스트로 남긴다.

### 6.2 회귀 테스트

> **용어 정의:** **회귀 테스트(regression test).** 이미 고친 버그가 뒤에 코드를 바꾸었을 때 다시 나타나지 않는지 확인하는 테스트이다.

버그를 고친 뒤에는 그 버그를 드러냈던 입력을 테스트로 남긴다. [Example_AverageTest.c](Example_AverageTest.c)는 고친 `average`를 `assert`([13장 4.1절](../Ch13_Standard-Library-and-Modern-C/Concepts_Lecture.ko.md#41-assert))로 검사한다. `USE_INT_DIVISION`을 정의하여 컴파일하면 고치기 전의 코드가 선택되므로, 테스트가 실제로 버그를 잡는지도 확인할 수 있다. 다음은 파일의 22번 줄부터이다.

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

테스트의 입력은 세 가지 성격을 갖도록 골랐다. 점수가 하나인 경우는 가장 작은 경계이고, `{1, 2}`는 합이 개수로 나누어떨어지지 않는 가장 작은 입력이며, `five`는 처음 버그를 드러낸 입력이다. 고치기 전의 코드에서 첫 번째 검사는 100 / 1이 나누어떨어지므로 통과하고, 두 번째 검사가 실패한다. 나누어떨어지는 입력만으로 테스트하면 정수 나눗셈 버그가 있어도 테스트가 모두 통과할 수 있다는 뜻이다. `assert`가 실패하면 프로그램이 `abort`로 끝나므로 종료 상태는 134이다(12장 1.7절). 실수의 비교에 `==` 대신 오차를 허용하는 `near`를 쓴 것은 81.6이 `double`로 정확히 표현되지 않기 때문이다(3.1절).

`assert`는 `NDEBUG`를 정의하면 아무 일도 하지 않으므로(13장 4.1절), 테스트 프로그램은 `-DNDEBUG` 없이 컴파일한다. 함수를 고칠 때마다 이 테스트를 다시 실행하면, 같은 버그가 다시 들어왔을 때 디버거를 켜기 전에 테스트가 먼저 알려 준다.

---

<br>

## 개념 적용

**T/F 점검:**

| 문장 | 판단과 근거 |
|:-----|:-----|
| `-g` 없이 컴파일한 프로그램에는 lldb로 중단점을 걸 수 없다. | **F.** 함수 이름으로 걸 수 있지만 멈춘 곳이 기계어로 보이고 변수를 볼 수 없다(1.2절). |
| `next`는 현재 줄에 있는 함수 호출 안으로 들어가지 않는다. | **T.** 그 줄의 함수 호출은 멈추지 않고 끝까지 실행된다(2.2절). |
| 조건부 중단점의 조건식은 중단점의 위치에 이를 때마다 계산된다. | **T.** 값이 0이 아닐 때만 멈춘다(2.3절). |
| 백트레이스의 프레임 0은 언제나 `main`이다. | **F.** 프레임 0은 지금 실행 중인 함수이고, 번호가 클수록 그 함수를 호출한 쪽이다(3.3절). |
| `frame select 2`로 프레임을 고르면 실행 위치도 그 함수로 돌아간다. | **F.** 살펴보는 프레임만 바뀌고 실행 위치는 그대로이다(3.3절). |
| 프로그램이 비정상 종료한 함수에 언제나 버그가 있다. | **F.** 4.1절처럼 잘못된 값을 넘긴 호출한 쪽에 원인이 있을 수 있다. |
| 감시점은 값을 바꾸는 문장을 미리 알아야 쓸 수 있다. | **F.** 값이 바뀌는 곳을 몰라도 바뀌는 순간에 멈춘다(4.2절). |
| UBSan은 범위 밖 인덱스를 보고한 뒤에도 실행을 계속할 수 있다. | **T.** 대부분의 검사는 보고한 뒤 실행을 계속한다(4.3절). |

---

<br>

## 요약

| 개념 | 핵심 요약 |
|:-----|:-----|
| 디버거 | 코드를 고치지 않고 실행을 멈추고, 따라가고, 상태를 살펴보는 도구이다. |
| 디버그 정보와 최적화 | `-g`가 기계어와 소스를 잇고 `-O0`에서 가장 잘 동작하며, 최적화하면 변수가 없어지거나 중단점에 멈추지 않을 수 있다. |
| lldb의 명령 형식 | `명사 동사 옵션 인수` 형식이며 구별되는 앞부분만 쓰거나 gdb와 같은 별칭을 쓸 수 있다. |
| 중단점 | 함수 이름이나 파일과 줄로 걸며, `->`가 가리키는 줄은 아직 실행되지 않은 다음 줄이다. |
| 한 줄 실행 | `step`은 함수 안으로 들어가고, `next`는 호출을 건너뛰며, `finish`는 반환값을 보이며 함수에서 나온다. |
| 조건부 중단점 | 조건식이 참인 회차에만 멈추어 반복문의 특정 회차를 바로 살펴본다. |
| 변수와 식 | `frame variable`로 변수를 보고 `p`로 함수 호출을 포함한 식을 계산하며, lldb는 식을 C++로 계산한다. |
| 배열과 메모리 | 포인터가 가리키는 배열은 `parray`로, 메모리는 `memory read`(`x`)로 본다. |
| 호출 스택 | 백트레이스는 프레임 0인 현재 함수부터 호출한 함수를 차례로 보이며, `up`, `down`, `frame select`로 살펴볼 프레임을 고른다. |
| 비정상 종료 | 디버거 안에서 실행하면 오류가 난 순간에 멈추고, 백트레이스를 따라 호출한 쪽에서 잘못된 값이 생긴 곳을 찾는다. |
| 감시점 | 값이 바뀌는 순간 멈추어 범위 밖 쓰기처럼 다른 변수를 몰래 바꾸는 문장을 찾으며, 지역 변수의 감시점은 함수가 반환하기 전에 지운다. |
| 새니타이저 | UBSan과 ASan이 오류를 보고하는 순간 lldb가 멈추므로 두 도구를 함께 쓰며, 스택 버퍼 오버플로는 크기를 지정하는 함수로 고친다. |
| gdb와 IDE | 같은 개념을 다른 명령 이름이나 화면의 창으로 제공한다. |
| 재현과 회귀 테스트 | 버그를 일으키는 가장 작은 입력을 찾고, 고친 뒤에는 그 입력을 `assert` 테스트로 남긴다. |

---

<br>

## 점검 문제

1. **빌드 옵션:** `clang -g -O2`로 컴파일한 1.3절의 예제에서 `sum_scores`에 중단점을 걸었더니 위치가 2개로 잡혔지만 한 번도 멈추지 않고 프로그램이 끝났다. 이유와 고치는 방법을 쓰라.

   <details>
   <summary>정답</summary>

   최적화로 `sum_scores`가 `average`에 인라인되어 위치가 두 곳으로 잡혔고, 배열이 상수여서 컴파일러가 평균을 컴파일 시점에 계산해 두었으므로 그 코드가 실행되지 않았다. `-g -O0`으로 다시 컴파일하면 소스의 줄에서 멈추고 변수도 볼 수 있다.

   </details>

2. **조건부 중단점:** `prog.c`의 42번 줄이 반복문의 본문 `total += f(k);`이다. `k`가 999인 회차에만 멈추는 lldb 명령과 gdb 명령을 쓰라.

   <details>
   <summary>정답</summary>

   lldb는 `breakpoint set --file prog.c --line 42 --condition 'k == 999'`이고, gdb는 `break prog.c:42 if k == 999`이다. 두 디버거 모두 42번 줄에 이를 때마다 `k == 999`를 계산하여 참일 때만 멈춘다.

   </details>

3. **`step`과 `next`:** 2.1절처럼 `average`의 24번 줄 `return sum_scores(scores, n) / n;`에서 멈추었다. 이 자리에서 (a) `step`을 실행할 때와 (b) `next`를 실행할 때 각각 어디에서 멈추는지 쓰라.

   <details>
   <summary>정답</summary>

   (a) `step`은 `sum_scores` 안으로 들어가 첫 줄인 15번 줄(`int sum = 0;`)에서 멈춘다. (b) `next`는 `sum_scores` 호출, 나눗셈, 반환을 모두 실행한다. `average`의 다음 줄은 없고 함수가 반환하므로, 호출한 `main`의 30번 줄로 돌아가 반환값을 `avg`에 대입하는 자리에서 멈춘다.

   </details>

4. **백트레이스 읽기:** 다음 백트레이스에서 (a) `parse_line`을 호출한 함수와 줄을 쓰고, (b) 그 함수의 지역 변수를 보려면 어떤 명령을 실행해야 하는지 쓰라.

   ```text
   * frame #0: prog`parse_line(line="x=3") at prog.c:51:9
     frame #1: prog`load_config(path="app.conf") at prog.c:88:13
     frame #2: prog`main(argc=2, argv=0x000000016fdfe8b8) at prog.c:120:5
   ```

   <details>
   <summary>정답</summary>

   (a) `load_config`가 `prog.c`의 88번 줄에서 `parse_line`을 호출하였다. (b) `up`(또는 `frame select 1`)으로 프레임 1을 고른 뒤 `frame variable`을 실행한다. 실행 위치는 바뀌지 않는다.

   </details>

5. **감시점의 순서:** 4.2절에서 lldb를 시작하자마자, 즉 `run`하기 전에 `watchpoint set variable b.count`를 입력하면 오류가 난다. 이유와 바른 순서를 쓰라.

   <details>
   <summary>정답</summary>

   `b`는 `main`의 지역 변수이므로 프로그램이 실행되어 `main`의 프레임이 만들어진 뒤에야 메모리에 존재한다. 실행 중인 프로세스가 없으면 lldb는 `error: Command requires a current process.`를 낸다. `main` 안의 줄(27번 줄)에 중단점을 걸고 `run`하여 멈춘 뒤 감시점을 걸고 `continue`한다.

   </details>

6. **ASan 보고서 읽기:** 4.3절의 보고서에 나온 `WRITE of size 12`와 `[32, 40) 'buf'`, `offset 40`을 해석하고, 배열 밖으로 몇 바이트를 썼는지 쓰라.

   <details>
   <summary>정답</summary>

   `strcpy`가 `"Christopher"`의 11자와 널 문자를 합한 12바이트를 쓰려 했다. `buf`는 프레임 안의 32번째부터 39번째 바이트까지 8바이트를 차지하는데, 쓰기가 40번째 바이트에 닿아 넘쳤다. 배열 밖으로 쓴 바이트는 12 - 8 = 4바이트이다.

   </details>

7. **버그 찾기:** 다음 함수는 가끔 엉뚱한 값을 반환한다. 원인을 찾는 방법과 고치는 방법을 쓰라.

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
   <summary>정답</summary>

   `count`를 초기화하지 않아 이전에 메모리에 있던 값에 더한다. clang에 `-Wall`을 주면 디버거를 켜기 전에 `variable 'count' is uninitialized when used here` 경고로 드러난다. 디버거에서는 함수에 중단점을 걸고 반복문에 들어가기 전에 `frame variable count`를 실행하면 정해지지 않은 값이 보인다(우연히 0일 수도 있다). `int count = 0;`으로 고친다.

   </details>

8. **회귀 테스트의 입력:** 6.2절의 테스트에 `average(one, 1)`만 있고 `average(two, 2)`가 없다면 어떤 문제가 생기는지 쓰라.

   <details>
   <summary>정답</summary>

   100 / 1은 나누어떨어지므로 정수 나눗셈 버그가 있는 코드에서도 100이 나와 검사를 통과한다. `five`의 검사가 남아 있으면 버그는 잡히지만, 합이 개수로 나누어떨어지지 않는 가장 작은 입력 `{1, 2}`가 없으면 실패를 일으키는 입력이 길어져 원인을 따라가기가 어려워진다. 나누어떨어지는 입력만으로 된 테스트는 버그가 있어도 모두 통과할 수 있다.

   </details>

---

<br>

## 참고 문헌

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
