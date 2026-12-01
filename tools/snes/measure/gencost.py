# gencost.py [OUT]: snescost.h, the cost of each HuC6280 opcode's direct 65816 equivalent (8-bit A and index, native mode),
# as counts of cycles by kind: f fetch from ROM, p pointer/stack/zero-page RAM, d the operand's data access (its
# speed is decided at run time from the address), i internal. b10 = tenths of an extra internal cycle (branches).
import os,sys
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','rondo'))
import huc
RMW={'asl','lsr','rol','ror','inc','dec','tsb','trb'}
STORE={'sta','stx','sty','stz'}
# kind: 0 no data, 1 absolute operand (hi byte at pc+2), 2 zero page (RAM), 3 through a zero-page pointer (operand at pc+1),
# 4 block move, 5 hardware port, 6 tst absolute (hi byte at pc+3)
def cost(name,mode):
    f=p=d=i=b=0;k=0
    if name in('cla','clx','cly'): return (2,0,0,0,0,0)
    if name in('sxy','sax','say'): return (5,2,0,1,0,0)
    if name in('st0','st1','st2'): return (5,0,1,0,0,5)
    if name in('tam','tma'): return (2,1,0,0,0,0)
    if name in('csl','csh','set'): return (1,0,0,1,0,0)
    if name.startswith(('rmb','smb')): return (4,0,2,1,0,2)
    if name.startswith(('bbr','bbs')): return (6,0,1,0,6,2)
    if name=='tst':
        if mode in('tzp','tzx'): return (4+2,2,1,3+(mode=='tzx'),0,2)
        return (5+2,2,1,3+(mode=='tax'),0,6)
    if mode=='blk': return (7,0,0,10,0,4)
    if name in('jsr','bsr'): return (3,2,0,1,0,0)
    if name=='rts': return (1,2,0,3,0,0)
    if name=='rti': return (1,4,0,2,0,0)
    if name=='jmp':
        if mode=='abs': return (3,0,0,0,0,0)
        if mode=='ind': return (3,0,2,0,0,1)
        if mode=='iax': return (5,0,0,1,0,0)
    if name in('pha','phx','phy','php'): return (1,1,0,1,0,0)
    if name in('pla','plx','ply','plp'): return (1,1,0,2,0,0)
    if name=='brk': return (2,4,0,2,0,0)
    if mode in('imp','acc'): return (1,0,0,1,0,0)
    if mode=='imm': return (2,0,0,0,0,0)
    if mode=='rel': return (2,0,0,0,6,0)
    rmw=name in RMW; st=name in STORE
    if mode=='zp': return (2,0,2 if rmw else 1,1 if rmw else 0,0,2)
    if mode in('zpx','zpy'): return (2,0,2 if rmw else 1,2 if rmw else 1,0,2)
    if mode=='abs': return (3,0,2 if rmw else 1,1 if rmw else 0,0,1)
    if mode in('abx','aby'): return (3,0,2 if rmw else 1,2 if rmw else (1 if st else 0),0,1)
    if mode=='izp': return (2,2,1,0,0,3)
    if mode=='izy': return (2,2,1,1 if st else 0,0,3)
    if mode=='izx': return (2,2,1,1,0,3)
    raise SystemExit('no cost for %s %s'%(name,mode))
out=['static const struct { unsigned char f, p, d, i, b10, kind, len; } SNES_COST[256] = {']
for c in range(256):
    if c in huc.OPS:
        n,m=huc.OPS[c]; f,p,d,i,b,k=cost(n,m); out.append('    {%d,%d,%d,%d,%d,%d,%d}, /* %02X %s %s */'%(f,p,d,i,b,k,1+huc.MODES[m],c,n,m))
    else: out.append('    {1,0,0,1,0,0,1}, /* %02X undefined */'%c)
out.append('};')
open(sys.argv[1] if len(sys.argv)>1 else 'snescost.h','w').write('\n'.join(out)+'\n')
