#!/usr/bin/env python3
"""QEMU(mps2-an385)에서 펌웨어를 실행하고 버튼을 눌러 기획안 흐름을 확인한다.
사용: python3 tools/sim/run_scenario.py build/sim.elf
"""
import subprocess
import sys
import threading
import time

elf = sys.argv[1]
p = subprocess.Popen(["qemu-system-arm", "-M", "mps2-an385", "-nographic", "-monitor", "none",
                      "-serial", "stdio", "-kernel", elf],
                     stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
buf = bytearray()
lock = threading.Lock()


def reader():
    while True:
        b = p.stdout.read(1)
        if not b:
            return
        with lock:
            buf.extend(b)


threading.Thread(target=reader, daemon=True).start()
t0 = time.time()
fails = []


def now():
    return time.time() - t0


def send(s, wait=0.25):
    p.stdin.write(s.encode())
    p.stdin.flush()
    time.sleep(wait)


def take():
    with lock:
        s = buf.decode("latin1")
        buf.clear()
    return s


def key(n, wait=0.35):
    send("@%02d" % n, wait)


def screen():
    take()
    send("!", 0.6)
    s = take()
    l1 = s.split("[LCD1]")[1].split("[/LCD1]")[0] if "[LCD1]" in s else "?"
    l2 = s.split("[LCD2]")[1].split("[/LCD2]")[0] if "[LCD2]" in s else "?"
    g = s.split("[GLCD]")[1].split("[/GLCD]")[0].strip() if "[GLCD]" in s else ""
    return l1, l2, g


def out():
    take()
    send("$", 0.3)
    return take().strip()


def cmd(c, wait=0.8):
    take()
    send(c + "\r", wait)
    return take()


def check(name, cond, info=""):
    print(("PASS " if cond else "FAIL ") + name + ("  " + info if info else ""))
    if not cond:
        fails.append(name)


def glcd_sig(g):
    return sum(row.count("#") for row in g.splitlines())


time.sleep(1.0)
take()
l1, l2, g = screen()
check("부팅 후 문자 LCD = NO ORDER", l1.startswith("NO ORDER"), repr(l1))
home_sig = glcd_sig(g)
check("부팅 후 GLCD 초기 화면 그려짐", home_sig > 300, "pixels=%d" % home_sig)

r = cmd("STAT")
print(r.strip())
check("STAT: 응용 Task 10개 + 시작/Idle/Stat", "TASKS 13" in r)
print(cmd("SKILL MID").strip())

# 18절: 아메리카노, 카페라떼, 스무디를 차례로 주문 (숙련도 중)
key(19); key(3); key(16)
l1, l2, g = screen()
check("확인 화면으로 이동", glcd_sig(g) != home_sig)
key(6)
t_order1 = now()
l1, l2, g = screen()
check("주문 직후 LCD = 001 AMERICANO 진행", l1.startswith("001 AMERICANO"), repr(l1))
time.sleep(3.1)                         # 결과 화면 3초 뒤 초기 화면
l1, l2, g = screen()
check("3초 뒤 GLCD 초기 화면 복귀", glcd_sig(g) == home_sig)
key(19); key(4); key(15); key(6); time.sleep(3.1)          # 002 카페라떼 ICE
key(19); key(18); key(3); key(15); key(6)                   # 003 스무디 딸기
r = cmd("QUEUE", 1.2)
print(r.strip())
check("QUEUE: 3건 접수", "001" in r and "002" in r and "003" in r)

# 001 완료 (주문 후 현실 10초)
while now() < t_order1 + 10.4:
    time.sleep(0.05)
l1, l2, g = screen()
o = out()
check("10초 후 LCD = ORDER 001 READY / PICK UP", l1.startswith("ORDER 001 READY") and l2.startswith("PICK UP"), repr(l1 + "|" + l2))
check("알림 중 LED 4개·부저 ON", "LED=f BUZ=1" in o, o)
time.sleep(3.2)
l1, l2, g = screen()
o = out()
check("3초 후 002 진행 막대 표시", l1.startswith("002 CAFE LATTE") and l2.count("#") >= 2, repr(l1 + "|" + l2))
check("3초 후 LED·부저 OFF", "LED=0 BUZ=0" in o, o)

# 시간제한 주문: 기존 대기 많음 -> 5분이면 전부 불가 -> NO AVAILABLE MENU 3초
key(20); key(11); key(6)
l1, l2, g = screen()
check("6종 불가 -> 결과 화면", glcd_sig(g) != home_sig)
time.sleep(3.2)
l1, l2, g = screen()
check("3초 뒤 초기 화면", glcd_sig(g) == home_sig)

r = cmd("STATUS")
print(r.strip())
r = cmd("STAT")
print(r.strip())
p.kill()
print("\n결과: " + ("모두 통과" if not fails else "실패 %d건: %s" % (len(fails), ", ".join(fails))))
sys.exit(1 if fails else 0)
