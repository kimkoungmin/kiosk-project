#ifndef TTG_BOARD_CONFIG_H
#define TTG_BOARD_CONFIG_H
/* KEY.C confirms PE4..7 rows and PE0..3 active-high columns.
   S-label ordering below follows sequential PCB numbering; verify via KEYTEST.
   Alternate orientation may require transposing this table. */
#define TTG_MATRIX_MAP {3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18}
/* Original archive identifies SW1=PC6, but does not identify SW2.
   Disabled until measured. Set 39 ONLY if SW2 is verified as PC7.
   All three skill levels are available using UART SKILL LOW/MID/HIGH. */
#define TTG_SW2_PIN 255u
#endif
