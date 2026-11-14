#!/usr/bin/env python3
"""robot_link.py - talk to robot_fw over USB serial or WiFi (TCP port 3333) with the firmware's command set,
and stream its telemetry to a CSV log.

  python tools/robot_link.py --port COM3                       # USB, interactive
  python tools/robot_link.py --host 192.168.4.1                # WiFi (robot's access point), interactive
  python tools/robot_link.py --host 192.168.4.1 --log run1.csv --cmd "MODE NN" --cmd START --duration 20
  python tools/robot_link.py tofstats f200.csv:200 f400.csv:400   # ToF bias/noise/dropout -> error_params.txt

SENSORS profile (LOAD SENSORS, motors off): live readings are saved to sensors_live_<time>.csv with a summary
line every 2 s; when you reconnect the robot prints what it measured while you were away, and LOG GET saves its
flash log to sensors_flash_<time>.csv.

Interactive: type any firmware command (HELP lists them). The robot's output is printed above your input
line, so typing is never mixed with incoming lines. If the link drops (WiFi reset), it reconnects by itself and
keeps logging to the same file. Extra local commands:
  :log FILE   start logging telemetry to FILE (sends TEL ON)      :nolog   stop logging
  :quit       leave (sends STOP first)
Telemetry lines start with "T,", the header with "H,". Everything else is printed.
Serial needs pyserial (pip install pyserial); WiFi needs nothing extra.
"""
import argparse
import csv
import math
import os
import socket
import sys
import threading
import time


class Link:
    """Serial or TCP link that survives drops: any send/receive error closes the connection and reconnects with
    back-off (0.5 s .. 5 s). on_reconnect() is called after every successful reconnect (to re-enable telemetry).
    The robot keeps running while the PC reconnects (only MANUAL mode stops on link loss, by design)."""

    def __init__(self, port=None, host=None, tcp_port=3333, baud=921600, say=print):
        self.port, self.host, self.tcp_port, self.baud, self.say = port, host, tcp_port, baud, say
        self.sock = self.ser = None
        self.buf = b""
        self.on_reconnect = None
        self.closing = False  # set when the script exits: do not reconnect any more
        self.lock = threading.Lock()
        self._open()

    def _open(self):
        if self.host:
            self.sock = socket.create_connection((self.host, self.tcp_port), timeout=5)
            self.sock.settimeout(0.2)
        else:
            import serial  # pyserial
            # DTR / RTS drive the ESP32's EN (reset) and IO0 (boot) pins through the board's auto-reset circuit.
            # pyserial's defaults can hold the chip in reset or in the bootloader while the port is open (on
            # Windows: no answer at all, 'Write timeout'). Open with both released: the robot keeps running.
            ser = serial.Serial()
            ser.port, ser.baudrate, ser.timeout, ser.write_timeout = self.port, self.baud, 0.2, 2
            ser.dtr = False
            ser.rts = False
            ser.open()
            self.ser = ser
            time.sleep(0.3)
        self.buf = b""

    def _close(self):
        for c in (self.sock, self.ser):
            try:
                if c: c.close()
            except Exception:
                pass
        self.sock = self.ser = None

    def reconnect(self, why):
        if self.closing:
            raise ConnectionError(f"link closed ({why})")
        with self.lock:
            self._close()
            self.say(f"[link lost: {why}; reconnecting...]")
            delay = 0.5
            while not self.closing:
                try:
                    self._open()
                    break
                except Exception as e:  # OSError, serial.SerialException
                    self.say(f"[reconnect failed: {e}; retry in {delay:.1f} s]")
                    time.sleep(delay)
                    delay = min(5.0, delay * 2)
            if self.closing:
                raise ConnectionError("link closed")
            self.say("[reconnected]")
        if self.on_reconnect:
            self.on_reconnect()

    def send(self, line):
        data = (line.strip() + "\n").encode()
        for _ in range(3):
            try:
                if self.sock:
                    self.sock.sendall(data)
                else:
                    self.ser.write(data)
                return True
            except Exception as e:
                self.reconnect(e)
        return False

    def lines(self):
        """Yields complete lines as they arrive (None on a quiet timeout). Reconnects on errors."""
        while True:
            try:
                if self.sock:
                    try:
                        chunk = self.sock.recv(4096)
                    except socket.timeout:
                        chunk = b""
                    else:
                        if chunk == b"":
                            raise ConnectionResetError("closed by the robot")
                else:
                    chunk = self.ser.read(4096)
            except Exception as e:  # ConnectionResetError (WinError 10054), SerialException, ...
                try:
                    self.reconnect(e)
                except ConnectionError:
                    return  # the script is exiting
                continue
            if chunk:
                self.buf += chunk
            while b"\n" in self.buf:
                ln, self.buf = self.buf.split(b"\n", 1)
                yield ln.decode(errors="replace").rstrip("\r")
            if not chunk:
                yield None


class Console:
    """Keeps the line you are typing separate from the robot's output. Incoming lines are printed ABOVE the
    prompt and the prompt + your unfinished line are redrawn under them, so output never splices into what you
    type (before: 'CAL SPIN 5CAL TOF 300 200'). Uses msvcrt on Windows, termios on Linux/macOS; falls back
    to plain input() when stdin is not a terminal."""
    PROMPT = "> "

    def __init__(self):
        self.lock = threading.Lock()
        self.buf = ""
        self.tty = sys.stdin.isatty()
        self.win = os.name == "nt"
        if self.win:
            os.system("")  # enables ANSI escape handling in the Windows console

    def print(self, text):
        with self.lock:
            if not self.tty:
                print(text, flush=True)
                return
            sys.stdout.write("\r\x1b[2K" + text + "\n" + self.PROMPT + self.buf)
            sys.stdout.flush()

    def _redraw(self):
        sys.stdout.write("\r\x1b[2K" + self.PROMPT + self.buf)
        sys.stdout.flush()

    def lines(self):
        """Yields each line the user enters."""
        if not self.tty:
            for ln in sys.stdin:
                yield ln.rstrip("\r\n")
            return
        if self.win:
            import msvcrt
            with self.lock:
                self._redraw()
            while True:
                if not msvcrt.kbhit():
                    time.sleep(0.02)
                    continue
                ch = msvcrt.getwch()
                with self.lock:
                    if ch in ("\r", "\n"):
                        line, self.buf = self.buf, ""
                        sys.stdout.write("\r\x1b[2K" + self.PROMPT + line + "\n" + self.PROMPT)
                        sys.stdout.flush()
                    elif ch == "\x08":
                        self.buf = self.buf[:-1]; self._redraw(); continue
                    elif ch == "\x03":
                        raise KeyboardInterrupt
                    elif ch in ("\x00", "\xe0"):
                        msvcrt.getwch(); continue  # arrow / function keys: ignored
                    else:
                        self.buf += ch; self._redraw(); continue
                yield line
        else:
            import termios, tty, select
            fd = sys.stdin.fileno()
            old = termios.tcgetattr(fd)
            try:
                tty.setcbreak(fd)
                with self.lock:
                    self._redraw()
                while True:
                    r, _, _ = select.select([sys.stdin], [], [], 0.05)
                    if not r:
                        continue
                    ch = sys.stdin.read(1)
                    with self.lock:
                        if ch in ("\r", "\n"):
                            line, self.buf = self.buf, ""
                            sys.stdout.write("\r\x1b[2K" + self.PROMPT + line + "\n" + self.PROMPT)
                            sys.stdout.flush()
                        elif ch in ("\x7f", "\x08"):
                            self.buf = self.buf[:-1]; self._redraw(); continue
                        elif ch == "\x04":
                            return
                        else:
                            self.buf += ch; self._redraw(); continue
                    yield line
            finally:
                termios.tcsetattr(fd, termios.TCSADRAIN, old)


class Logger:
    def __init__(self):
        self.f = None
        self.lock = threading.Lock()
        self.rows = 0
        self.header_written = False

    def open(self, path, say=print):
        with self.lock:
            self.close_nolock(say)
            self.f = open(path, "w", newline="")
            self.rows = 0
            self.header_written = False
            say(f"[logging telemetry to {path}]")

    def close_nolock(self, say=print):
        if self.f:
            self.f.close()
            say(f"[log closed, {self.rows} rows]")
        self.f = None

    def close(self, say=print):
        with self.lock:
            self.close_nolock(say)

    @property
    def active(self):
        return self.f is not None

    def write(self, line):
        with self.lock:
            if not self.f:
                return
            if line.startswith("H,"):
                if not self.header_written:  # after a reconnect TEL ON prints the header again: write it once
                    self.f.write(line[2:] + "\n")
                    self.header_written = True
            elif line.startswith("T,"):
                self.f.write(line[2:] + "\n")
                self.f.flush()
                self.rows += 1


class SensorStream:
    """SENSORS profile (LOAD SENSORS). Live "R," records are written to a CSV (--sens-log, default
    sensors_live_<time>.csv) and summarised on screen every 2 s instead of printing 50 lines/s.
    A "LOG BEGIN ... LOG END" block (LOG GET) is saved to sensors_flash_<time>.csv."""

    def __init__(self, say, live_path=None):
        self.say, self.live_path = say, live_path
        self.live = self.dump = None
        self.header = None
        self.win = []           # rows of the last 2 s for the on-screen summary
        self.t_last_print = time.time()
        self.dump_rows = 0

    def handle(self, ln):
        """Returns True if the line belonged to the sensor stream / log download."""
        # FINAL profile run log (LOG GET in FINAL): RLOG BEGIN / RLH,<header> / RL,<row> / RLOG END -> runlog_<time>.csv
        if ln.startswith("RLOG BEGIN"):
            path = time.strftime("runlog_%Y%m%d_%H%M%S.csv")
            self.rdump, self.rrows = open(path, "w", newline=""), 0
            self.rtotal = int(ln.split()[-1]) if ln.split()[-1].isdigit() else 0
            self.say(f"[downloading the robot's run log ({ln.split()[-1]} records) -> {path}; saved as it arrives, "
                     f":quit keeps what has come so far]")
            return True
        if ln.startswith("RLH,"):
            if getattr(self, "rdump", None):
                self.rdump.write(ln[4:] + "\n")
            return True
        if ln.startswith("RL,"):
            if getattr(self, "rdump", None):
                self.rdump.write(ln[3:] + "\n")
                self.rrows += 1
                if self.rrows % 100 == 0:
                    self.rdump.flush()  # on disk as it arrives: quitting early keeps everything received
                if self.rrows % 500 == 0:
                    self.say(f"[run log: {self.rrows}" + (f" of {self.rtotal}" if self.rtotal else "") + " rows]")
            return True
        if ln.startswith("RLOG END"):
            if getattr(self, "rdump", None):
                self.rdump.close()
                self.say(f"[run log saved: {self.rrows} rows. Analyse: python tools/analyze_run.py {self.rdump.name}]")
            self.rdump = None
            return True
        if ln.startswith("RH,") or ln.startswith("LH,"):
            self.header = ln[3:]
            if ln.startswith("LH,") and self.dump:
                self.dump.write(self.header + "\n")
            return True
        if ln.startswith("LOG BEGIN"):
            path = time.strftime("sensors_flash_%Y%m%d_%H%M%S.csv")
            self.dump = open(path, "w", newline="")
            self.dump_rows = 0
            self.say(f"[downloading the robot's sensor log ({ln.split()[-1]} records) -> {path}]")
            return True
        if ln.startswith("LOG END"):
            if self.dump:
                self.dump.close()
                self.say(f"[sensor log saved: {self.dump_rows} rows]")
            self.dump = None
            return True
        if ln.startswith("L,"):
            if self.dump:
                self.dump.write(ln[2:] + "\n")
                self.dump_rows += 1
                if self.dump_rows % 2000 == 0:
                    self.say(f"[... {self.dump_rows} rows]")
            return True
        if ln.startswith("R,"):
            if self.live is None:
                path = self.live_path or time.strftime("sensors_live_%Y%m%d_%H%M%S.csv")
                self.live = open(path, "a", newline="")
                if self.header and self.live.tell() == 0:
                    self.live.write(self.header + "\n")
                self.say(f"[live sensor stream -> {path}]")
            self.live.write(ln[2:] + "\n")
            self.win.append(ln[2:].split(","))
            now = time.time()
            if now - self.t_last_print >= 2.0 and self.win:
                self._print_window(now - self.t_last_print)
                self.t_last_print = now
                self.win = []
            return True
        return False

    def _print_window(self, span):
        try:
            per = [float(r[15]) for r in self.win]
            ages = [float(r[12 + k]) for r in self.win for k in range(3) if int(r[7]) >> k & 1]
            mm = [[int(r[1 + k]) for r in self.win] for k in range(3)]
            self.say(f"[sensors {len(self.win) / span:4.1f} Hz | period {sum(per) / len(per):5.2f} ms (max {max(per):5.2f}) | "
                     f"age {sum(ages) / max(1, len(ages)):4.2f} ms (max {max(ages or [0]):4.2f}) | "
                     f"R {sum(mm[0]) / len(mm[0]):6.1f}  F {sum(mm[1]) / len(mm[1]):6.1f}  L {sum(mm[2]) / len(mm[2]):6.1f} mm]")
        except (ValueError, IndexError):
            pass

    def close(self):
        for f in (self.live, self.dump):
            if f:
                f.close()
        if getattr(self, "rdump", None):  # quit during a run-log download: keep what arrived
            self.rdump.close()
            self.say(f"[run log saved (incomplete): {self.rrows} rows in {self.rdump.name}]")
            self.rdump = None


def reader(link, logger, stop, say, quiet_tel=True, sens=None):
    for ln in link.lines():
        if stop.is_set():
            return
        if ln is None:
            continue
        if sens and sens.handle(ln):
            continue
        if ln.startswith(("T,", "H,")):
            logger.write(ln)
            if not quiet_tel:
                say(ln)
        else:
            say(ln)


def run_link(a):
    con = Console()
    link = Link(port=a.port, host=a.host, tcp_port=a.tcp_port, baud=a.baud, say=con.print)
    logger = Logger()
    stop = threading.Event()
    hb = threading.Event()
    # After a reconnect the robot has a fresh connection: re-enable telemetry if we are logging.
    link.on_reconnect = lambda: link.send("TEL ON") if logger.active else None
    sens = SensorStream(con.print, a.sens_log)
    th = threading.Thread(target=reader, args=(link, logger, stop, con.print, not a.show_tel, sens), daemon=True)
    th.start()
    if a.log:
        logger.open(a.log, con.print)
        link.send("TEL ON")

    def heartbeat():
        # Every 0.2 s while MANUAL runs (link watchdog), otherwise every 1 s: a serial-connected PC counts as
        # "present" for the SENSORS profile only while it talks.
        n = 0
        while not stop.is_set():
            if hb.is_set() or n % 5 == 0:
                try:
                    link.send("HB")
                except ConnectionError:
                    return  # exiting
            n += 1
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
                link.closing = True
                try:
                    link.send("STOP")
                except ConnectionError:
                    pass
                time.sleep(0.5)
            return
        con.print("Connected. HELP lists the commands; :log FILE, :nolog, :quit.")
        for line in con.lines():
            s = line.strip()
            if not s:
                continue
            if s == ":quit":
                break
            if s.startswith(":log "):
                logger.open(s[5:].strip(), con.print)
                link.send("TEL ON")
                continue
            if s == ":nolog":
                link.send("TEL OFF")
                logger.close(con.print)
                continue
            if s.upper().startswith("MODE MANUAL"):
                hb.set()
            elif s.upper().startswith("MODE "):
                hb.clear()
            link.send(s)
    except KeyboardInterrupt:
        pass
    finally:
        link.closing = True  # STOP once on the current connection; never wait for a reconnect while exiting
        try:
            link.send("STOP")
            time.sleep(0.3)
        except Exception:
            pass
        stop.set()
        logger.close(con.print)
        sens.close()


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
    ap.add_argument("--baud", type=int, default=921600, help="serial baud (firmware: 921600; older builds 115200)")
    ap.add_argument("--host", help="robot IP (access point: 192.168.4.1)")
    ap.add_argument("--tcp-port", type=int, default=3333)
    ap.add_argument("--log", help="write telemetry CSV here")
    ap.add_argument("--cmd", action="append", help="command to send (repeatable); non-interactive")
    ap.add_argument("--duration", type=float, help="with --cmd: seconds to wait, then STOP")
    ap.add_argument("--show-tel", action="store_true", help="also print telemetry lines")
    ap.add_argument("--sens-log", help="CSV for the live SENSORS stream (default sensors_live_<time>.csv)")
    a = ap.parse_args()
    if not a.port and not a.host:
        ap.error("give --port or --host")
    run_link(a)


if __name__ == "__main__":
    main()
