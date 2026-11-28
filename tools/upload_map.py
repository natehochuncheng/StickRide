"""Upload a .srmap to StickRide over USB. Requires pyserial."""

import struct
import sys
import time
from pathlib import Path
import serial

if len(sys.argv) != 3:
    raise SystemExit("Usage: python tools/upload_map.py PORT MAP.srmap")
data = Path(sys.argv[2]).read_bytes()
if not 0 < len(data) <= 500_000:
    raise SystemExit("Map must be between 1 and 500,000 bytes")
port = serial.Serial()
port.port, port.baudrate, port.timeout = sys.argv[1], 115200, 15
port.dtr = port.rts = False
with port:
    time.sleep(2)
    port.reset_input_buffer()
    port.write(b"M" + struct.pack("<I", len(data)))
    port.flush()
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        if b"MAP_READY" in port.readline():
            break
    else:
        raise SystemExit("Device did not start map upload")
    for offset in range(0, len(data), 256):
        port.write(data[offset : offset + 256])
        port.flush()
        if port.read(1) != b"K":
            raise SystemExit(f"Upload interrupted at byte {offset}")
    deadline = time.monotonic() + 30
    while time.monotonic() < deadline:
        line = port.readline().decode(errors="replace").strip()
        if line.startswith("MAP_OK"):
            print(line)
            break
        if line.startswith("MAP_FAIL"):
            raise SystemExit(line)
    else:
        raise SystemExit("Device did not confirm map installation")
