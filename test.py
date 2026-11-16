
import socket
import sys

if len(sys.argv) != 3:
    print(f"Usage: {sys.argv[0]} <pico-ip> <byte string>")
    sys.exit(1)

pico_ip = sys.argv[1]
pico_port = 50000

destination = (pico_ip, pico_port)

payload = bytearray(sys.argv[2],"utf-8")

payload.extend(b"\x00" * (256 - len(payload)))

with socket.socket(
    socket.AF_INET,
    socket.SOCK_DGRAM
) as sock:

    sock.settimeout(3.0)

    print(f"Sending to {destination}: {payload!r}")

    sock.sendto(payload, destination)

    data, sender = sock.recvfrom(2048)

    print(f"Received from {sender}: {data!r}")

    assert sender == destination
    assert data == payload

    print("PASS: UDP round-trip successful")

