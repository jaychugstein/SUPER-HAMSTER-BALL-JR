# the big pictures: Mr. Cheeks, who is the goal, the cat's face, the toy car. drawn as shapes, then turned into dots
import re
from PIL import Image,ImageDraw
K=10
def cv(w,h): im=Image.new('RGB',(w*K,h*K),(255,0,255)); return im,ImageDraw.Draw(im)
W=(255,255,255);B=(0,0,0)
def E(d,x,y,rx,ry,c,o=None,ow=1):
    if o is not None: d.ellipse([(x-rx-ow)*K,(y-ry-ow)*K,(x+rx+ow)*K,(y+ry+ow)*K],fill=o)
    d.ellipse([(x-rx)*K,(y-ry)*K,(x+rx)*K,(y+ry)*K],fill=c)
def bits(im,w,h):
    s=im.resize((w,h),Image.NEAREST) if 0 else im
    on=[];mk=[]
    for y in range(h):
        o=m=0
        for x in range(w):
            c={'w':0,'b':0,'t':0}
            for j in range(1,K,3):
                for i in range(1,K,3):
                    p=im.getpixel((x*K+i,y*K+j)); c['w' if p==W else 'b' if p==B else 't']+=1
            v=max(c,key=c.get)
            if v=='w': o|=1<<x
            if v!='t': m|=1<<x
        on.append(o);mk.append(m)
    return on,mk
def cheeks(f):      # 0 mouth open, 1 chewing left, 2 chewing right, 3 about to spit
    w,h=56,48; im,d=cv(w,h)
    for s in (-1,1): E(d,28+s*17,8,7,7,W,B); E(d,28+s*17,8.5,3.4,3.6,B)
    cw=0 if f==0 else 1.5
    E(d,28,25,23,20,W,B)
    E(d,14-cw,34,13,12.5,W,B); E(d,42+cw,34,13,12.5,W,B); E(d,28,27,21.5,19,W); d.rectangle([14*K,30*K,42*K,46*K],fill=W); E(d,14-cw,34,12.6,12.2,W); E(d,42+cw,34,12.6,12.2,W)
    d.rectangle([5*K,46*K,51*K,47*K],fill=B)
    for s in (-1,1):
        if f==3: d.line([(28+s*14)*K,15*K,(28+s*8)*K,18*K],fill=B,width=int(1.6*K)); d.line([(28+s*14)*K,21*K,(28+s*8)*K,18*K],fill=B,width=int(1.6*K))
        elif f==0: E(d,28+s*11,17,3.6,4.2,B); E(d,28+s*11+1.2,15.3,1.3,1.4,W)
        else: d.arc([(28+s*11-3.6)*K,(14.5)*K,(28+s*11+3.6)*K,21*K],180,360,fill=B,width=int(1.6*K))
    E(d,28,21.6,2.3,1.6,B)
    if f==0:
        d.pieslice([15.5*K,25*K,40.5*K,50*K],180,360,fill=B); d.rectangle([15.5*K,37*K,40.5*K,48*K],fill=B)
        d.rectangle([23.6*K,25*K,27.6*K,31*K],fill=W); d.rectangle([28.4*K,25*K,32.4*K,31*K],fill=W)
        E(d,28,47,8,4,W); d.line([28*K,44*K,28*K,48*K],fill=B,width=K)
    elif f==3: E(d,28,30,4,3.6,B)
    else:
        s=-1 if f==1 else 1; d.line([28*K,23*K,28*K,27*K],fill=B,width=K); d.arc([(20+s*2)*K,24*K,(28+s*2)*K,31*K],0,180,fill=B,width=int(1.4*K)); d.arc([(28+s*2)*K,24*K,(36+s*2)*K,31*K],0,180,fill=B,width=int(1.4*K))
        for t in (-1,1): d.arc([(28+t*15-5)*K,30*K,(28+t*15+5)*K,41*K],60 if t>0 else 20,160 if t>0 else 120,fill=B,width=K)
    return bits(im,w,h)
def cat():      # just two big eyes and a nose. he's a silhouette
    w,h=28,11; im,d=cv(w,h); d.rectangle([0,0,w*K,h*K],fill=B)
    for s in (-1,1): E(d,14+s*5.5,4.8,3,2.8,W); d.rectangle([(14+s*5.5-.9)*K,2.4*K,(14+s*5.5+.9)*K,7.4*K],fill=B)
    d.polygon([(12.4*K,8*K),(15.6*K,8*K),(14*K,9.8*K)],fill=W); return bits(im,w,h)
def toy():
    w,h=11,10; im,d=cv(w,h); d.rectangle([0,0,w*K,h*K],fill=W)
    for s in (-1,1): E(d,5.5+s*2.5,3.6,.9,1.3,B)
    d.arc([2.4*K,3*K,8.6*K,8.6*K],20,160,fill=B,width=int(1.1*K)); return bits(im,w,h)
def asc(v):
    r=v.strip('\n').split('\n'); w=len(r[0]); assert all(len(x)==w for x in r),[len(x) for x in r]
    return w,len(r),[sum(1<<i for i,c in enumerate(x) if c=='#') for x in r],[sum(1<<i for i,c in enumerate(x) if c!='.') for x in r]
CAR=asc('''
......_______.......
....__#######__.....
..._##_###_####_....
..._#__###___###_...
.___##########_#____
_##################_
_#_##############_#_
_##################_
_##___########___##_
.__###________###__.
..__#__......__#__..
...___........___...''')
SQ=asc('''
....................
....................
....................
....................
....................
....................
....................
...____.....___.....
.__#_##___.__##____.
_##_###_###_##_####_
_#_###########_##_#_
.__________________.''')
o='// big pictures: which dots are white, and which are there at all\n#pragma once\n#include "render.h"\n'
def put(n,w,h,on,mk):
    global o
    o+='static const uint64_t %s_ON[%d] = { %s };\nstatic const uint64_t %s_IN[%d] = { %s };\nstatic const pic_t %s = { %d, %d, %s_ON, %s_IN };\n'%(n,h,', '.join('0x%xull'%v for v in on),n,h,', '.join('0x%xull'%v for v in mk),n,w,h,n,n)
P=[]
for i in range(1): on,mk=cheeks(i); put('P_CHEEKS%d'%i,56,48,on,mk); P.append((56,48,on,mk))
put('P_CAR',*CAR); P.append(CAR); put('P_CARSQ',*SQ); P.append(SQ)
open('main/pics.h','w').write(o)
