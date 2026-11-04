#!/usr/bin/env python3
"""robot_link.py - talk to robot_fw over USB serial or WiFi (TCP port 3333) with the firmware's command set,
and stream its telemetry to a CSV log.

  python tools/robot_link.py --port COM3                       # USB, interactive
  python tools/robot_link.py --host 192.168.4.1                # WiFi (robot's access point), interactive
  python tools/robot_link.py --host 192.168.4.1 --log run1.csv --cmd "MODE NN" --cmd START --duration 20
  python tools/robot_link.py tofstats f200.csv:200 f400.csv:400   # ToF bias/noise/dropout -> error_params.txt

Interactive: type any firmware command (HELP lists them). Extra local commands:
  :log FILE   start logging telemetry to FILE (sends TEL ON)      :nolog   stop logging
  :quit       leave (sends STOP first)
Telemetry lines start with "T,", the header with "H,". Everything else is printed.
Serial needs pyserial (pip install pyserial); WiFi needs nothing extra.
"""
import argparse
import csv
import math
import socket
import sys
import threading
import time


class Link:
    def __init__(self, port=None, host=None, tcp_port=3333, baud=115200):
        self.sock = self.ser = None
        if host:
            self.sock = socket.create_connection((host, tcp_port), timeout=5)
            self.sock.settimeout(0.2)
        else:
            import serial  # pyserial
            self.ser = serial.Serial(port, baud, timeout=0.2)
            time.sleep(0.3)
        self.buf = b""

    def send(self, line):
        data = (line.strip() + "\n").encode()
        if self.sock:
            self.sock.sendall(data)
        else:
            self.ser.write(data)

    def lines(self):
        """Yields complete lines as they arrive (blocks up to the timeout, then yields None)."""
        while True:
            try:
                chunk = self.sock.recv(4096) if self.sock else self.ser.read(4096)
            except socket.timeout:
                chunk = b""
            if chunk:
                self.buf += chunk
            while b"\n" in self.buf:
                ln, self.buf = self.buf.split(b"\n", 1)
                yield ln.decode(errors="replace").rstrip("\r")
            if not chunk:
                yield None


class Logger:
    def __init__(self):
        self.f = None
        self.lock = threading.Lock()
        self.rows = 0

    def open(self, path):
        with self.lock:
            self.close_nolock()
            self.f = open(path, "w", newline="")
            self.rows = 0
            print(f"[logging telemetry to {path}]")

    def close_nolock(self):
        if self.f:
            self.f.close()
            print(f"[log closed, {self.rows} rows]")
        self.f = None

    def close(self):
        with self.lock:
            self.close_nolock()

    def write(self, line):
        with self.lock:
            if not self.f:
                return
            if line.startswith("H,"):
                self.f.write(line[2:] + "\n")
            elif line.startswith("T,"):
                self.f.write(line[2:] + "\n")
                self.rows += 1


def reader(link, logger, stop, quiet_tel=True):
    for ln in link.lines():
        if stop.is_set():
            return
        if ln is None:
            continue
        if ln.startswith(("T,", "H,")):
            logger.write(ln)
            if not quiet_tel:
                print(ln)
        else:
            print(ln)


def run_link(a):
    link = Link(port=a.port, host=a.host, tcp_port=a.tcp_port)
    logger = Logger()
    stop = threading.Event()
    th = threading.Thread(target=reader, args=(link, logger, stop, not a.show_tel), daemon=True)
    th.start()
    if a.log:
        logger.open(a.log)
        link.send("TEL ON")
    hb = threading.Event()

    def heartbeat():  # keeps a MANUAL run alive while this script is connected
        while not stop.is_set():
            if hb.is_set():
                link.send("HB")
            time.sleep(0.2)
    threading.Thread(target=heartbeat, daemon=True).start()

    try:
        if a.cmd:
            for c in a.cmd:
                link.send(c)
                if c.strip().upper().startswith("MODE MANUAL"):
                    hb.set()
                time.sleep(0.2)
            if a.duration:
                time.sleep(a.duration)
                link.send("STOP")
                time.sleep(0.5)
            return
        print("Connected. HELP lists the commands; :log FILE, :nolog, :quit.")
        for line in sys.stdin:
            s = line.strip()
            if s == ":quit":
                break
            if s.startswith(":log "):
                logger.open(s[5:].strip())
                link.send("TEL ON")
                continue
            if s == ":nolog":
                link.send("TEL OFF")
                logger.close()
                continue
            if s.upper().startswith("MODE MANUAL"):
                hb.set()
            elif s.upper().startswith("MODE "):
                hb.clear()
            link.send(s)
    except KeyboardInterrupt:
        pass
    finally:
        try:
            link.send("STOP")
            time.sleep(0.3)
        except OSError:
            pass
        stop.set()
        logger.close()


def tofstats(pairs):
    """Each pair FILE:TRUE_MM is a telemetry log taken with every sensor facing a flat wall at TRUE_MM
    (perpendicular, measured from the sensor face). Prints per-sensor bias/noise/dropout and suggested
    error_params.txt values (noise model sigma = max(tof_noise_std_m, pct * distance))."""
    names = ["right", "front", "left"]
    pts = []  # (true_m, std_m) per sensor and distance
    drop_tot = n_tot = 0
    for p in pairs:
        path, true_mm = p.rsplit(":", 1)
        true_mm = float(true_mm)
        with open(path, newline="") as f:
            rows = list(csv.DictReader(f))
        print(f"\n{path}  (true {true_mm:.0f} mm, {len(rows)} ticks)")
        for k, n in enumerate(names):
            key, st, fr = f"tof_{n[0]}_mm", f"st_{n[0]}", k
            vals, drops = [], 0
            for r in rows:
                if not (int(r["fresh"]) >> fr) & 1:
                    continue  # repeated sample, not a new measurement
                if int(r[st]) != 0:
                    drops += 1
                    continue
                vals.append(float(r[key]))
            n_ok = len(vals)
            if n_ok < 2:
                print(f"  {n:5s}: not enough valid samples ({n_ok}, {drops} dropouts)")
                continue
            mean = sum(vals) / n_ok
            sd = math.sqrt(sum((v - mean) ** 2 for v in vals) / (n_ok - 1))
            print(f"  {n:5s}: n {n_ok:4d}  mean {mean:7.1f}  bias {mean - true_mm:+6.1f} mm  std {sd:5.2f} mm  "
                  f"dropout {100 * drops / (n_ok + drops):4.1f}%")
            pts.append((true_mm / 1000, sd / 1000))
            drop_tot += drops
            n_tot += n_ok + drops
    if not pts:
        return
    base = min(s for _, s in pts)
    pct = max(s / d for d, s in pts if s > base * 1.2) if any(s > base * 1.2 for _, s in pts) else 0.0
    print("\nSuggested error_params.txt (measured; consider training with slightly wider values):")
    print(f"tof_noise_std_m {base:.4f}")
    print(f"tof_noise_pct_of_range {pct:.4f}")
    print(f"tof_dropout_rate {drop_tot / max(1, n_tot):.4f}")


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "tofstats":
        return tofstats(sys.argv[2:])
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", help="serial port, e.g. COM3 or /dev/ttyUSB0")
    ap.add_argument("--host", help="robot IP (access point: 192.168.4.1)")
    ap.add_argument("--tcp-port", type=int, default=3333)
    ap.add_argument("--log", help="write telemetry CSV here")
    ap.add_argument("--cmd", action="append", help="command to send (repeatable); non-interactive")
    ap.add_argument("--duration", type=float, help="with --cmd: seconds to wait, then STOP")
    ap.add_argument("--show-tel", action="store_true", help="also print telemetry lines")
    a = ap.parse_args()
    if not a.port and not a.host:
        ap.error("give --port or --host")
    run_link(a)


if __name__ == "__main__":
    main()
