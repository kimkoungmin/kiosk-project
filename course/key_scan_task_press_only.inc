/* Replace ONLY the original static KeyScanTask function in course key.c.
 * Include this file at the old function location, after KeyBufIn, KeyDecode,
 * and KeyIsKeyDown are declared. Keep KeyInit/KeyHit/KeyGetKey and the BSP.
 * Requires OS tick 1ms as configured in this project.
 * KeyBufIn() and the key queue keep their original critical sections.
 */
static void KeyScanTask(void *data)
{
    INT8U raw, previous = 0xff;
    INT8U stable = 0, release = 0;
    BOOLEAN held = FALSE;
    (void)data;
    for (;;) {
        OSTimeDlyHMSM(0, 0, 0, 10);
        KeySelRow(KEY_ALL_ROWS);
        raw = KeyIsKeyDown() ? KeyDecode() : 0xff;
        KeySelRow(KEY_ALL_ROWS);
        if (raw == 0xff) {
            previous = 0xff;
            stable = 0;
            /* First release sample + 3 intervals = at least 30ms. */
            if (release < 4) release++;
            if (release == 4) held = FALSE;
            continue;
        }
        release = 0;
        if (held) continue;
        if (raw != previous) {
            previous = raw;
            stable = 0;
        } else if (stable < 3) {
            stable++;
        }
        if (stable == 3) {
            KeyBufIn(raw);
            held = TRUE;
        }
    }
}
