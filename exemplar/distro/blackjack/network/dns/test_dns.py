import socket
import struct
import threading
import unittest
from pathlib import Path
from dns_wire import answer, encode_name, load_zones
from nslookup import lookup

ZONES, RECORDS = load_zones(Path(__file__).with_name('zones'))

class DNSTests(unittest.TestCase):
    def query(self, name, kind=1):
        request = struct.pack('!HHHHHH', 0x1234, 0x0100, 1, 0, 0, 0) + encode_name(name) + struct.pack('!HH', kind, 1)
        return answer(request, ZONES, RECORDS)
    def test_example(self):
        response=self.query('www.example.local')
        self.assertEqual(struct.unpack('!H',response[6:8])[0],1)
        self.assertEqual(response[-4:],socket.inet_aton('10.0.0.10'))
    def test_google(self):
        self.assertEqual(self.query('www.google.com')[-4:],socket.inet_aton('142.250.72.14'))
    def test_cnn(self):
        self.assertEqual(self.query('www.cnn.com')[-4:],socket.inet_aton('151.101.3.5'))
    def test_nxdomain(self):
        self.assertEqual(self.query('missing.example.local')[3] & 15,3)
    def test_refused(self):
        self.assertEqual(self.query('outside.test')[3] & 15,5)
    def test_unsupported_type(self):
        self.assertEqual(struct.unpack('!H',self.query('www.cnn.com',28)[6:8])[0],0)
    def test_malformed(self):
        self.assertIsNone(answer(b'abc',ZONES,RECORDS))
    def test_udp_roundtrip(self):
        server=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
        server.bind(('127.0.0.1',0));server.settimeout(3)
        port=server.getsockname()[1]
        def serve_once():
            try:
                data,remote=server.recvfrom(512)
                server.sendto(answer(data,ZONES,RECORDS),remote)
            finally:server.close()
        thread=threading.Thread(target=serve_once)
        thread.start()
        try:self.assertEqual(lookup('www.example.local','127.0.0.1',port),['10.0.0.10'])
        finally:thread.join(4)

if __name__=='__main__':unittest.main(verbosity=2)
