#!/usr/bin/env python3
"""link_bench.py - measure the robot links of firmware/loaded_on_robot: USB serial, WiFi (TCP 3333) and Bluetooth LE.

For each link given:
  * command latency: N x "PING" -> "PONG ..." round trip (ms: median, p90, max);
  * telemetry: "TEL ON" for --seconds, telemetry lines received per second (and how many the robot dropped);
  * the robot's STATUS before and after (control loop period / max / compute / overruns, ble stats): the control
    tick must not change while a link streams.
Run the robot in FINAL profile, wheels up or on the floor (no START needed; START a run in MODE PID to measure with the
control loop busy, the tick is the same).

  pip install pyserial bleak
  python tools/link_bench.py --usb COM5                  (Linux: /dev/ttyUSB0)
  python tools/link_bench.py --tcp 192.168.137.50
  python tools/link_bench.py --ble                       (the first STR-Robot-XXXX found; --ble STR-Robot-1A2B)
  python tools/link_bench.py --usb COM5 --tcp 192.168.137.50 --ble --n 50 --seconds 10
"""
import argparse
import asyncio
import re
import socket
import statistics
import threading
import time

NUS_RX = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
NUS_TX = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"


class Lines:
    """Thread-safe line collector with timestamps."""
    def __init__(self):
        self.buf, self.lines, self.cv = "", [], threading.Condition()

    def feed(self, text):
        with self.cv:
            self.buf += text
            while "\n" in self.buf:
                ln, self.buf = self.buf.split("\n", 1)
                self.lines.append((time.perf_counter(), ln.rstrip("\r")))
            self.cv.notify_all()

    def wait(self, pred, since, timeout):
        end = time.perf_counter() + timeout
        with self.cv:
            while True:
                for t, ln in self.lines[since:]:
                    if pred(ln):
                        return t, ln
                left = end - time.perf_counter()
                if left <= 0:
                    return None, None
                self.cv.wait(left)


def run_bench(name, send, L, n, seconds):
    def cmd_collect(c, until, timeout=3.0):
        i = len(L.lines); send(c)
        L.wait(until, i, timeout)
        return [ln for _, ln in L.lines[i:]]

    def status():
        out = cmd_collect("STATUS", lambda ln: ln.startswith("control loop"))
        return [ln for ln in out if ln.startswith(("control loop", "ble"))]

    time.sleep(0.5)
    print(f"\n=== {name}")
    before = status()
    rtt = []
    for _ in range(n):
        i = len(L.lines); t0 = time.perf_counter(); send("PING")
        t, ln = L.wait(lambda s: s.startswith("PONG"), i, 2.0)
        if t:
            rtt.append((t - t0) * 1000)
        time.sleep(0.02)
    if rtt:
        rtt.sort()
        print(f"PING round trip ({len(rtt)}/{n} answered, via '{ln.split()[1] if ln else '?'}'): median {statistics.median(rtt):.1f} ms, "
              f"p90 {rtt[int(len(rtt) * 0.9) - 1]:.1f} ms, max {rtt[-1]:.1f} ms")
    else:
        print("PING: no answer (old firmware without PING?)")
    i = len(L.lines); send("TEL ON"); time.sleep(seconds); send("TEL OFF"); time.sleep(0.3)
    tel = [ln for _, ln in L.lines[i:] if re.match(r"^T,", ln)]
    print(f"telemetry: {len(tel)} lines in {seconds:.0f} s = {len(tel) / seconds:.1f} lines/s"
          f" (~{sum(len(x) + 1 for x in tel) / seconds / 1024:.1f} KiB/s)")
    after = status()
    for a, b in zip(before, after):
        print("before:", a); print("after: ", b)


def bench_usb(port, n, seconds):
    import serial
    s = serial.Serial(port, 115200, timeout=0.05)
    s.dtr = False; s.rts = False
    L = Lines()
    stop = threading.Event()

    def rd():
        while not stop.is_set():
            d = s.read(4096)
            if d:
                L.feed(d.decode(errors="replace"))
    threading.Thread(target=rd, daemon=True).start()
    run_bench(f"USB {port}", lambda c: s.write((c + "\n").encode()), L, n, seconds)
    stop.set(); s.close()


def bench_tcp(host, n, seconds):
    k = socket.create_connection((host, 3333), timeout=5); k.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1); k.settimeout(0.1)
    L = Lines(); stop = threading.Event()

    def rd():
        while not stop.is_set():
            try:
                d = k.recv(4096)
                if not d:
                    break
                L.feed(d.decode(errors="replace"))
            except socket.timeout:
                pass
    threading.Thread(target=rd, daemon=True).start()
    run_bench(f"WiFi TCP {host}:3333", lambda c: k.sendall((c + "\n").encode()), L, n, seconds)
    stop.set(); k.close()


def bench_ble(name, n, seconds):
    from bleak import BleakClient, BleakScanner

    async def main():
        dev = await BleakScanner.find_device_by_filter(lambda d, ad: (d.name or "").startswith(name or "STR-Robot"), timeout=10)
        if not dev:
            print("BLE: no STR-Robot found"); return
        async with BleakClient(dev) as c:
            L = Lines(); loop = asyncio.get_running_loop()
            await c.start_notify(NUS_TX, lambda _, d: L.feed(d.decode(errors="replace")))
            print(f"BLE {dev.name}: ATT MTU {c.mtu_size}")

            def send(cmd):
                fut = asyncio.run_coroutine_threadsafe(c.write_gatt_char(NUS_RX, (cmd + "\n").encode(), response=False), loop)
                fut.result(5)
            await asyncio.to_thread(run_bench, f"Bluetooth LE {dev.name}", send, L, n, seconds)
    asyncio.run(main())


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--usb"); ap.add_argument("--tcp"); ap.add_argument("--ble", nargs="?", const="")
    ap.add_argument("--n", type=int, default=30); ap.add_argument("--seconds", type=float, default=10)
    a = ap.parse_args()
    if a.usb:
        bench_usb(a.usb, a.n, a.seconds)
    if a.tcp:
        bench_tcp(a.tcp, a.n, a.seconds)
    if a.ble is not None:
        bench_ble(a.ble, a.n, a.seconds)
    if not (a.usb or a.tcp or a.ble is not None):
        ap.print_help()
