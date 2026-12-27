Put the C64 ROM files here (found by name and size, case does not matter):

  basic*   8192 B   e.g. "Basic ROM", basic.901226-01.bin
  kernal*  8192 B   e.g. "Kernal ROM", kernal.901227-03.bin
  char*    4096 B   e.g. "Char ROM", chargen.901225-01.bin
  *1541*  16384 B   e.g. "1541 ROM", dos1541-325302-01+901229-05.bin  (optional)

Without the 1541 ROM the emulator uses fast IEC emulation (no drive CPU).
Upload to flash:  pio run -t uploadfs

