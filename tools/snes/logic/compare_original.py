import re,glob,collections,sys,time
t0=time.time()
TOP='/Users/jeffreywilbur/projects/strutb/rondoofblood/'
# RAM names: original ram.inc names; word pairs -> new name
ramaddr={}
for m in re.finditer(r'^(\w+)\s*=\s*\$([0-9A-Fa-f]+)',open(TOP+'asm/rondo/include/ram.inc').read(),re.M):
    ramaddr[m.group(1)]=int(m.group(2),16)
ram=set(ramaddr)
byaddr=collections.defaultdict(set)
for n,a in ramaddr.items(): byaddr[a].add(n)
w2={}
for ln in open(TOP+'snes/game/WORDS.txt'):
    if ln.startswith('#') or not ln.strip(): continue
    n,lo,hi,_=ln.split(); w2[lo]=n; w2[hi]=n
state=set(re.findall(r'^(\w+)\s*=',open(TOP+'build/snes/logic/gen/state.inc').read(),re.M))
CALLI=re.compile(r'^\s*(jsr|jmp|bsr|CALL|JUMP|jsl|beq|bne|bcc|bcs|bmi|bpl|bvc|bvs|bra|brl)\s+([A-Za-z_]\w*)')
def body(lines,port=False):
    calls=[];mem=set();a16=False
    for ln in lines:
        s=ln.split(';')[0]
        st=s.strip()
        if st=='.a16': a16=True
        elif st=='.a8': a16=False
        if not s.strip(): continue
        m=CALLI.match(s)
        if m:
            n=m.group(2)
            if n.endswith('__L'): n=n[:-3]
            if n.startswith('NEAR_'): n=n[5:]
            if n in ORIG_NAMES: calls.append(n)
            continue
        for tok in re.findall(r'(?<![\w$@.])([A-Za-z_]\w*)',s):
            t=w2.get(tok,tok)
            if t in ram or t in state or tok in ram:
                mem.add(t)
                if port and a16 and tok in ramaddr:
                    for n2 in byaddr[ramaddr[tok]+1]: mem.add(w2.get(n2,n2))
    return calls,mem
def split(path,hdr):
    out={};cur=None;buf=[]
    for ln in open(path,errors='replace'):
        m=hdr.match(ln)
        if m:
            if cur: out[cur]=buf
            cur=m.group(1);buf=[];continue
        if cur: buf.append(ln)
    if cur: out[cur]=buf
    return out
orig={};NEXT={}
for p in glob.glob(TOP+'asm/rondo/**/*.s',recursive=True):
    blocks=split(p,re.compile(r'^; @routine\s+\S+\s+(\w+)'))
    for name,lines in blocks.items():
        # body from the label line on
        i=next((k for k,l in enumerate(lines) if l.startswith(name+':')),0)
        orig[name]=lines[i+1:]
    names=list(blocks)
    for a,b in zip(names,names[1:]): NEXT[a]=b
ORIG_NAMES=set(orig)
conv={}
for p in glob.glob(TOP+'snes/game/*.s'):
    for name,lines in split(p,re.compile(r'^; @original\s+(\w+)')).items():
        i=next((k for k,l in enumerate(lines) if l.startswith(name+':')),None)
        if i is None: continue
        conv[name]=(p.split('/')[-1],lines[i+1:])
res=collections.Counter(); bad=[]
for name,(f,cl) in conv.items():
    if name not in orig: res['no original found']+=1; continue
    oc,om=body(orig[name]); cc,cm=body(cl,True)
    HW=lambda n: n.startswith(('VCE_','VDC_','PSG_','TIMER_','CD_','ADPCM_','zBios','IRQ')) or n in ('ZeroPage','KernelZeros','zRamBaseBank','zVdcReg','zVdcCrLo','zVdcCrHi') or n.endswith('Bank')
    cc2=[c for c in cc if c!=NEXT.get(name)]
    # a port call to the routine the original falls into is the same flow
    if cc2!=cc and oc==cc2: cc=cc2
    callok = oc==cc
    miss={m for m in om-cm if not HW(m)}; extra={m for m in cm-om if not HW(m)}
    if callok and not miss and not extra: res['match']+=1
    else:
        res['differ']+=1; bad.append((f,name,callok,sorted(miss),sorted(extra),oc,cc))
print(dict(res), 'seconds %.1f'%(time.time()-t0))
with open(sys.argv[1],'w') as o:
    for f,n,ok,mi,ex,oc,cc in sorted(bad):
        o.write(f'{f} {n}: calls {"same" if ok else "DIFFER"}; memory only in original {mi}; only in port {ex}\n')
        if not ok: o.write(f'    original calls {oc}\n    port calls     {cc}\n')
