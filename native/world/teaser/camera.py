"""the pull back: the view for each picture, for RONDO_WORLD_CAMERA. camera.py OUT FIRST COUNT START"""
import numpy as np,sys
out,first,n,start=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
t=(np.arange(first,first+n)-start)/60
def ss(a,b): x=np.clip((t-a)/(b-a),0,1); return x*x*x*(x*(6*x-15)+10)
p=.34*ss(.35,2.1)+.10*ss(1.5,4.0)+.56*ss(2.9,5.6)
end=.0236; s=np.exp(np.log(end)*p)
k=(1/s-1)/(1/end-1)
x=22700-1500*np.clip((t-4)/6,0,1)
with open(out,'w') as f:
    for i in range(n): f.write(f'{first+i} {s[i]:.7f} {x[i]:.2f} 700 {k[i]:.7f}\n')
