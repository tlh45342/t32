"""Small authoritative DNS A-record engine; no recursion or external dependencies."""
import ipaddress
import struct
from pathlib import Path


def load_zones(folder):
    records = {}
    zones = set()
    for path in sorted(Path(folder).glob('*.zone')):
        origin = path.name.removesuffix('.zone').lower().rstrip('.')
        zones.add(origin)
        for line in path.read_text().splitlines():
            line = line.split(';', 1)[0].strip()
            if not line:
                continue
            parts = line.split()
            if parts[0].upper() == '$ORIGIN':
                origin = parts[1].lower().rstrip('.')
                zones.add(origin)
                continue
            if len(parts) != 5 or parts[2].upper() != 'IN' or parts[3].upper() != 'A':
                raise ValueError(f'{path}: unsupported record {line!r}')
            label, ttl, _, _, address = parts
            name = origin if label == '@' else (label[:-1] if label.endswith('.') else label + '.' + origin)
            ip = ipaddress.IPv4Address(address).packed
            records.setdefault(name.lower(), []).append((int(ttl), ip))
    return zones, records


def decode_name(data, pos):
    labels = []
    end = None
    seen = set()
    while True:
        if pos >= len(data) or pos in seen:
            raise ValueError('bad DNS name')
        seen.add(pos)
        size = data[pos]
        if size & 0xc0 == 0xc0:
            if pos + 1 >= len(data):
                raise ValueError('truncated compression pointer')
            target = ((size & 0x3f) << 8) | data[pos + 1]
            if end is None:
                end = pos + 2
            pos = target
            continue
        if size & 0xc0:
            raise ValueError('unsupported label type')
        pos += 1
        if size == 0:
            return '.'.join(labels).lower(), (end if end is not None else pos)
        if size > 63 or pos + size > len(data):
            raise ValueError('bad DNS label')
        labels.append(data[pos:pos + size].decode('ascii'))
        pos += size


def encode_name(name):
    result = bytearray()
    for label in name.rstrip('.').split('.'):
        raw = label.encode('ascii')
        if not 0 < len(raw) <= 63:
            raise ValueError('invalid label')
        result.append(len(raw))
        result.extend(raw)
    return bytes(result) + b'\0'


def answer(query, zones, records):
    if len(query) < 12:
        return None
    ident, flags, qd, _, _, _ = struct.unpack('!HHHHHH', query[:12])
    if flags & 0x8000:
        return None
    opcode = (flags >> 11) & 15
    rd = flags & 0x0100
    try:
        if qd != 1 or opcode:
            raise ValueError('unsupported query')
        name, end = decode_name(query, 12)
        if end + 4 > len(query):
            raise ValueError('short question')
        qtype, qclass = struct.unpack('!HH', query[end:end + 4])
    except (ValueError, UnicodeError):
        return struct.pack('!HHHHHH', ident, 0x8000 | rd | 1, 0, 0, 0, 0)
    question = query[12:end + 4]
    zone = any(name == z or name.endswith('.' + z) for z in zones)
    found = records.get(name, [])
    rcode = 0 if (not zone or found) else 3
    # REFUSED for domains outside configured zones; no recursion performed.
    if not zone:
        rcode = 5
    answers = found if qtype == 1 and qclass == 1 and zone else []
    response = bytearray(struct.pack('!HHHHHH', ident, 0x8000 | 0x0400 | rd | rcode, 1, len(answers), 0, 0))
    response.extend(question)
    for ttl, ip in answers:
        response.extend(b'\xc0\x0c')
        response.extend(struct.pack('!HHIH', 1, 1, ttl, 4))
        response.extend(ip)
    return bytes(response)
