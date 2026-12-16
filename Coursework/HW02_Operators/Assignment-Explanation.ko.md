# HW2 과제 해설 — 연산자

[레포지토리 안내](../../README.ko.md) | [English](Assignment-Explanation.md) | [한국어](Assignment-Explanation.ko.md)

> **최종 수정일:** 2026-12-17
>
> 문제풀이 중심의 C언어 연습, 김용일과 강문설, Ch 3

> **학습 목표:**
> 1. `printf`로 정수를 10진수, 8진수, 16진수로 출력할 수 있다
> 2. 필드 폭과 정밀도(`%6d`, `%6.1lf`)로 출력의 자릿수를 맞출 수 있다
> 3. 정수 입력의 평균을 실수로 구할 수 있다
> 4. 입력, 산술 연산, 형식화된 출력을 조합하여 간단한 계산 프로그램을 설계할 수 있다

**문항 출처:** 이종욱 교수, 컴퓨터언어실습Ⅰ (DCCS103-03)

---

## 목차

- [1. 과제 구성과 실행 방법](#1-과제-구성과-실행-방법)
- [2. 문제 1: 값의 n진수 출력](#2-문제-1-값의-n진수-출력)
  - [2.1 문제](#21-문제)
  - [2.2 풀이](#22-풀이)
  - [2.3 실행 결과와 경계 조건](#23-실행-결과와-경계-조건)
- [3. 문제 2: 연산의 기본](#3-문제-2-연산의-기본)
  - [3.1 문제](#31-문제)
  - [3.2 풀이](#32-풀이)
  - [3.3 실행 결과와 경계 조건](#33-실행-결과와-경계-조건)
- [4. 문제 3: 자유 코드](#4-문제-3-자유-코드)
  - [4.1 문제](#41-문제)
  - [4.2 풀이](#42-풀이)
  - [4.3 실행 결과와 경계 조건](#43-실행-결과와-경계-조건)

---

<br>

## 1. 과제 구성과 실행 방법

> **풀어 보기:** 이 문서는 정답과 풀이를 담고 있다. 먼저 [과제 안내문](Original/Assignment.ko.md)의 문제를 직접 풀어 본 뒤 읽는다.

입력받은 정수를 여러 진법으로 출력하고(문제 1), 세 정수의 합과 평균을 자릿수를 맞추어 출력하며(문제 2), 지금까지 배운 입출력과 연산을 활용한 프로그램을 자유롭게 작성하는(문제 3) 과제이다. 문제 1과 2는 교재 3장(입출력문)의 연습 문제에서 나왔다.

```text
Coursework/HW02_Operators/
├── Assignment-Explanation.ko.md   # this document (Korean)
├── Assignment-Explanation.md      # this document (English)
├── Original/
│   ├── Assignment.ko.md           # assignment handout (Korean)
│   └── Assignment.md              # assignment handout (English)
└── Solution/
    ├── Q1.c                       # Problem 1: printing a value in different bases
    ├── Q2.c                       # Problem 2: basic arithmetic
    └── Q3.c                       # Problem 3: free code (cafe revenue calculator)
```

*그림 1. HW2 과제의 디렉토리 구성*

세 프로그램은 Visual Studio(MSVC)에서 작성되어 입력에 `scanf_s`를 쓴다. `scanf_s`는 MSVC가 제공하는 함수이고 gcc와 clang이 쓰는 표준 라이브러리 대부분에는 없으므로, 다른 환경에서는 코드를 바꾸지 않고 `-Dscanf_s=scanf` 옵션으로 `scanf`로 대체하여 컴파일한다. 숫자를 읽는 `%d`에서는 두 함수의 동작이 같다. 각 프로그램은 다음과 같이 컴파일하고 실행한다.

```bash
cd Coursework/HW02_Operators/Solution
gcc -std=c99 -Wall -Dscanf_s=scanf -o Q1 Q1.c
./Q1
```

과제 문서의 실행 예시 끝에 있는 `Program ended with exit code: 0`은 프로그램의 출력이 아니라 Xcode 콘솔이 덧붙이는 종료 메시지이다.

---

<br>

## 2. 문제 1: 값의 n진수 출력

### 2.1 문제

**교재 문항:** 3장 연습 문제 7번

실행 예시를 참고하여 변수 `no`에 사용자로부터 임의의 양의 정수값을 입력받은 후 해당 값을 10진수, 8진수, 16진수 형태로 출력하라.

**실행 예시:**

```text
enter no: 10
10, 012, 0xa

Program ended with exit code: 0
```

### 2.2 풀이

**접근 방법:** 값은 하나만 저장하고, 진법은 출력할 때 `printf`의 변환 지정자로 고른다. 정수는 메모리에 2진수로 저장될 뿐이며 10진수, 8진수, 16진수는 그 값을 글자로 나타내는 방법의 차이이기 때문이다.

- **변환 지정자:** `%d`는 10진수, `%o`는 8진수, `%x`는 소문자 16진수로 출력한다.
- **`#` 플래그:** `%#o`는 8진수 앞에 `0`을, `%#x`는 16진수 앞에 `0x`를 붙인다. 이 접두사는 C 소스 코드에서 8진수와 16진수 정수 상수를 쓰는 표기(`012`, `0xa`)와 같다.
- **인자:** 세 변환이 모두 같은 변수를 출력하므로 `no`를 세 번 넘긴다.

**코드:** [Solution/Q1.c](Solution/Q1.c)

```c
/**
 * @file    A10303-1_C04Q1.c
 * @brief   Q1. Print a Value in Base n
 * @author  Cheolwon Park
 * @date    2024-03-20
 * 
 * @note    Note that scanf_s used in this source code may not run in IDEs
 *	    other than Visual Studio.
 */

#include <stdio.h>

int main()
{
	int no;
	printf("enter no: ");
	scanf_s(" %d", &no);
	printf("%d, %#o, %#x", no, no, no);
}
```

### 2.3 실행 결과와 경계 조건

**실행 결과:** 10은 8진수로 1 × 8 + 2 = `012`, 16진수로 `0xa`이다. 출력 끝에 줄바꿈을 출력하지 않는다.

```text
enter no: 10
10, 012, 0xa
enter no: 255
255, 0377, 0xff
```

> **주의:** **0과 음수.** `#` 플래그는 값이 0이면 `0x` 접두사를 붙이지 않으므로 0은 `0, 0, 0`으로 출력된다. 또 `%o`와 `%x`는 `unsigned int` 인자를 기대하므로, 문제의 가정과 달리 음수를 입력하면 그 비트 패턴을 부호 없는 수로 해석한 값이 출력된다. 32비트 `int`에서 -10은 $2^{32} - 10$으로 해석되어 `037777777766`, `0xfffffff6`이 된다.

```text
enter no: 0
0, 0, 0
enter no: -10
-10, 037777777766, 0xfffffff6
```

---

<br>

## 3. 문제 2: 연산의 기본

### 3.1 문제

**교재 문항:** 3장 연습 문제 9번

실행 예시를 참고하여 정수 3개를 사용자로부터 입력받은 후, 합과 평균을 계산하여 출력하라. 평균은 실수값으로 나와야 한다.

**실행 예시:**

```text
Enter 3 values: 1 2 4
     1
     2
     4
--------
     7
   2.3

Program ended with exit code: 0
```

### 3.2 풀이

**접근 방법:** 합은 정수로 계산하고, 평균은 실수 나눗셈으로 구하며, 모든 수를 폭 6의 오른쪽 정렬로 출력하여 일의 자리를 맞춘다.

- **합:** `sum = first + second + third;`로 정수 합을 구한다.
- **평균:** `sum / 3.0`은 실수 리터럴 `3.0` 때문에 `sum`이 `double`로 변환되어 실수 나눗셈이 된다. `sum / 3`으로 쓰면 7 / 3 = 2의 정수 나눗셈이 되어 소수 부분을 잃는다.
- **정렬:** `%6d`는 정수를 최소 6칸에 오른쪽 정렬로 출력하고, `%6.1lf`는 소수점 아래 1자리까지 반올림한 실수를 최소 6칸에 출력한다. 2.333...은 `2.3`이 되어 앞에 공백 3칸이 붙는다.

**코드:** [Solution/Q2.c](Solution/Q2.c)

```c
/**
 * @file    A10303-1_C04Q2.c
 * @brief   Q2. Basic Operations
 * @author  Cheolwon Park
 * @date    2024-03-23
 * 
 * @note    Note that scanf_s used in this source code may not run in IDEs
 *	    other than Visual Studio.
 */

#include <stdio.h>

int main()
{
	int first, second, third, sum;
	printf("Enter 3 values: ");
	scanf_s(" %d %d %d", &first, &second, &third);
	sum = first + second + third;
	printf("%6d \n", first);
	printf("%6d \n", second);
	printf("%6d \n", third);
	printf("-------- \n");
	printf("%6d \n", sum);
	printf("%6.1lf \n", sum / 3.0);
}
```

### 3.3 실행 결과와 경계 조건

**실행 결과:** 각 형식 문자열이 `" \n"`으로 끝나므로 모든 줄 끝에 공백이 하나 남는다.

```text
Enter 3 values: 1 2 4
     1 
     2 
     4 
-------- 
     7 
   2.3 
```

> **참고:** 필드 폭은 최소 너비이므로, 출력할 글자 수가 6을 넘으면 잘리지 않고 그대로 출력되어 정렬이 어긋난다. 평균이 `33334.7`처럼 7글자이면 다른 줄보다 한 칸 길어진다.

```text
Enter 3 values: 100000 -3 7
100000 
    -3 
     7 
-------- 
100004 
33334.7 
```

---

<br>

## 4. 문제 3: 자유 코드

### 4.1 문제

지금까지 학습한 내용을 활용해 자유롭게 코드를 작성하고, 왜 해당 코드를 작성했는지 설명하라. 강의 내용을 얼마나 이해했는지 스스로 정리하는 것이 목적이다.

### 4.2 풀이

**작성 의도:** 예비 카페 창업자가 메뉴 가격과 예상 판매량을 넣으면 메뉴판, 매출 전표, 목표 매출과의 차이를 보여 주는 매출 계산 프로그램을 작성하였다. 이 과제까지 배운 변수 선언, `scanf`를 이용한 입력, 산술 연산, `printf`의 필드 폭 지정, 정수와 실수 나눗셈의 구분을 한 프로그램에서 모두 쓰도록 주제를 골랐다.

- **변수 설계:** 음료 3종(아메리카노, 바닐라 라떼, 한라봉 에이드)과 빵 3종(블루베리 베이글, 딸기 케이크, 치킨 샌드위치)의 가격과 판매 개수를 각각 `int` 변수에 저장하고, 음료와 빵의 총매출, 총판매 개수, 목표 매출을 별도 변수로 둔다. 변수 이름은 메뉴 이름의 약자(`amer`, `vala`, `hala`, `blba`, `stca`, `chsa`)이다.
- **입력 단계:** 목표 매출, 메뉴별 가격 6개, 메뉴별 판매 개수 6개를 차례로 입력받는다. 가격을 입력받은 뒤에는 `%5d`로 가격을 정렬한 메뉴판을 출력한다.
- **계산 단계:** 메뉴별 매출은 가격 × 개수이고, 음료와 빵 각각의 총매출과 총판매 개수는 세 메뉴의 합이다.
- **출력 단계:** 메뉴별로 `가격 * 개수 => 매출`을 `%5d`, `%4d`, `%8d`로 정렬하여 출력하고, 메뉴당 평균 판매 개수와 평균 매출은 `/ 3.0`으로 실수 나눗셈을 하여 `%.1lf`로 출력한다. 마지막으로 전체 판매 개수와 총매출, 목표 매출에서 총매출을 뺀 차이를 출력한다.

**코드:** [Solution/Q3.c](Solution/Q3.c)

```c wide-ok
/**
 * @file    A10303-1_C04Q3.c
 * @brief   Q3. Free Code
 * @author  Cheolwon Park
 * @date    2024-03-23
 * 
 * @note    Note that scanf_s used in this source code may not run in IDEs
 *	    other than Visual Studio.
 */

#include <stdio.h>

int main()
{
	int amer, vala, hala;     // prices of (drinks) Americano, Vanilla Latte, Hallabong Ade, in that order
	int amer_amount, vala_amount, hala_amount;     // quantities of the drink items
	int drink, drink_amount;     // total sales amount and total quantity sold of the drink items, in that order

	int blba, stca, chsa;     // prices of (bread) Blueberry Bagel, Strawberry Cake, Chicken Sandwich, in that order
	int blba_amount, stca_amount, chsa_amount;     // quantities of the bread items
	int bread, bread_amount;     // total sales and total quantity sold of the bread items, in that order

	int target;     // target sales

	printf("============================= * ============================= \n");
	printf("안녕하세요. 예비 카페 창업주들을 위한 매출 계산 프로그램입니다. \n");
	printf("매출 예상에 쓰일 메뉴는 총 6개이며, 음료 3개와 빵 3개입니다. \n\n");
	printf(" [ 음료 메뉴판 ]                [ 빵 메뉴판 ] \n");
	printf(" 아메리카노                     블루베리 베이글 \n");
	printf(" 바닐라 라떼                    딸기 케이크 \n");
	printf(" 한라봉 에이드                  치킨 샌드위치 \n");
	printf("============================= * ============================= \n\n");

	printf("목표 매출은 얼마인가요? \n");
	scanf_s(" %d", &target);
	printf("이제 각 메뉴의 금액을 설정해주세요. \n");

	printf("\n아메리카노는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) \n");
	scanf_s(" %d", &amer);
	printf("\n바닐라 라떼는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) \n");
	scanf_s(" %d", &vala);
	printf("\n한라봉 에이드는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) \n");
	scanf_s(" %d", &hala);
	printf("\n블루베리 베이글은 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) \n");
	scanf_s(" %d", &blba);
	printf("\n딸기 케이크는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) \n");
	scanf_s(" %d", &stca);
	printf("\n치킨 샌드위치는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) \n");
	scanf_s(" %d", &chsa);

	printf("\n설정하신 가격을 바탕으로 메뉴판을 완성했습니다. \n\n");
	printf("============================= * ============================= \n");
	printf(" [ 음료 메뉴판 ]                [ 빵 메뉴판 ] \n");
	printf(" 아메리카노     %5d원         블루베리 베이글  %5d원 \n", amer, blba);
	printf(" 바닐라 라떼    %5d원         딸기 케이크      %5d원 \n", vala, stca);
	printf(" 한라봉 에이드  %5d원         치킨 샌드위치    %5d원 \n", hala, chsa);
	printf("============================= * ============================= \n\n");

	printf("이제 예상되는 판매 개수를 설정해주세요. \n");

	printf("\n아메리카노는 몇 잔을 판매할까요? (양의 정수만 입력, 최대 9,999잔) \n");
	scanf_s(" %d", &amer_amount);
	printf("\n바닐라 라떼는 몇 잔을 판매할까요? (양의 정수만 입력, 최대 9,999잔) \n");
	scanf_s(" %d", &vala_amount);
	printf("\n한라봉 에이드는 몇 잔을 판매할까요? (양의 정수만 입력, 최대 9,999잔) \n");
	scanf_s(" %d", &hala_amount);
	printf("\n블루베리 베이글은 몇 개를 판매할까요? (양의 정수만 입력, 최대 9,999개) \n");
	scanf_s(" %d", &blba_amount);
	printf("\n딸기 케이크는 몇 개를 판매할까요? (양의 정수만 입력, 최대 9,999개) \n");
	scanf_s(" %d", &stca_amount);
	printf("\n치킨 샌드위치는 몇 개를 판매할까요? (양의 정수만 입력, 최대 9,999개) \n");
	scanf_s(" %d", &chsa_amount);

	drink_amount = amer_amount + vala_amount + hala_amount;
	drink = amer * amer_amount + vala * vala_amount + hala * hala_amount;

	bread_amount = blba_amount + stca_amount + chsa_amount;
	bread = blba * blba_amount + stca * stca_amount + chsa * chsa_amount;

	printf("\n\n\n\n설정하신 가격을 바탕으로 매출전표를 완성했습니다. \n\n");
	printf("======================= * ======================= \n");
	printf("[ 음료 매출 ] \n\n");
	printf("아메리카노       %5d원 * %4d잔 => %8d원 \n", amer, amer_amount, amer * amer_amount);
	printf("바닐라 라떼      %5d원 * %4d잔 => %8d원 \n", vala, vala_amount, vala * vala_amount);
	printf("한라봉 에이드    %5d원 * %4d잔 => %8d원 \n\n", hala, hala_amount, hala * hala_amount);
	printf("음료는 총 %d잔을 판매하였고, 한 메뉴당 평균 판매 잔수는 %.1lf잔입니다. \n", drink_amount, drink_amount / 3.0);
	printf("음료 매출은 총 %d원이고, 메뉴당 평균 매출은 약 %.1lf원입니다. \n\n", drink, drink / 3.0);

	printf("[ 빵 매출 ] \n\n");
	printf("블루베리 베이글  %5d원 * %4d개 => %8d원 \n", blba, blba_amount, blba * blba_amount);
	printf("딸기 케이크      %5d원 * %4d개 => %8d원 \n", stca, stca_amount, stca * stca_amount);
	printf("치킨 샌드위치    %5d원 * %4d개 => %8d원 \n\n", chsa, chsa_amount, chsa * chsa_amount);
	printf("빵은 총 %d개를 판매하였고, 한 메뉴당 평균 판매 개수는 %.1lf개입니다. \n", bread_amount, bread_amount / 3.0);
	printf("빵 매출은 총 %d원이고, 메뉴당 평균 매출은 약 %.1lf원입니다. \n\n", bread, bread / 3.0);

	printf("음료와 빵은 총 %d개를 판매하였고, 총 매출은 %d원입니다. \n", drink_amount + bread_amount, drink + bread);
	printf("======================= * ======================= \n\n");

	printf("목표 매출과 %9d원 만큼 차이납니다. \n", target - (drink + bread));
}
```

### 4.3 실행 결과와 경계 조건

**실행 결과:** 목표 매출 1,500,000원, 가격 4,500원, 5,500원, 6,000원, 3,500원, 6,500원, 7,000원, 판매 개수 100, 50, 40, 30, 20, 25를 입력한 결과이다. 음료 매출은 450,000 + 275,000 + 240,000 = 965,000원, 빵 매출은 105,000 + 130,000 + 175,000 = 410,000원으로 총매출은 1,375,000원이고, 목표 매출과의 차이는 125,000원이다. 메뉴당 평균 판매 잔수 190 / 3 = 63.333...은 `63.3`으로 출력된다.

```text wide-ok
============================= * ============================= 
안녕하세요. 예비 카페 창업주들을 위한 매출 계산 프로그램입니다. 
매출 예상에 쓰일 메뉴는 총 6개이며, 음료 3개와 빵 3개입니다. 

 [ 음료 메뉴판 ]                [ 빵 메뉴판 ] 
 아메리카노                     블루베리 베이글 
 바닐라 라떼                    딸기 케이크 
 한라봉 에이드                  치킨 샌드위치 
============================= * ============================= 

목표 매출은 얼마인가요? 
1500000
이제 각 메뉴의 금액을 설정해주세요. 

아메리카노는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) 
4500

바닐라 라떼는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) 
5500

한라봉 에이드는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) 
6000

블루베리 베이글은 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) 
3500

딸기 케이크는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) 
6500

치킨 샌드위치는 얼마에 판매할까요? (양의 정수만 입력, 최대 99,999원) 
7000

설정하신 가격을 바탕으로 메뉴판을 완성했습니다. 

============================= * ============================= 
 [ 음료 메뉴판 ]                [ 빵 메뉴판 ] 
 아메리카노      4500원         블루베리 베이글   3500원 
 바닐라 라떼     5500원         딸기 케이크       6500원 
 한라봉 에이드   6000원         치킨 샌드위치     7000원 
============================= * ============================= 

이제 예상되는 판매 개수를 설정해주세요. 

아메리카노는 몇 잔을 판매할까요? (양의 정수만 입력, 최대 9,999잔) 
100

바닐라 라떼는 몇 잔을 판매할까요? (양의 정수만 입력, 최대 9,999잔) 
50

한라봉 에이드는 몇 잔을 판매할까요? (양의 정수만 입력, 최대 9,999잔) 
40

블루베리 베이글은 몇 개를 판매할까요? (양의 정수만 입력, 최대 9,999개) 
30

딸기 케이크는 몇 개를 판매할까요? (양의 정수만 입력, 최대 9,999개) 
20

치킨 샌드위치는 몇 개를 판매할까요? (양의 정수만 입력, 최대 9,999개) 
25




설정하신 가격을 바탕으로 매출전표를 완성했습니다. 

======================= * ======================= 
[ 음료 매출 ] 

아메리카노        4500원 *  100잔 =>   450000원 
바닐라 라떼       5500원 *   50잔 =>   275000원 
한라봉 에이드     6000원 *   40잔 =>   240000원 

음료는 총 190잔을 판매하였고, 한 메뉴당 평균 판매 잔수는 63.3잔입니다. 
음료 매출은 총 965000원이고, 메뉴당 평균 매출은 약 321666.7원입니다. 

[ 빵 매출 ] 

블루베리 베이글   3500원 *   30개 =>   105000원 
딸기 케이크       6500원 *   20개 =>   130000원 
치킨 샌드위치     7000원 *   25개 =>   175000원 

빵은 총 75개를 판매하였고, 한 메뉴당 평균 판매 개수는 25.0개입니다. 
빵 매출은 총 410000원이고, 메뉴당 평균 매출은 약 136666.7원입니다. 

음료와 빵은 총 265개를 판매하였고, 총 매출은 1375000원입니다. 
======================= * ======================= 

목표 매출과    125000원 만큼 차이납니다. 
```

> **주의:** **차이의 부호와 정수 범위.** 차이는 `target - (drink + bread)`이므로 총매출이 목표를 넘으면 음수가 된다. 목표 매출을 1,000,000원으로 하면 마지막 줄은 `목표 매출과   -375000원 만큼 차이납니다.`가 되어, 목표를 초과했다는 뜻을 부호로만 나타낸다. 또 안내 문구가 허용하는 최댓값(가격 99,999원, 판매 9,999개)을 넣으면 메뉴 하나의 매출 999,890,001원은 `int`에 들어가지만, 세 메뉴의 합 2,999,670,003원은 32비트 `int`의 최댓값 2,147,483,647을 넘어 오버플로가 일어난다. 큰 금액을 다루려면 `long long`을 쓴다.
