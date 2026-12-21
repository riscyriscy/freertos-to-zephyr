#!/usr/bin/env python3
"""Drive the Zephyr shell of a QEMU mps2/an386 image through a TCP serial port.
usage: shell_session.py ELF COMMAND [COMMAND ...]   prints the text each command produced."""
import re, socket, subprocess, sys, time

elf, cmds = sys.argv[1], sys.argv[2:]
port = 5599
q = subprocess.Popen(["qemu-system-arm", "-machine", "mps2-an386", "-display", "none", "-monitor", "none",
                      "-icount", "shift=5,sleep=on", "-serial", f"tcp:127.0.0.1:{port},server=on,wait=off",
                      "-kernel", elf], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(1.0)
s = socket.create_connection(("127.0.0.1", port))
s.settimeout(0.5)
ansi = re.compile(rb"\x1b\[[0-9;?]*[A-Za-z]")

def read(wait):
    end, buf = time.time() + wait, b""
    while time.time() < end:
        try:
            d = s.recv(4096)
            if not d: break
            buf += d
        except socket.timeout:
            pass
    return ansi.sub(b"", buf).decode("ascii", "replace").replace("\r", "")

read(2.5)
for c in cmds:
    s.sendall(c.encode() + b"\r")
    out = read(2.0)
    lines = [l for l in out.split("\n") if l.strip() and not l.strip().startswith("uart:~$") or l.strip() not in ("uart:~$",)]
    print("uart:~$ " + c)
    for l in out.split("\n"):
        l = l.replace("uart:~$ ", "").rstrip()
        if l.strip() and l.strip() != c and "<inf> app" not in l and "thread_analyzer" not in l and "Total CPU" not in l:
            print(l)
try:
    pass
finally:
    pass
q.terminate(); q.wait()
