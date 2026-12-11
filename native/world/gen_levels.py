"""the castle picture at full size and halved again and again, as raw RGB: gen_levels.py castle_full.png OUT_DIR"""
import sys,os,numpy as np,cv2
from PIL import Image
Image.MAX_IMAGE_PIXELS=None
a=np.asarray(Image.open(sys.argv[1]).convert('RGB')); d=sys.argv[2]; k=0
while True:
    a.tofile(f'{d}/level{k}.rgb'); print(k,a.shape)
    if k==6: break
    h,w=a.shape[:2]; h&=~1; w&=~1
    a=cv2.resize(a[:h,:w],(w//2,h//2),interpolation=cv2.INTER_AREA); k+=1
