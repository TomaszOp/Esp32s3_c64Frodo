import sys
img = bytearray(174848)
spt = [0]+[21]*17+[19]*7+[18]*6+[17]*5
def off(t,s): return (sum(spt[1:t])+s)*256
def prg(text, addr=0x0801):
    line = bytes([0x99]) + b'"' + text.encode() + b'"'
    body = (10).to_bytes(2,'little') + line + b'\0'
    nxt = addr + 2 + len(body)
    return addr.to_bytes(2,'little') + nxt.to_bytes(2,'little') + body + b'\0\0'
files = [("HELLO", prg("HELLO NAV"), 17, 0), ("SECOND", prg("SECOND FILE"), 17, 1)]
b = off(18,0)
img[b]=18; img[b+1]=1; img[b+2]=0x41
name=b"NAVTEST".ljust(16,b'\xa0'); img[b+0x90:b+0xa0]=name
img[b+0xa0:b+0xa2]=b'\xa0\xa0'; img[b+0xa2:b+0xa4]=b"NT"; img[b+0xa4]=0xa0; img[b+0xa5:b+0xa7]=b"2A"
for t in range(1,36):
    e=b+4*t; n=spt[t]; img[e]=n; bits=(1<<n)-1; img[e+1:e+4]=bits.to_bytes(3,'little')
d = off(18,1); img[d]=0; img[d+1]=0xff
for i,(n,data,t,s) in enumerate(files):
    e=d+i*32; img[e+2]=0x82; img[e+3]=t; img[e+4]=s
    img[e+5:e+21]=n.encode().ljust(16,b'\xa0'); img[e+30]=1
    o=off(t,s); img[o]=0; img[o+1]=len(data)+1; img[o+2:o+2+len(data)]=data
open(sys.argv[1],'wb').write(img)
open(sys.argv[2],'wb').write(prg("PRG DIRECT"))
