#!/usr/bin/env python3
"""Find which code references each "source/*.c" assert string in the main EXE.

Prints, for every source file string, the lui/addiu reference sites, and then the minimal
code extent (whole functions, using the Ghidra exports) known to belong to that file.
Used to cut the EXE text into per-source-file segments in config/main.yaml.
Run from the repo root; needs disc/file_system/SLUS_003.93 and docs/ghidra_exports/*.csv.
"""
import struct,re,collections
d=open('disc/file_system/SLUS_003.93','rb').read()[0x800:]
B=0x80010000
W=lambda a: struct.unpack_from('<I',d,a-B)[0]
strs=[(B+m.start(),m.group()[:-1].decode()) for m in re.finditer(rb'source/[\x20-\x7e]*\x00',d)]
strs=[s for s in strs if s[0]<0x80062000]
want={a:p for a,p in strs}
refs=collections.defaultdict(list)
for a in range(0x80020000,0x800619f4,4):
    w=W(a)
    if w>>26==0x0f:
        rt=(w>>16)&31; hi=w&0xffff
        for k in range(a+4,a+4+64,4):
            x=W(k)
            if x>>26==0x09 and ((x>>21)&31)==rt:
                lo=struct.unpack_from('<h',d,k-B)[0]
                A=((hi<<16)+lo)&0xffffffff
                if A in want: refs[A].append(k)
for A,p in sorted(want.items()):
    print('%08x %-30s %s'%(A,p,' '.join('%08x'%r for r in refs.get(A,[])[:5])))
print('---- file ranges')
import csv
fs={}
for f in ['docs/ghidra_exports/bat_and_rob_funcs.csv','docs/ghidra_exports/bat_and_rob_funcs_old.csv']:
    for r in csv.DictReader(open(f,encoding='utf-8')):
        l=r['Location']
        if re.fullmatch(r'8[0-9a-f]{7}',l):
            a=int(l,16)
            if 0x80020000<=a<0x8006A800: fs[a]=max(fs.get(a,0),int(r['Function Size']))
starts=sorted(fs)
import bisect
def func_of(a):
    i=bisect.bisect_right(starts,a)-1
    s=starts[i]; return s,s+fs[s]
rng=[]
for A,p in sorted(want.items()):
    r=refs.get(A,[])
    if not r: continue
    s=func_of(min(r))[0]; e=func_of(max(r))[1]
    rng.append((s,e,p))
rng.sort()
for s,e,p in rng: print('%08x-%08x %6d  %s'%(s,e,e-s,p))
