# 코드 한눈에 보기

## 전체 흐름
버튼 → **Task_Input**(30ms 디바운싱) → 메시지 큐 → **Task_Order**(화면 단계 전환) → 최종 S6이면 **Task_Scheduler**가 주문 등록
→ Scheduler가 10ms마다 가상시계 ×6 진행·제조·완료 처리 → **Task_Display**가 GLCD·문자 LCD 출력, **Task_Alert**가 LED·부저 3초

## src/ — 키오스크 본체 (보드와 무관한 로직)
| 파일 | 설명 |
|---|---|
| `ttg_core.h/.c` | 주문 모델. 메뉴별 기계·수작업 시간, 주문 배열 10칸, FIFO 상태(WAITING/MAKING/READY)를 가진다. |
| └ `ttg_duration()` | 제조시간 = 기계 + 수작업 × 숙련도(80/100/130 %). |
| └ `ttg_estimate()` | 예상 수령 = 앞 주문들 남은 시간 합 + 내 음료 제조시간. |
| └ `ttg_submit()` | 최종 확정 시 재판정(10건 초과, 시간 초과) 후 주문번호 발급, 숙련도·시간을 주문에 고정 저장. |
| └ `ttg_advance()` | 가상시간을 흘려 제조 중 주문 시간을 줄이고, 0이 되면 READY + 다음 주문 즉시 시작. |
| └ `ttg_skill()` | 숙련도 변경. 이미 접수된 주문에는 영향 없음. |
| `ttg_ui.h/.c` | 화면 상태 머신(HOME→TIME→MENU→TYPE→CONFIRM→RESULT). 버튼 하나가 들어오면 현재 화면에 맞게 처리한다. |
| └ `ttg_app_tick()` | 현실 ms를 받아 가상시계 6배 진행, 완료 알림 3초 타이머, 결과 화면 3초 후 HOME 복귀. |
| └ `ttg_app_key()` | S번호 입력 처리. 쓰지 않는 버튼은 무시, 시간 0분 ENTER 무시, 불가 메뉴 선택 차단. |
| └ `ttg_app_frame()` | 현재 상태를 화면 글자(GLCD 8줄, LCD 2줄)와 알람 여부로 변환. LCD 진행 막대 16칸도 여기서 계산. |
| `ttg_graphics.h/.c` | 128×64 GLCD 픽셀 그리기. 영문 5×7, 한글 12px 글꼴, 컵·음료 그림, 2×2 메뉴 화면을 그린다. |
| `ttg_font_ko.h` | 화면에 쓰는 한글 글자만 뽑은 12×12 비트맵 글꼴. |
| `main.c` | μC/OS-II 시작, RTOS 객체 생성, 응용 Task 10개(우선순위 10~19) 정의. UART 명령 처리도 여기 있다. |
| `menu_config.h` | 비어 있는 설정 파일 (메뉴 시간은 ttg_core.c에 있음). |

## main.c의 Task 10개
| Task | 실제 하는 일 |
|---|---|
| Input | 10ms마다 버튼 읽기, 3번 연속 같으면(30ms) 1회만 메시지 큐로 전달 |
| Order | 큐에서 버튼 꺼내 화면 전환. 최종 S6은 직접 처리하지 않고 Scheduler에 넘김 |
| Scheduler | 주문 데이터를 바꾸는 유일한 Task. 가상시계 진행, 제조·완료, 숙련도 변경, 최종 등록 |
| Estimator | 100ms마다 6개 메뉴 예상시간 계산 (화면 표시용) |
| Kitchen | Clock 신호를 받아 Scheduler를 깨움 (중계 역할) |
| Clock | 10ms마다 Kitchen에 신호 (박자 역할) |
| Display | 약 100ms마다 화면 상태를 그려 GLCD·문자 LCD에 출력 |
| Alert | 10ms마다 알람 여부를 보고 LED 4개·부저 ON/OFF |
| UART | PC 명령 처리: HELP, SKILL LOW/MID/HIGH, KEY n, SCREEN, PIXELS, STATUS, STAT, QUEUE |
| Monitor | 1초마다 초당 문맥 전환 수, Task별 스택 사용량 측정 |

RTOS 객체: `mutex`(공유 데이터 보호), `keys_q`(버튼 큐), `work_sem`·`clock_sem`(Task 깨우기), `events`(화면 갱신·완료 플래그)

## board/ — 실습 보드 하드웨어
| 파일 | 설명 |
|---|---|
| `board.c` | 클럭·GPIO·UART·I2C 초기화, 버튼 읽기, SW1/SW2로 숙련도 결정, LED·부저 제어, GLCD/LCD에 화면 전송. |
| `calibration.inc` | 첫 부팅 때 S3~S18을 차례로 눌러 키 위치를 배우고 SW2 핀을 찾아 플래시에 저장. |
| `PE12864_drv_5x7eng.c` | 원본 실습 GLCD 드라이버 (128×64). |
| `I2C_LCD_drv.c` | 원본 실습 문자 LCD(16×2, I2C) 드라이버. |
| `board_config.h` | 기본 키 배열과 SW2 핀(미확정=255) 설정. |
| `includes.h` | 원본 드라이버가 기대하는 이름(GPIO, Delay 등)을 맞춰 주는 호환 헤더. |
| `CONNECTIONS_KO.md` | 핀 연결표와 근거. |

## 그 밖의 폴더
| 폴더 | 설명 |
|---|---|
| `firmware/` | 보드에 굽는 결과물. `.hex`를 쓰면 됨. |
| `platform/` | 시작 코드(startup), 링커 스크립트, 공통 함수 선언. `displays.c`·`board_profile.h`·`stm32f103.c`는 이전 버전용. |
| `config/` | μC/OS-II 설정(`os_cfg.h`, 틱 1000Hz). |
| `vendor/` | μC/OS-II 2.93 커널 소스와 Cortex-M3 포트. 수정하지 않는 외부 코드. |
| `tests/` | PC에서 돌리는 자동 테스트 (`make test test-board test-scanner`). |
| `tools/` | PC 시리얼 패널(파이썬), PC 데모 소스, 한글 글꼴 생성 스크립트. |
| `course/` | 수업 key.c를 그대로 쓰는 이전 방식의 어댑터. 최종 빌드에는 안 씀. |
| `reference_original/` | 근거로 삼은 원본 실습 소스. 빌드에는 안 씀. |
