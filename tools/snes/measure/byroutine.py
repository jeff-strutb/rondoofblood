# byroutine.py OUTDIR: cycles from top.csv folded onto routines by the asm's "@run BANK:ADDR" headers.
import os,sys,re,glob,csv,collections,bisect
R=os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','..'))
starts=collections.defaultdict(list)
for f in glob.glob(R+'/asm/rondo/**/*.s',recursive=True):
    name=None
    for line in open(f,errors='replace'):
        m=re.match(r'; @routine \S+ (\S+)',line)
        if m: name=m.group(1); continue
        m=re.match(r'; @run ([0-9A-F]{2}):([0-9A-F]{4})',line)
        if m and name: starts[m.group(1)].append((int(m.group(2),16)&0x1FFF,name,f.split('/')[-1])); name=None
for b in starts: starts[b]=sorted(set(starts[b]))
tot=collections.Counter(); allc=0; idle=0
for r in csv.DictReader(open(sys.argv[1]+'/top.csv')):
    c=int(r['cycles']); allc+=c; b=r['bank']; o=int(r['offset'],16)
    if b=='69' and 0x174<=o<=0x176: idle+=c; continue
    if b=='00' or int(b,16)<0x40: tot[('SystemCard','bank '+b)]+=c; continue
    L=starts.get(b)
    if not L: tot[('?','bank '+b)]+=c; continue
    i=bisect.bisect_right([x[0] for x in L],o)-1
    tot[(L[i][1],L[i][2]) if i>=0 else ('?','bank '+b)]+=c
busy=allc-idle
print('busy share of time %.3f'%(busy/allc))
for (n,f),c in tot.most_common(int(sys.argv[2]) if len(sys.argv)>2 else 30):
    print('%5.1f%% of busy  %-34s %s'%(100*c/busy,n,f))
