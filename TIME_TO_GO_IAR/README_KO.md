# TIME TO GO — IAR 프로젝트 (압축 풀고 바로 열기)

수업 프로젝트 파일 없이 이 폴더만으로 빌드되도록 구성했다. ST 라이브러리, μC/OS-II, 보드 초기화 코드가 모두 안에 들어 있다.
표기 규칙: **라떼**, 범위는 **1~30분**.

## 1. 바로 실행 (IAR EWARM 8.x)

1. 압축을 푼다. 폴더 경로에 한글이나 공백이 없는 곳이 안전하다. 예: `C:\TTG\TIME_TO_GO_IAR`
2. `Project.eww`를 더블클릭해 IAR로 연다.
3. **Project → Rebuild All**
4. 보드 전원(S23)을 ON으로 하고 디버거를 연결한다.
5. **Project → Download and Debug (Ctrl+D)** → **Debug → Go (F5)**
   - 디버거 없이 실행하려면 다운로드 후 디버그를 종료하고 S23으로 전원을 껐다 켠다.

### 디버거 종류가 다를 때

기본값은 **ST-LINK**다. 실습실 디버거가 J-Link 등 다른 종류라면 아래처럼 바꾼다.
**Project → Options → Debugger → Setup → Driver**에서 실습 때 쓰던 것(J-Link/J-Trace, I-jet 등)을 고른 뒤 OK를 누른다.

### 프로젝트가 열리지 않거나 빌드 설정 오류가 날 때 (대체 방법)

검증된 펌웨어 `firmware/TIME_TO_GO.hex`를 바로 굽는다.

1. 평소 쓰던 **수업 Project.eww**를 연다. 디버거 설정이 이미 맞춰져 있다.
2. **Project → Download → Download file...** 을 누른다.
3. `firmware/TIME_TO_GO.hex`를 고른다.
4. 끝나면 S23으로 전원을 껐다 켠다.

## 2. 처음 켰을 때 정상 화면

| 장치 | 화면 |
|---|---|
| GLCD | `TIME TO GO` / `S19 일반 주문` / `S20 시간제한 주문` |
| 문자 LCD | `NO ORDER` |
| LED·부저 | 꺼짐 |

이렇게 안 나오면 오류 상황을 사진으로 남겨 두자.
- 문자 LCD에 `RTOS OBJ ERROR`가 뜨면 RTOS 객체 생성에 실패한 것이다.
- 화면이 전혀 안 바뀌면 디버거에서 **Break**를 눌러 멈춘 위치를 본다.

## 3. 보드 연결 확인 (PC 터미널 USART1, 9600bps 8N1)

| 보낼 명령 | 확인할 것 |
|---|---|
| `KEYLOG ON` 후 S3~S20 누르기 | `KEY RAW 0 -> S3`처럼 누른 번호와 같은 S번호가 나오는지 |
| `SW` | SW1·SW2를 움직이면 ON/OFF가 바뀌는지 |

다르면 `app/ttg_config.h`의 값만 고친다.
- 버튼 순서가 다르면 `TTG_KEYMAP`을 고친다.
- S20 핀은 PD11로 가정했다(`TTG_S20_*`).
- SW2 핀은 PC7로 가정했다(`TTG_SW2_*`).

그 밖의 관리자 명령:

| 명령 | 동작 |
|---|---|
| `SKILL HIGH` / `SKILL MID` / `SKILL LOW` | 숙련도 변경. 변경 뒤 접수한 주문에만 적용 |
| `STATUS` | 가상시계, 숙련도, 접수/완료 건수, 제조 중 주문 |
| `QUEUE` | 주문 001~010 상태·메뉴·제조시간·남은 시간 |
| `STAT` | μC/OS-II 버전, Task 수, CPU 사용률, 문맥 전환, Task별 스택 |
| `HELP` | 명령 목록 |

## 4. 폴더 구성

| 폴더 | 내용 |
|---|---|
| `Project.eww / .ewp / .ewd` | IAR 워크스페이스, 프로젝트, 디버거 설정 |
| `app/` | 키오스크 앱: Task 10개(`app_TimeToGo.c`), 주문·시간 계산, 화면 단계, 화면 그리기, 한글 글꼴 |
| `bsp/` | 보드 지원: 72MHz 클럭, GPIO, GLCD, 문자 LCD(I2C), USART1, 인터럽트 벡터, 링커 설정 |
| `ucos/` | μC/OS-II 2.93 커널과 Cortex-M3 IAR 포트, `os_cfg.h` |
| `firmware/` | GCC로 미리 빌드한 `TIME_TO_GO.hex` / `.bin` (대체 방법용) |
| `tools/` | 프로젝트 파일 생성기, GCC 검증 빌드, 에뮬레이터 검증 도구 |
| `LICENSES/` | μC/OS-II(Apache 2.0), Galmuri 글꼴(OFL) 라이선스 |

`bsp/`의 함수 이름은 수업 BSP와 같다(`BSP_Init`, `GLCD_init`, `LCD_string`, `LED_ON`, `CommGetChar` 등). 그래서 `app/` 파일은 수업 프로젝트에 넣어도 그대로 동작한다.

## 5. 수업 BSP와 다른 점

- 클럭은 외부 8MHz 크리스털 × 9 = 72MHz다. 크리스털이 응답하지 않으면 내부 클럭 64MHz로 자동 대체한다.
- 문자 LCD의 I2C는 하드웨어 대신 PB6/PB7 소프트웨어 방식으로 보낸다. 장치가 응답하지 않아도 멈추지 않는다.
- GLCD 데이터선은 BSRR로 한 번에 바꾼다. 같은 포트에 있는 부저(PD15) 상태를 건드리지 않는다.
- `printf`를 쓰지 않는다. UART 출력은 인터럽트 기반 링 버퍼(`CommPutChar`)로 한다.

## 6. 검증한 범위

| 검사 | 결과 |
|---|---|
| ARM GCC 14로 Cortex-M3 빌드 (경고를 오류로 처리) | 통과. Flash 26KB, RAM 36KB / 64KB |
| PC 자동 테스트 (기획안 8·10·11·12·13·15·16·17·18절 숫자) | 통과 |
| QEMU Cortex-M3 에뮬레이터에서 펌웨어 전체 실행 | 통과 (`tools/sim/run_scenario.py`) |

에뮬레이터에서 확인한 흐름은 다음과 같다.
- 부팅 후 NO ORDER, 응용 Task 10개 동작
- 주문 3건 접수 후 주문번호 3초 표시, 초기 화면 복귀
- 현실 10초 후 `ORDER 001 READY / PICK UP`, LED 4개·부저 ON
- 3초 뒤 LED·부저 OFF, 002 진행 막대가 이미 진행된 상태로 표시
- 시간제한 5분에서 6종 모두 불가 → 3초 후 초기 화면

에뮬레이터에서는 GLCD·문자 LCD·버튼을 가짜로 바꾸고, RTOS와 앱 코드는 실제 보드용 그대로 실행했다.

**아직 확인하지 못한 것**
- 실물 보드 동작: 버튼 배열, S20·SW2 핀, GLCD 명암과 방향, 문자 LCD I2C 응답
- IAR에서 이 `.ewp`를 실제로 여는 것 (IAR가 없는 환경에서 작성함)
