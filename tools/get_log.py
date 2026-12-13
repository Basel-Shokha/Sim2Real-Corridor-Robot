"""get_log.py - download the robot's run log over the USB cable, finding the robot's port by itself.

    python tools/get_log.py              (or double-click get_log.bat in the repo folder)
    python tools/get_log.py --port COM7  (skip the search)

Saves into logs/:
    runlog_<time>_all.csv     every run stored on the robot (same columns as the web page's download)
    runlog_<time>_run<N>.csv  only the newest run

The robot keeps running while the port is open (DTR / RTS are released, so the ESP32 is not reset).
Close the Arduino IDE first: only one program can use the port at a time.
"""
import argparse
import os
import sys
import time

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    sys.exit("pyserial is missing. Install it once with:  pip install pyserial")

BAUD = 115200
# USB-serial chips found on ESP32 boards: Silicon Labs CP210x, WCH CH340/CH9102, FTDI, Espressif native USB
ESP_VIDS = {0x10C4, 0x1A86, 0x0403, 0x303A}


def open_port(name):
    s = serial.Serial()
    s.port, s.baudrate, s.timeout, s.write_timeout = name, BAUD, 0.2, 2
    s.dtr = False  # keep EN / IO0 released: no reset, no bootloader
    s.rts = False
    s.open()
    time.sleep(0.3)
    s.reset_input_buffer()
    return s


def is_robot(s):
    """Ask for the run log status; the robot answers 'run log: ...' within a second."""
    s.write(b"LOG STATUS RUN\n")
    end, buf = time.time() + 2.0, b""
    while time.time() < end:
        buf += s.read(512)
        if b"run log:" in buf:
            return True
    return False


def find_robot(port_arg):
    if port_arg:
        return port_arg, open_port(port_arg)
    ports = list(list_ports.comports())
    if not ports:
        sys.exit("No serial ports found. Is the robot plugged in with a data USB cable?")
    ports.sort(key=lambda p: (p.vid not in ESP_VIDS, p.device))  # likely ESP32 boards first
    busy = []
    for p in ports:
        try:
            s = open_port(p.device)
        except serial.SerialException as e:
            if "denied" in str(e).lower() or "busy" in str(e).lower():
                busy.append(p.device)
            continue
        try:
            if is_robot(s):
                return p.device, s
        except serial.SerialException:
            pass
        s.close()
    if busy:
        sys.exit(f"{', '.join(busy)} is in use by another program (Arduino IDE / Serial Monitor?). Close it and try again.")
    sys.exit("The robot did not answer on any port: " + ", ".join(p.device for p in ports)
             + ". Is it powered and running shared_with_simulator?")


def download(s):
    s.reset_input_buffer()
    s.write(b"LOG GET RUN\n")
    header, rows, total = None, [], None
    last_rx, last_say = time.time(), 0
    buf = b""
    while True:
        chunk = s.read(4096)
        if chunk:
            last_rx = time.time()
            buf += chunk
        elif time.time() - last_rx > 10:
            print(f"\nThe robot stopped sending after {len(rows)} rows; saving what arrived.")
            return header, rows, False
        *lines, buf = buf.split(b"\n")
        for raw in lines:
            ln = raw.decode("utf-8", "replace").strip()
            if ln.startswith("RLOG BEGIN"):
                total = int(ln.split()[-1]) if ln.split()[-1].isdigit() else None
                print(f"Robot has {total} records.")
            elif ln.startswith("RLH,"):
                header = ln[4:]
            elif ln.startswith("RL,"):
                rows.append(ln[3:])
            elif ln.startswith("RLOG END"):
                return header, rows, True
            elif ln and not ln.startswith(("TEL", "T,", "R,", "RH,", "OK sending")):
                print(f"\n  robot says: {ln}")  # anything else (a reboot, an error) explains a stalled download
        if time.time() - last_say > 0.5:
            last_say = time.time()
            print(f"\r  {len(rows)}" + (f" / {total}" if total else "") + " rows", end="", flush=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", help="serial port (default: search for the robot)")
    a = ap.parse_args()

    name, s = find_robot(a.port)
    print(f"Robot found on {name}. Downloading the run log...")
    try:
        header, rows, complete = download(s)
    finally:
        s.close()
    print(f"\r  {len(rows)} rows received" + ("" if complete else " (incomplete)"))
    if not header or not rows:
        sys.exit("The robot's run log is empty (no runs since LOG CLEAR / the last flash).")

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = os.path.join(root, "logs")
    os.makedirs(out, exist_ok=True)
    stamp = time.strftime("%Y%m%d_%H%M%S")
    cols = header.split(",")
    ri = cols.index("run") if "run" in cols else None

    p_all = os.path.join(out, f"runlog_{stamp}_all.csv")
    with open(p_all, "w", newline="") as f:
        f.write(header + "\n" + "\n".join(rows) + "\n")
    print(f"Saved {p_all}")
    if ri is not None:
        last = rows[-1].split(",")[ri]
        mine = [r for r in rows if r.split(",")[ri] == last]
        p_last = os.path.join(out, f"runlog_{stamp}_run{last}.csv")
        with open(p_last, "w", newline="") as f:
            f.write(header + "\n" + "\n".join(mine) + "\n")
        print(f"Saved {p_last}  (newest run {last}, {len(mine)} rows)")


if __name__ == "__main__":
    main()
