from PIL import Image,ImageDraw
K=16;W=26;H=24
def cv(): im=Image.new('L',(W*K,H*K),0); return im,ImageDraw.Draw(im)
def E(d,x,y,rx,ry,c): d.ellipse([(x-rx)*K,(y-ry)*K,(x+rx)*K,(y+ry)*K],fill=c)
def L(d,p,c,t=1.05): d.line([(x*K,y*K) for x,y in p],fill=c,width=int(t*K))
def bits(im): im=im.resize((W,H),Image.BOX); return [[im.getpixel((x,y))>127 for x in range(W)] for y in range(H)]
def dots(g,on=(),off=()):
    for x,y in on: g[y][x]=True
    for x,y in off: g[y][x]=False
    return g
def front(f,holding=False):      # sitting up, facing you
    im,d=cv(); b=f*.0
    for s in (-1,1): E(d,13+s*7.6,4.2,3.4,3.4,255)
    E(d,13,16.5,9.2,6.6,255); E(d,13,9.6,9.6,7.4,255); E(d,13,11.6,11,5.4,255)
    for s in (-1,1): E(d,13+s*5,22.4 if (f==0)==(s<0) else 21.8,2.8,1.4,255)
    g=bits(im)
    m=lambda p:[(x,y) for x,y in p]+[(25-x,y) for x,y in p]
    off=m([(4,3),(5,3),(4,4),(5,4),(5,5)][:4])      # inside the ears
    off+=m([(7,8),(8,8),(7,9),(8,9),(7,10),(8,10)])      # eyes
    off+=[(12,11),(13,11)]+[(12,12),(13,12)]+m([(11,13),(10,12)])      # nose and mouth
    off+=m([(8,17),(9,18),(10,18),(11,17)])      # paws
    g=dots(g,off=off); g=dots(g,on=m([(8,8)])[:1]+[(18,8)])
    return g
def side(f):      # running, nose to the right: a round ball of a hamster
    im,d=cv()
    legs=[(6.5,21.2),(17.5,21.4)] if f==0 else [(9,21.6),(15,21.6)]
    for x,y in legs: E(d,x,y,2.6,1.5,255)
    E(d,1.6,15.4,1.2,1.1,255); E(d,10.6,13.2,9.4,8,255); E(d,18.4,12.6,6.6,6.4,255); E(d,14.6,4.6,3,3,255)
    g=bits(im)
    off=[(14,3),(14,4),(13,4),(15,4)]+[(19,9),(20,9),(19,10),(20,10),(19,11),(20,11)]+[(24,12),(24,13)][:1]+[(22,15),(21,16),(20,16)]      # ear, eye, nose, smile
    off+=[(15,18),(16,19),(17,19)]      # paw
    g=dots(g,off=off); return dots(g,on=[(20,9)])
def show(gs):
    s=Image.new('L',(len(gs)*330,420),40)
    for i,g in enumerate(gs):
        im=Image.new('L',(W+4,H+4),0)
        for y in range(H):
            for x in range(W):
                if g[y][x]: im.putpixel((x+2,y+2),255)
        s.paste(im.resize(((W+4)*10,(H+4)*10),0),(i*330+5,5)); s.paste(im.resize(((W+4)*4,(H+4)*4),0),(i*330+90,295))
    s.save('out/sheet.png')
if __name__=='__main__': show([front(0),front(1),side(0),side(1)])
def mir(p): return [(x,y) for x,y in p]+[(25-x,y) for x,y in p]
def ham(f):
    im,d=cv()
    for s in (-1,1): E(d,13+s*6.6,3.5,2.7,2.8,255)
    E(d,13,9.6,8.8,7.8,255); E(d,13,13.2,12.2,5.3,255); E(d,13,18,8.8,5,255)
    for s in (-1,1): E(d,13+s*5.2,22.6-(.9 if (f==0)==(s<0) else 0),2.9,1.3,255)
    off=mir([(6,3),(6,4),(5,3)])+mir([(x,y) for x in (7,8,9) for y in (8,9,10)])+[(12,11),(13,11)]+mir([(12,12),(11,13),(10,12)])+mir([(4,16),(5,17),(6,17)])+mir([(9,18),(10,19),(11,18)])
    return dots(dots(bits(im),off=off),on=[(9,8),(18,8)])
