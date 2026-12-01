# reduce.py [DIR]: the runs under DIR (default build/snes/measure), each a folder with frames.csv, summarised:
# the frames in which the game played, priced for the SNES, and what their pictures ask of it.
import csv,glob,os,sys
D=sys.argv[1] if len(sys.argv)>1 else os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','..','build','snes','measure')
F=357368.0; P=358995.0
def q(v,p): v=sorted(v); return v[min(len(v)-1,int(len(v)*p))] if v else 0
def bits(h): return bin(int(h,16)).count('1')
print('CPU, % of one SNES frame.  logic = all - sprite builder - BIOS - sound driver - video I/O loops')
print('%-11s %5s | PCE med p99 | vio med p99 | logic med  p90  p99 p99.9 | >60 >75 >90 %%frames | upload words/frame med p99 max | >2500w %%'%('run','n'))
tot=[];up=[];keep={}
for d in sorted(glob.glob(os.path.join(D,'*','frames.csv'))):
    n=os.path.basename(os.path.dirname(d))
    rows=list(csv.DictReader(open(d)))
    start={'stage_00':10186,'attract':0}.get(n,27000 if n[:5] in('stage','scene') else 20000)
    play=[r for r in rows if int(r['frame'])>start and int(r['nvis'])>0 and int(r['c_card'])<20000 and int(r['busy'])<int(r['total'])-10]
    keep[n]=play
    if not play: continue
    b=[100*int(r['busy'])/P for r in play]
    v=[100*float(r['s_vio'])/F for r in play]
    l=[100*(float(r['s_all'])-float(r['s_spr'])-float(r['s_card'])-float(r['s_snd'])-float(r['s_vio']))/F for r in play]
    w=[max(0,int(r['bat_w'])+int(r['pat_w'])-256*int(r['satb'])) for r in play]
    if n!='attract': tot+=l; up+=w
    N=len(l)
    print('%-11s %5d | %4.0f %4.0f | %4.0f %4.0f | %5.1f %5.1f %5.1f %5.1f | %4.1f %4.1f %4.1f | %5d %5d %5d | %4.1f'%(n,N,q(b,.5),q(b,.99),q(v,.5),q(v,.99),q(l,.5),q(l,.9),q(l,.99),q(l,.999),100*sum(x>60 for x in l)/N,100*sum(x>75 for x in l)/N,100*sum(x>90 for x in l)/N,q(w,.5),q(w,.99),max(w),100*sum(x>2500 for x in w)/N))
N=len(tot); print('ALL %d play frames: logic med %.1f p90 %.1f p99 %.1f p99.9 %.1f max %.1f ; >60: %.2f%% >75: %.2f%% >90: %.2f%% | upload med %d p99 %d p99.9 %d max %d'%(N,q(tot,.5),q(tot,.9),q(tot,.99),q(tot,.999),max(tot),100*sum(x>60 for x in tot)/N,100*sum(x>75 for x in tot)/N,100*sum(x>90 for x in tot)/N,q(up,.5),q(up,.99),q(up,.999),max(up)))
print()
print('Picture demands, max over play frames (p99 in brackets)')
print('%-11s | sprites | cells | OBJ16 | OBJmix | px/line | obj16/line | spr pal | bg pal vis | bg tiles vis/all | tile max idx | colours spr/bg/all | cell misses/frame p99 max'%'run')
G={}
for n,play in keep.items():
    if not play: continue
    def mx(k,f=int): 
        v=[f(r[k]) for r in play]; return max(v),q(v,.99)
    row=[mx('nvis'),mx('cells'),mx('obj16'),mx('objmix'),mx('maxpx'),mx('maxobj'),mx('spal',bits),mx('bgvis_pal',bits),mx('bgvis_tiles'),mx('bgall_tiles'),mx('tmax'),mx('scols'),mx('bcols'),mx('cols'),mx('miss128')]
    for i,x in enumerate(row): G[i]=max(G.get(i,(0,0)),x)
    print('%-11s | %d[%d] | %d[%d] | %d[%d] | %d[%d] | %d[%d] | %d[%d] | %d[%d] | %d[%d] | %d/%d | %d | %d/%d/%d | %d %d'%(n,*row[0],*row[1],*row[2],*row[3],*row[4],*row[5],*row[6],*row[7],row[8][0],row[9][0],row[10][0],row[11][0],row[12][0],row[13][0],row[14][1],row[14][0]))
print('MAX',[G[i][0] for i in sorted(G)])
