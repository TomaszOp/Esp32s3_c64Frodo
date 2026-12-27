# Test .tap in the KERNAL format: python3 mktap.py OUT.tap   (BASIC program: PRINT "TAPE OK")
import sys
S, M, L = 0x30, 0x42, 0x56          # pulse lengths / 8 cycles
out = bytearray()
def byte(b):
    out.extend((L, M)); par = 1
    for i in range(8):
        bit = b >> i & 1; par ^= bit
        out.extend((M, S) if bit else (S, M))
    out.extend((M, S) if par else (S, M))
def block(data, leader):
    chk = 0
    for d in data: chk ^= d
    for rep in (0x80, 0):           # every block is recorded twice
        out.extend([S] * leader)
        for i in range(9, 0, -1): byte(rep | i)
        for d in data: byte(d)
        byte(chk); out.extend((L, S)); leader = 79
    out.extend([S] * 78)
text = b'\x99"TAPE OK"\0'
addr = 0x0801; nxt = addr + 4 + len(text)
prg = nxt.to_bytes(2, 'little') + (10).to_bytes(2, 'little') + text + b'\0\0'
end = addr + len(prg)
head = bytes([1]) + addr.to_bytes(2, 'little') + end.to_bytes(2, 'little') + b'TAPETEST'.ljust(187)
block(head, 0x6a00 // 4)
out.extend((0, 0, 0x40, 0x0f))      # 1 s pause (long pulse, TAP version 1)
block(prg, 0x1a00)
open(sys.argv[1], 'wb').write(b'C64-TAPE-RAW\1\0\0\0' + len(out).to_bytes(4, 'little') + out)
