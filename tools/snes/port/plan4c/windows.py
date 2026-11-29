# PLAN 4c, OBSEL name select per frame: measurement script (reads build/snes/port/stage00-sprtime.pkl from sprlayout.py measure)
# a part's frames in windows: each window two of the three lower tables, one kept from the window before (unchanged),
# one filled during the window before; every frame's cells inside one of the two
import sys,pickle,collections; sys.path.insert(0,'tools/snes/port'); import sprlayout as S
tl=pickle.load(open('build/snes/port/stage00-sprtime.pkl','rb'))
size=lambda us: sum(4 if u>=0x1000 else 1 for u in us)
def windows(fsets, cap, start_tables):
    """fsets: [frame set] in order. Returns [(start index, kept content, new content)] or the index that failed."""
    out=[]; i=0; tabs=start_tables  # the two tables' contents of the window before
    while i < len(fsets):
        best=None
        for keep in (0,1):
            K=tabs[keep]; new=set(); j=i
            while j < len(fsets):
                s=fsets[j]
                if s <= K or s <= new: j+=1; continue
                if size(new|s) <= cap: new|=s; j+=1; continue
                break
            if best is None or j>best[0]: best=(j,keep,new)
        j,keep,new=best
        if j==i: return out, i
        out.append((i,tabs[keep],new)); tabs=[tabs[keep],new]; i=j
    return out, None
for cut in (120,128):
    S.CUTS=[cut]; nd,drift=S.needs(tl); parts=S.parts_of_time(tl); st=S.streamed(tl,set(parts))
    for i,g0 in enumerate(parts[:-1]):
        g1=parts[i+1]
        fr=[g for g in range(g0,g1) if g in nd]
        top=set().union(*(nd[g][0] for g in fr)); bot=set().union(*(nd[g][1] for g in fr))
        fixb={u for u in bot if (u&0xFFF) in st or u in drift}; shared=(top&bot)|fixb
        fsets=[nd[g][1]-shared for g in fr]
        cap=64-size(shared)
        w,bad=windows(fsets,cap,[set(),set()])
        lens=[ (w[k+1][0] if k+1<len(w) else len(fsets))-w[k][0] for k in range(len(w))]
        print(cut,g0,'cap',cap,'windows',len(w),'failed at frame',None if bad is None else fr[bad],'shortest windows',sorted(lens)[:6],'new table cells max',max(size(x[2]) for x in w) if w else 0)

def rows_for(old_at, new_units):
    """new content into a table: kept units keep their cell; new ones into free cells, rows already changed first.
    Returns (placement, changed rows)."""
    at = {u: p for u, p in old_at.items() if u in new_units}
    used = {c for u, p in at.items() for c in S.cover(p, u >= 0x1000)}
    changed = set()
    for u in sorted(new_units - set(at), key=lambda u: (u < 0x1000, u)):
        q = u >= 0x1000
        cand = [p for p in S.positions({(x, y) for x in range(8) for y in range(8)} - used, q)]
        if not cand: return None, None
        p = min(cand, key=lambda p: (not any(c[1] in changed for c in S.cover(p, q)), p[1], p[0]))
        at[u] = p; used |= set(S.cover(p, q)); changed |= {c[1] for c in S.cover(p, q)}
    return at, changed
print('rows to write per vertical blank (a window\'s new table over the window before):')
for cut in (120, 128):
    S.CUTS=[cut]; nd,drift=S.needs(tl); parts=S.parts_of_time(tl); st=S.streamed(tl,set(parts))
    per=[]; late_rows=0; tables={0:{},1:{},2:{}}; total=0; vers=0
    for i,g0 in enumerate(parts[:-1]):
        g1=parts[i+1]
        fr=[g for g in range(g0,g1) if g in nd]
        top=set().union(*(nd[g][0] for g in fr)); bot=set().union(*(nd[g][1] for g in fr))
        fixb={u for u in bot if (u&0xFFF) in st or u in drift}; shared=(top&bot)|fixb
        fsets=[nd[g][1]-shared for g in fr]
        w,bad=windows(fsets,64-size(shared),[set(),set()])
        # the part's graphics differ: every table refilled at the part start (its first window's two tables)
        for k,(a,kept,new) in enumerate(w):
            L_prev = (w[k][0]-w[k-1][0]) if k else 1
            at,ch = rows_for({}, new) if k==0 else rows_for(tables_prev_old, new)
            n=len(ch); total+=n; vers+=1
            # spread over the window before's vertical blanks
            for v in range(L_prev):
                m=min(4,n); per.append(m); n-=m
            late_rows+=n
            tables_prev_old = at
    s=sorted(per)
    print(cut,'rows a vblank median',s[len(s)//2],'p99',s[int(len(s)*.99)],'max',s[-1],'late rows (over 4 a vblank)',late_rows,'row writes',total,'window versions',vers)
