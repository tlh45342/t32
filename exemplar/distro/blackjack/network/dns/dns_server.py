"""Host-side DNS UDP simulator. Guest UDP transport comes in the next phase."""
import argparse
import socket
from pathlib import Path
from dns_wire import answer, load_zones


def serve(host='127.0.0.1', port=1053, zone_dir=None):
    zone_dir = Path(zone_dir or Path(__file__).with_name('zones'))
    zones, records = load_zones(zone_dir)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind((host, port))
        print(f'dns-server: {host}:{port} zones={len(zones)} records={sum(map(len, records.values()))}', flush=True)
        while True:
            data, remote = sock.recvfrom(512)
            reply = answer(data, zones, records)
            if reply is not None:
                sock.sendto(reply, remote)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--bind', default='127.0.0.1')
    parser.add_argument('--port', type=int, default=1053)
    parser.add_argument('--zones', type=Path)
    args = parser.parse_args()
    serve(args.bind, args.port, args.zones)
