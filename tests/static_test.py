"""Validate the actual boot artifact, not its behavior in an emulator."""
import pathlib, struct, subprocess
root=pathlib.Path(__file__).resolve().parents[1]
p=root/'build/mistios.elf'; b=p.read_bytes()
assert b[:6]==b'\x7fELF\x01\x01', 'not little endian ELF32'
assert struct.unpack_from('<H',b,18)[0]==3, 'not i386'
magic=struct.pack('<I',0x1BADB002); i=b[:8192].find(magic)
assert i>=0 and i%4==0, 'bad multiboot location'
m,f,c=struct.unpack_from('<III',b,i);assert (m+f+c)&0xffffffff==0
entry,phoff=struct.unpack_from('<II',b,24)
phentsize,phnum=struct.unpack_from('<HH',b,42)
loads=[struct.unpack_from('<8I',b,phoff+n*phentsize) for n in range(phnum)]
loads=[x for x in loads if x[0]==1]
assert any(v<=entry<v+ms and flags&1 for _,_,v,_,_,ms,flags,_ in loads)
assert all(pa+ms<=0x800000 and fs<=ms for _,_,_,pa,fs,ms,_,_ in loads)
assert not subprocess.check_output(['nm','-u',str(p)]).strip(), 'unresolved symbols'
print('PASS ELF32 / i386 / Multiboot checksum / entry / segment bounds / no undefined symbols')
