# PLAN 4c, OBSEL name select per frame: measurement script (reads build/snes/port/stage00-sprtime.pkl from sprlayout.py measure)
import sys,pickle,collections,random; sys.path.insert(0,'tools/snes/port'); import sprlayout as S
tl=pickle.load(open('build/snes/port/stage00-sprtime.pkl','rb'))
size=lambda us: sum(4 if u>=0x1000 else 1 for u in us)
def cover(maxi, T, cap, tries=3000, seed=1):
    rnd=random.Random(seed); best=None
    for t in range(tries):
        order=list(maxi); rnd.shuffle(order); order.sort(key=lambda s:-size(s)) if t==0 else None
        tabs=[set() for _ in range(T)]; ok=True
        for s in order:
            opts=[(size(tabs[j]|s)-size(tabs[j]),rnd.random(),j) for j in range(T) if size(tabs[j]|s)<=cap]
            if not opts: ok=False; break
            _,_,j=min(opts); tabs[j]|=s
        if ok:
            sc=sum(size(x) for x in tabs)
            if best is None or sc<best[0]: best=(sc,[set(x) for x in tabs])
    return best
for cut in (120,128,136):
    S.CUTS=[cut]; nd,drift=S.needs(tl); parts=S.parts_of_time(tl); st=S.streamed(tl,set(parts))
    for i,g0 in enumerate(parts):
        g1=parts[i+1] if i+1<len(parts) else S.ALIVE_END
        fr=[g for g in range(g0,g1) if g in nd]
        top=set().union(*(nd[g][0] for g in fr)); bot=set().union(*(nd[g][1] for g in fr))
        fixb={u for u in bot if (u&0xFFF) in st or u in drift}; shared=(top&bot)|fixb
        sets=collections.Counter(frozenset(nd[g][1]-shared) for g in fr)
        maxi=[s for s in sets if not any(s<t for t in sets)]
        cap=64-size(shared)
        res={T:cover(maxi,T,cap) for T in (3,4)}
        print(cut,g0,'top',size(top),'shared',size(shared),'cap',cap,'maximal sets',len(maxi),'union',size(set().union(*maxi)) if maxi else 0,
              {T:(None if r is None else ([size(x) for x in r[1]], 'dup', r[0]-size(set().union(*r[1])))) for T,r in res.items()})
