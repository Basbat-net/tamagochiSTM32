import sys
from collections import deque
from PIL import Image
PAL=[0x0000,0x0000,0xFFFF,0xF800,0x07E0,0x001F,0xFFE0,0xFC42,0xFD13,0x07FF,0x6371,0xAD9F,0x4A4D,0x03E0,0xE733,0x8200,0x18C5,0x420C,0xBE5B,0x7CB5,0x532F,0x9D99,0x6391,0xB5DF,0x8CBB,0x3149,0xF797,0xD671,0xB58D,0xDBC6,0x4CC9,0x3C17,0x8AC6,0xCA07,0x5A71,0x4A6B,0xE34F,0x2968,0x9E9F,0x653A,0xD75F,0xD456,0xBAB1,0xFD51,0xFE08,0xFF5A,0xE447,0x5206,0xE5D3,0xEBC9,0xCAA7,0xFE13,0x31A7]
USAR=[int(x) for x in sys.argv[5].split(',')] if len(sys.argv)>5 else list(range(1,len(PAL)))
def rgb(c): return (((c>>11)&0x1F)*255//31, ((c>>5)&0x3F)*255//63, (c&0x1F)*255//31)
PR=[rgb(c) for c in PAL]
def nearest(r,g,b):
    best=1;bd=10**9
    for i in USAR:
        pr,pg,pb=PR[i]; d=(r-pr)**2+(g-pg)**2+(b-pb)**2
        if d<bd: bd=d;best=i
    return best
SOLO_ALFA=False   # si la imagen trae transparencia, el blanco NO es fondo
def bg(p): return p[3]<128 or (not SOLO_ALFA and p[0]>238 and p[1]>238 and p[2]>238)
im=Image.open(sys.argv[1]).convert('RGBA'); W,H=im.size; px=im.load()
SOLO_ALFA = px[0,0][3] < 128 and px[W-1,H-1][3] < 128
A=24; out=[]
for fila in range(3):
  for col in range(3):
    x0=col*W//3;x1=(col+1)*W//3;y0=fila*H//3;y1=(fila+1)*H//3;cw=x1-x0;ch=y1-y0
    cel=[px[x0+x,y0+y] for y in range(ch) for x in range(cw)]
    fondo=bytearray(cw*ch); q=deque()
    def m(x,y):
        i=y*cw+x
        if not fondo[i] and bg(cel[i]): fondo[i]=1;q.append(i)
    for x in range(cw): m(x,0);m(x,ch-1)
    for y in range(ch): m(0,y);m(cw-1,y)
    while q:
        i=q.popleft();cx=i%cw;cy=i//cw
        if cx>0:m(cx-1,cy)
        if cx+1<cw:m(cx+1,cy)
        if cy>0:m(cx,cy-1)
        if cy+1<ch:m(cx,cy+1)
    # [NUEVO] quedarse solo con el dibujo (quitar motas sueltas de otras celdas)
    comp=[0]*(cw*ch); tam={}; nc=0
    for st in range(cw*ch):
        if fondo[st] or comp[st]: continue
        nc+=1; comp[st]=nc; q2=deque([st]); n=0
        while q2:
            i=q2.popleft(); n+=1; cx=i%cw; cy=i//cw
            for ddx in (-1,0,1):
                for ddy in (-1,0,1):
                    nx=cx+ddx; ny=cy+ddy
                    if 0<=nx<cw and 0<=ny<ch:
                        j=ny*cw+nx
                        if not fondo[j] and not comp[j]: comp[j]=nc; q2.append(j)
        tam[nc]=n
    if tam:
        grande=max(tam.values())
        for i in range(cw*ch):
            if not fondo[i] and tam[comp[i]] < grande*0.15: fondo[i]=1
    xs=[i%cw for i in range(cw*ch) if not fondo[i]]; ys=[i//cw for i in range(cw*ch) if not fondo[i]]
    dst=[0]*(A*A)
    if xs:
      minX,maxX,minY,maxY=min(xs),max(xs),min(ys),max(ys)
      bw=maxX-minX+1;bh=maxY-minY+1;L=max(bw,bh)
      dW=max(1,bw*A//L);dH=max(1,bh*A//L);oX=(A-dW)//2;oY=A-dH
      for dy in range(dH):
        for dx in range(dW):
          sx=minX+((dx*2+1)*bw)//(dW*2); sy=minY+((dy*2+1)*bh)//(dH*2); si=sy*cw+sx
          if fondo[si]: continue
          p=cel[si]; dst[(oY+dy)*A+oX+dx]=nearest(p[0],p[1],p[2])
    out.append(dst)
names=["POS1_REPOSO","POS2_DEFAULT","POS3_MOV_IZQ_2","POS4_DORMIDA","POS5_MUY_ENFERMA","POS6_ENFERMA","POS7_ESPALDAS","POS8_FELIZ","POS9_MOV_IZQ_1"]
o=open(sys.argv[2],'w')
o.write('// GENERADO a partir de %s con el mismo\n'%sys.argv[6] if len(sys.argv)>6 else '// GENERADO con el mismo\n')
o.write('// algoritmo que CargadorPNG.cpp: cuadricula 3x3, quitar fondo, escalar a 24x24,\n// color mas cercano de la paleta. En la STM32 no hay disco, asi que va en flash.\n')
o.write('#include "CargadorSprites.h"\n\nconst uint8_t %s[HojaMascota::TOTAL_POSES][HojaMascota::ANCHO * HojaMascota::ALTO] = {\n'%sys.argv[4])
for n,d in zip(names,out):
    o.write('    // %s\n    {\n'%n)
    for y in range(A): o.write('        '+','.join('%2d'%v for v in d[y*A:(y+1)*A])+',\n')
    o.write('    },\n')
o.write('};\n'); o.close()
# preview
pv=Image.new('RGB',(A*9*4+8*4,A*4),(40,40,40))
for k,d in enumerate(out):
  for i,v in enumerate(d):
    if v: 
      c=PR[v]
      for a in range(4):
        for b in range(4): pv.putpixel((k*(A*4+4)+(i%A)*4+a,(i//A)*4+b),c)
pv.save(sys.argv[3])
