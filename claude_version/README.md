# TIME TO GO — Claude 버전 코드

최종 기획안(2026-11-30)만 보고 새로 작성한 코드다. 이전 코드 모음은 참고하지 않았다.
수업 실습 프로젝트(IAR, μC/OS-II, 수업 BSP 드라이버)에 파일을 넣어 빌드하는 구조다.

표기 규칙: **라떼**, 범위는 **1~30분**.

## 폴더

| 경로 | 내용 |
|---|---|
| `src/app_TimeToGo.c` | `main()`과 응용 Task 10개. 수업 `app_ExNN_*.c` 대신 넣는 파일 |
| `src/ttg_core.c/.h` | 주문·시간 계산 (제조시간, 예상 수령시간, FIFO, 등록, 완료) |
| `src/ttg_ui.c/.h` | 고객 화면 단계 (초기, 시간 설정, 메뉴, 종류, 확인, 결과 3초) |
| `src/ttg_view.c/.h` | GLCD 128×64 화면 그리기(한글, 픽셀 그림), 문자 LCD 두 줄 |
| `src/ttg_font.c/.h`, `src/ttg_text.h` | 한글 글꼴과 화면 문구 (자동 생성) |
| `src/ttg_config.h` | 보드에 맞춰 바꾸는 값 (키 배열, 핀, 우선순위, UART 방식) |
| `test/` | PC 자동 테스트, 화면 미리보기, 문법 검사용 가짜 헤더 |
| `tools/` | 글꼴·문구 생성기, 미리보기 이미지 생성기 |
| `docs/glcd_preview.png` | GLCD 화면 미리보기 (PC 렌더링, 실물 사진 아님) |
| `font/` | Galmuri9 글꼴 원본과 라이선스(OFL) |

`ttg_core`, `ttg_ui`, `ttg_view`는 보드·RTOS 코드를 전혀 부르지 않는다. 그래서 PC에서 그대로 테스트할 수 있고, 다른 팀원 코드와 합칠 때도 이 부분은 따로 떼어 쓸 수 있다.

## 수업 프로젝트에 넣는 방법 (IAR)

1. **5.13 비동기 통신(Ex13) 프로젝트**를 복사해 기반으로 쓴다. COMMRTOS와 USART1 인터럽트가 이미 들어 있다.
2. 빌드 목록에서 `app_Ex13_Comm.c`를 빼고 `src/`의 `.c` 파일 5개를 넣는다.
   - `app_TimeToGo.c`, `ttg_core.c`, `ttg_ui.c`, `ttg_view.c`, `ttg_font.c`
3. 프로젝트 Include 경로에 `src/` 폴더를 추가한다.
4. `os_cfg.h`를 확인한다. 맞지 않으면 빌드할 때 한글 오류 메시지로 알려 준다.

| 항목 | 필요한 값 |
|---|---|
| `OS_TICKS_PER_SEC` | 1000 (수업 SysTick 1ms) |
| `OS_LOWEST_PRIO` | 22 이상 |
| `OS_MAX_TASKS` | 11 이상 |
| `OS_MAX_EVENTS` | 12 이상 |
| `OS_MAX_QS` | 3 이상 |
| `OS_MUTEX_EN`, `OS_FLAG_EN`, `OS_Q_EN`, `OS_MBOX_EN`, `OS_SEM_EN` | 1 |
| `OS_TASK_CREATE_EXT_EN`, `OS_SCHED_LOCK_EN` | 1 |

- 수업 `key.c`가 프로젝트에 있어도 된다. `KeyInit()`을 부르지 않으므로 수업 키 스캔 Task는 만들어지지 않는다. 이 코드는 버튼을 직접 읽는다(아래 참고).
- `printf`는 수업 BSP에서 GLCD로 출력되므로 쓰지 않는다. UART 출력은 `CommPutChar`로만 한다.
- COMMRTOS가 없는 프로젝트라면 `ttg_config.h`에서 `TTG_UART_USE_COMMRTOS`를 0으로 바꾼다. 이때 `stm32f10x_it.c`의 USART1 수신 인터럽트는 꺼져 있어야 한다.

## 보드에서 처음 확인할 것

PC 터미널을 USART1 9600bps, 8N1로 연결한다.

1. `KEYLOG ON`을 보내고 S3~S18을 하나씩 누른다. `KEY RAW 0 -> S3`처럼 나온다.
   - S번호가 다르게 나오면 `ttg_config.h`의 `TTG_KEYMAP` 순서를 고친다. 스캔 코드는 수업 `KEY.C`와 같은 `행×4+열`이다.
2. S19, S20을 눌러 `KEY S19`, `KEY S20`이 나오는지 본다. S19는 PD10(수업 5.6 예제)이고, S20은 PD11로 가정했다.
3. `SW`를 보내 SW1, SW2를 움직이며 ON/OFF가 맞게 바뀌는지 본다. SW1은 PC6(수업 5.9 예제)이고, SW2는 PC7로 가정했다.
4. 다르면 `ttg_config.h`의 핀 값만 바꾸면 된다.

## UART 명령 (관리자 PC)

| 명령 | 동작 |
|---|---|
| `SKILL HIGH` / `SKILL MID` / `SKILL LOW` | 직원 숙련도 변경. 변경 후 접수한 주문에만 적용 |
| `STATUS` | 가상시계, 숙련도, 접수/완료 건수, 제조 중 주문과 남은 시간 |
| `QUEUE` | 주문 001~010 전체: 상태, 메뉴, 종류, 고정 숙련도, 제조시간, 남은 시간 |
| `STAT` | μC/OS-II 버전, Task 수, CPU 사용률, 초당 문맥 전환, Task별 스택 사용량 |
| `SW` | SW1·SW2 현재 상태 |
| `KEYLOG ON` / `KEYLOG OFF` | 버튼을 누를 때마다 스캔 코드와 S번호 출력 |
| `HELP` | 명령 목록 |

소문자로 보내도 된다.

## 응용 Task 10개

| 기획안 | Task | 우선순위 | 하는 일 |
|---|---|---|---|
| T6 | Task_Clock | 10 | 10ms마다 공통 가상시계 갱신 = (현실 경과 ms) × 6. 매번 OSTimeGet에서 다시 계산해 오차가 쌓이지 않음. 갱신 후 Kitchen을 깨움 |
| T5 | Task_Kitchen | 11 | 제조 중 음료의 남은 시간이 0이 되면 READY로 바꾸고, 완료 번호를 Scheduler·Alert에 전달 |
| T1 | Task_Input | 12 | 부팅 시 SW1·SW2로 숙련도 결정. 10ms마다 버튼 읽기, 30ms 안정 확인, 누를 때 1회만 전달 |
| T3 | Task_Scheduler | 13 | 주문 배열을 바꾸는 유일한 Task. 최종 ENTER 판정과 등록을 같은 시점에, 다음 음료 시작, 숙련도 변경 |
| T2 | Task_Order | 14 | 고객 화면 단계 처리, 결과 화면 3초 후 초기 화면 |
| T4 | Task_Estimator | 15 | 100ms마다 6개 메뉴 예상 수령시간 계산 |
| T8 | Task_Alert | 16 | 완료 번호를 받으면 LED 4개와 부저를 현실 3초 켬 |
| T7 | Task_Display | 17 | GLCD와 문자 LCD의 유일한 출력 주체. 사건 발생 시 또는 100ms마다 갱신 |
| T9 | Task_UART | 18 | 관리자 명령 처리 |
| T10 | Task_Monitor | 19 | 1초마다 문맥 전환 수, Task별 스택 사용량 측정 |

### RTOS 기능 사용처

| 기능 | 사용 |
|---|---|
| Mutex `g_mutex` | 주문 배열, 화면 상태, 가상시계, 예상시간 등 공유 데이터 보호 |
| Message Queue | `g_keyQ`(버튼 → Order), `g_schedQ`(확정·완료·숙련도 → Scheduler), `g_alertQ`(완료 번호 → Alert) |
| Mailbox | `g_replyMbox`: Scheduler의 최종 판정 결과 → Order |
| Semaphore | `g_clockSem`: Clock이 시각을 갱신한 직후 Kitchen 실행 |
| Event Flags | `g_flags`: 화면 변경, 주문 접수, 제조 완료, 알림 시작/종료 → Display 즉시 갱신 |
| Time Delay | 10ms 시계·버튼 주기, 100ms 화면 주기, 3초 알림 |

## 오류를 줄이려고 한 설계

- **제조 시작 시각을 정확히 이어 붙임.** 다음 음료의 시작 시각을 "앞 음료의 완료 예정시각"으로 저장한다. Task가 몇 ms 늦게 돌아도 제조시간 오차가 쌓이지 않는다. 직원이 쉬던 중에 들어온 주문은 접수 시각에 시작한다.
- **판정과 등록을 한 번에 함.** 최종 ENTER는 Scheduler가 뮤텍스를 잡은 상태에서 판정하고 바로 등록한다. 그 사이에 대기열이 바뀌는 경우가 없다.
- **장치마다 출력하는 Task가 하나뿐임.** GLCD·문자 LCD는 Display, LED·부저는 Alert, UART는 UART Task만 쓴다.
- **GLCD와 부저 충돌 방지.** 수업 GLCD 드라이버는 PD0~7을 쓸 때 GPIOD 출력 레지스터 전체를 읽고 다시 쓴다. 그래서 그 사이에 다른 Task가 부저(PD15)를 켜면 꺼져 버릴 수 있다. GLCD 한 페이지를 보내는 동안 `OSSchedLock()`으로 Task 전환을 막았다.
- **한글 문자열을 C 소스에 직접 쓰지 않음.** 한글은 1바이트 코드로 바꿔 8진 이스케이프(`"\200\201"`)로 저장한다. IAR가 소스를 CP949로 읽든 UTF-8로 읽든 결과가 같다.
- **누르고 있는 버튼은 1회만 처리.** 수업 `KEY.C`는 2초 이상 누르면 자동 반복된다. 이 코드는 자체 스캔으로 처음 눌림 한 번만 보낸다. 두 버튼을 동시에 누르면 무시한다.
- **32비트 시각이 한 바퀴 돌아도 비교가 맞음.** 시각 비교는 모두 `(int32_t)(a - b)` 방식이다.
- **배열 범위 검사.** 주문은 10칸을 넘지 않고, 메뉴·종류·분 값도 등록 전에 검사한다.

## 기획안에 없어서 정한 부분

- 010번까지 접수한 뒤에는 초기 화면 아래에 "주문 접수 마감"을 띄우고 S19·S20을 무시한다.
- 시간제한 주문에서 선택할 수 없는 메뉴는 이름에 취소선을 긋고, 시간을 흐리게 하고, "불가"를 붙인다.
- 문자 LCD 메뉴명은 16자 제한 때문에 바닐라라떼를 `VANILLA LT`로 줄였다.
- 메뉴 화면 각 칸에는 예상 수령시간을 보여 준다(일반 주문 포함).
- 세부 종류 화면에서 스무디·에이드는 "ICE 전용", 티는 "HOT 전용"을 보여 준다.

## PC에서 검사하기

```
make test      # 기획안 8·10·11·12·13·15·16·17·18절 숫자 그대로 검사
make check     # app_TimeToGo.c 문법·타입 검사 (가짜 includes.h)
make preview   # docs/glcd_preview.png 생성 (Python Pillow 필요)
make font      # tools/gen_font.py의 문구를 바꾼 뒤 글꼴 다시 생성
```

**실물 보드에서는 아직 돌려 보지 않았다.** 위 검사는 PC에서 로직과 문법만 확인한 것이다.

## 글꼴 라이선스

GLCD 한글은 Galmuri9 (© Lee Minseo, SIL Open Font License 1.1)에서 필요한 글자만 비트맵으로 뽑았다. 자세한 내용은 `font/OFL.md`.
