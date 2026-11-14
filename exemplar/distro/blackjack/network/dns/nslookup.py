"""Minimal DNS UDP client for host-side simulation."""
import argparse
import ipaddress
import socket
import struct
from pathlib import Path
from dns_wire import encode_name, decode_name


def config(path):
    server, search = '127.0.0.1', ''
    for line in Path(path).read_text().splitlines():
        parts = line.split('#', 1)[0].split()
        if len(parts) >= 2 and parts[0] == 'nameserver':
            server = parts[1]
        if len(parts) >= 2 and parts[0] == 'search':
            search = parts[1]
    return server, search


def lookup(name, server, port=1053, timeout=2):
    request = struct.pack('!HHHHHH', 0x1234, 0x0100, 1, 0, 0, 0) + encode_name(name) + struct.pack('!HH', 1, 1)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.settimeout(timeout)
        sock.sendto(request, (server, port))
        response, _ = sock.recvfrom(512)
    if len(response) < 12:
        raise ValueError('short DNS response')
    ident, flags, qd, an, _, _ = struct.unpack('!HHHHHH', response[:12])
    if ident != 0x1234 or not flags & 0x8000:
        raise ValueError('invalid DNS response')
    if flags & 15:
        raise ValueError(f'DNS response code {flags & 15}')
    pos = 12
    for _ in range(qd):
        _, pos = decode_name(response, pos)
        pos += 4
    addresses = []
    for _ in range(an):
        _, pos = decode_name(response, pos)
        kind, klass, ttl, length = struct.unpack('!HHIH', response[pos:pos + 10]);pos += 10
        if kind == 1 and klass == 1 and length == 4:
            addresses.append(str(ipaddress.IPv4Address(response[pos:pos + 4])))
        pos += length
    return addresses


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('name')
    parser.add_argument('--server')
    parser.add_argument('--port', type=int, default=1053)
    parser.add_argument('--resolv', default=Path(__file__).with_name('resolv.conf'))
    args = parser.parse_args()
    configured, search = config(args.resolv)
    server = args.server or configured
    name = args.name if '.' in args.name or not search else args.name + '.' + search
    try:
        addresses = lookup(name, server, args.port)
        print('Server:',server)
        print('Name:',name)
        for addr in addresses:print('Address:',addr)
    except (OSError, ValueError) as error:
        parser.exit(1, f'nslookup: {error}\n')
