# 원본에서 확인한 연결

| 기능 | 연결 | 근거 |
|---|---|---|
| 키패드 행 | PE4~PE7, 선택 행 LOW | ESBB/KEY.C KeySelRow |
| 키패드 열 | PE0~PE3, 읽은 1이 눌림 | ESBB/KEY.C KeyGetCol |
| S19/S20 | PD10/PD11, LOW 입력 | KeyDecode SHIFT 입력, S19 실습 주석; S20은 두 번째 독립 입력 |
| SW1 | PC6, LOW=ON | app_Ex09_EventFlags.c |
| SW2 | 초기 설정에서 측정·저장 | 원본에 명시된 핀 없음 |
| LED0~3 | PE8~PE11, HIGH=ON | BSP_evm2.c LED_ON/OFF |
| 부저 | PD15, HIGH=ON | 실습 및 원본 GPIO 출력 설정 |
| GLCD 데이터 | PD0~PD7 | PE12864_drv_5x7eng.c |
| GLCD 제어 | PC10 백라이트, PC11 CS, PC12 RESET, PC13 A0, PC14 WR, PC15 RD | 같은 파일 |
| 문자 LCD | PB6 SCL/PB7 SDA, PCF8574 wire 주소0x70(7비트0x38) | BSP_evm2.c, I2C_LCD_drv.c |
| PC UART | USART1 PA9 TX/PA10 RX, 9600 8N1 | BSP_evm2.c |

원본 화면 초기화 명령과 LCD 니블 전송 순서를 재사용했다. GPIO 호환 계층과 소프트웨어 I2C는 이번 GNU 빌드용으로 구현했다. 원본 전체 BSP의 ADC/SPI/센서 초기화는 실행하지 않는다.
GLCD 데이터는 PD0~7만 BSRR로 바꾸도록 수정해 PD15 부저를 동시에 갱신할 때 덮어쓰지 않게 했다.
클럭은 외부 크리스털 추측 없이 내부 HSI 8MHz, SysTick 1kHz를 사용한다.
