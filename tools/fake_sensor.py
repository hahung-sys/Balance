"""Giả lập bàn cân bằng: TCP server gửi JSON mỗi 200 ms cho BalanceApp.

Chạy:     python tools/fake_sensor.py
Trong app: chọn kênh TCP (giả lập), bấm bánh răng, đặt Host = 127.0.0.1, Port = 8888,
           rồi bấm "Nối TCP".
Dừng:     Ctrl+C
"""

import argparse
import math
import random
import socket
import sys
import threading
import time

UPDATE_S = 0.2          # giống UPDATE_MS trong firmware
HALF_W = 45.5 / 2.0     # cm
HALF_H = 45.5 / 2.0     # cm


class Sway:
    """COP đung đưa mượt: tổng vài sóng sin chậm với pha ngẫu nhiên."""

    # (biên độ cm, tần số Hz)
    X_WAVES = [(1.5, 0.10), (0.8, 0.23), (0.3, 0.41)]   # trái - phải
    Y_WAVES = [(2.2, 0.08), (1.0, 0.19), (0.4, 0.37)]   # trước - sau

    def __init__(self, weight_n, scale, seed=None):
        rng = random.Random(seed)
        self.weight = weight_n
        self.scale = scale
        self.px = [rng.uniform(0, 2 * math.pi) for _ in self.X_WAVES]
        self.py = [rng.uniform(0, 2 * math.pi) for _ in self.Y_WAVES]

    @staticmethod
    def _waves(waves, phases, t):
        return sum(a * math.sin(2 * math.pi * f * t + p)
                   for (a, f), p in zip(waves, phases))

    def sample(self, t):
        """Trả về 4 lực góc: 1 trên-trái, 2 trên-phải, 3 dưới-trái, 4 dưới-phải."""
        x = self.scale * self._waves(self.X_WAVES, self.px, t)
        y = self.scale * self._waves(self.Y_WAVES, self.py, t)
        x = max(-0.95 * HALF_W, min(0.95 * HALF_W, x))
        y = max(-0.95 * HALF_H, min(0.95 * HALF_H, y))
        total = self.weight * (1 + 0.005 * math.sin(2 * math.pi * 0.3 * t))
        u, v = x / HALF_W, y / HALF_H
        q = total / 4.0
        return (q * (1 - u) * (1 + v), q * (1 + u) * (1 + v),
                q * (1 - u) * (1 - v), q * (1 + u) * (1 - v))


def make_line(ts, forces):
    """Tính sum/x/y bằng đúng công thức COP của firmware rồi định dạng JSON."""
    f1, f2, f3, f4 = forces
    total = f1 + f2 + f3 + f4
    x = y = 0.0
    if total >= 0.5:    # NO_LOAD_THRESHOLD
        x = ((f2 + f4) - (f1 + f3)) / total * HALF_W
        y = ((f1 + f2) - (f3 + f4)) / total * HALF_H
    return ('{"ts":%d,"f1":%.2f,"f2":%.2f,"f3":%.2f,"f4":%.2f,'
            '"sum":%.2f,"x":%.2f,"y":%.2f}' % (ts, f1, f2, f3, f4, total, x, y))


def main():
    # Console/pipe Windows có thể không phải UTF-8: đừng dừng vì chữ tiếng Việt.
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(errors="replace")

    ap = argparse.ArgumentParser(description="Giả lập cảm biến cân bằng qua TCP")
    ap.add_argument("--host", default="127.0.0.1",
                    help="địa chỉ lắng nghe (0.0.0.0 để máy khác kết nối được)")
    ap.add_argument("--port", type=int, default=8888)
    ap.add_argument("--weight", type=float, default=60.0, help="cân nặng, kg")
    ap.add_argument("--scale", type=float, default=1.0, help="hệ số biên độ đung đưa")
    ap.add_argument("--seed", type=int, help="cố định pha để lặp lại được")
    args = ap.parse_args()

    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    # Windows: SO_REUSEADDR cho phép hai tiến trình trùng cổng, nên chặn lại.
    if hasattr(socket, "SO_EXCLUSIVEADDRUSE"):
        server.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
    else:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        server.bind((args.host, args.port))
    except OSError as e:
        raise SystemExit(f"Không mở được {args.host}:{args.port}: {e}")
    server.listen()

    clients = {}
    lock = threading.Lock()

    def accept_loop():
        while True:
            try:
                conn, addr = server.accept()
            except OSError:
                return
            conn.settimeout(1.0)
            with lock:
                clients[conn] = addr
            print(f"[+] {addr[0]}:{addr[1]} đã kết nối", flush=True)

    threading.Thread(target=accept_loop, daemon=True).start()
    print(f"Đang lắng nghe {args.host}:{args.port} (Ctrl+C để dừng)", flush=True)

    sway = Sway(args.weight * 9.81, args.scale, args.seed)
    start = time.monotonic()
    next_tick = start
    try:
        while True:
            t = time.monotonic() - start
            data = (make_line(int(t * 1000), sway.sample(t)) + "\r\n").encode("ascii")
            with lock:
                targets = list(clients.items())
            for conn, addr in targets:
                try:
                    conn.sendall(data)
                except OSError:
                    with lock:
                        clients.pop(conn, None)
                    conn.close()
                    print(f"[-] {addr[0]}:{addr[1]} đã ngắt", flush=True)
            next_tick += UPDATE_S
            delay = next_tick - time.monotonic()
            if delay > 0:
                time.sleep(delay)
            else:
                next_tick = time.monotonic()
    except KeyboardInterrupt:
        print("\nĐã dừng.")
    finally:
        server.close()
        for conn in list(clients):
            conn.close()


if __name__ == "__main__":
    main()
