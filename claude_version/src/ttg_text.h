/* 자동 생성 파일: tools/gen_font.py. 직접 고치지 마세요.
 * 한글은 0x80~0xFF 1바이트 코드로 바꿔 8진 이스케이프로 적었다. */
#ifndef TTG_TEXT_H
#define TTG_TEXT_H

#define TXT_NORMAL         "\200\201 \202\203"   /* 일반 주문 */
#define TXT_TIMED          "\204\205\206\207 \202\203"   /* 시간제한 주문 */
#define TXT_CLOSED         "\202\203 \210\211 \212\213"   /* 주문 접수 마감 */
#define TXT_WAIT_TITLE     "\214\215 \216\217\204\205"   /* 대기 가능시간 */
#define TXT_MIN            "\220"   /* 분 */
#define TXT_QUICK          "S11~S14 5/10/15/20\220"   /* S11~S14 5/10/15/20분 */
#define TXT_ADJUST         "S9 +1\220  S10 -1\220"   /* S9 +1분  S10 -1분 */
#define TXT_RANGE_ENTER    "S6 \221\222 (1~30\220)"   /* S6 확인 (1~30분) */
#define TXT_SELECT_TYPE    "\223\224 \225\226"   /* 종류 선택 */
#define TXT_ICE_ONLY       "ICE \227\230"   /* ICE 전용 */
#define TXT_HOT_ONLY       "HOT \227\230"   /* HOT 전용 */
#define TXT_EXPECT         "\231\232"   /* 예상 */
#define TXT_EXPECT_RECV    "\231\232 \211\233"   /* 예상 수령 */
#define TXT_UNAVAIL        "\234\216"   /* 불가 */
#define TXT_LIMIT          "\206\207"   /* 제한 */
#define TXT_CONFIRM_KEY    "S6 \202\203 \221\235"   /* S6 주문 확정 */
#define TXT_ORDER_DONE     "\202\203 \236\237"   /* 주문 완료 */
#define TXT_ORDER_NO       "\202\203\240\241"   /* 주문번호 */
#define TXT_NO_MENU_KO1    "\202\203 \216\217\207 \242\243\216"   /* 주문 가능한 메뉴가 */
#define TXT_NO_MENU_KO2    "\244\245\246\247"   /* 없습니다 */
#define TXT_BACK_HOME      "3\250 \251 \252\253 \254\255"   /* 3초 후 처음 화면 */
#define TXT_PREV_NEXT      "S17 / S18"   /* S17 / S18 */
#define TXT_CLOSED_FULL    "10\256 \210\211 \236\237"   /* 10건 접수 완료 */
#define TXT_M_AMERICANO    "\257\242\260\261\262"   /* 아메리카노 */
#define TXT_M_LATTE        "\261\263\264\265"   /* 카페라떼 */
#define TXT_M_VANILLA      "\266\267\264\264\265"   /* 바닐라라떼 */
#define TXT_M_SMOOTHIE     "\270\271\272"   /* 스무디 */
#define TXT_M_ADE          "\273\274\275"   /* 에이드 */
#define TXT_M_TEA          "\276"   /* 티 */
#define TXT_V_STRAWBERRY   "\277\215"   /* 딸기 */
#define TXT_V_CHOCO        "\250\300"   /* 초코 */
#define TXT_V_LEMON        "\301\302"   /* 레몬 */
#define TXT_V_GRAPE        "\303\304\305"   /* 청포도 */
#define TXT_V_CHAMOMILE    "\306\307\212\200"   /* 캐모마일 */
#define TXT_V_PEPPERMINT   "\263\310\311\312"   /* 페퍼민트 */

#endif
