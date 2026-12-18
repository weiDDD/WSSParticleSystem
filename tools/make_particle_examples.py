"""Generate the optional v2 effect examples and analytic RGBA textures."""
from pathlib import Path
import json, math, struct, zlib
root = Path(__file__).resolve().parents[1] / 'Resources'
def texture(name, w, h, alpha):
    def chunk(k, b):
        return struct.pack('>I',len(b))+k+b+struct.pack('>I',zlib.crc32(k+b))
    pixels = bytearray()
    for y in range(h):
        pixels.append(0)
        for x in range(w):
            pixels.extend((255,255,255,round(max(0,min(1,alpha(x,y)))*255)))
    data = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))
    (root/'texture'/name).write_bytes(data+chunk(b'IDAT',zlib.compress(pixels,9))+chunk(b'IEND',b''))
def glow(x,y):
    d=math.hypot(x-31.5,y-31.5)/32
    return .75*math.exp(-d*d*35)+.25*max(0,1-d)**2
def ring(x,y):
    frame=x//64+4*(y//64)
    d=math.hypot(x%64-31.5,y%64-31.5)
    return math.exp(-((d-5-frame*3.2)/2)**2)*(1-frame/10)+.25*glow(x%64,y%64)
def star(x,y):
    a=math.atan2(y-128,x-128)
    return abs(math.hypot(x-128,y-128)-80-24*math.cos(5*a))<5
texture('fx95_glow.png',64,64,glow)
texture('fx95_rings.png',256,128,ring)
texture('fx95_mask.png',256,256,star)
def const(n):
    return dict(pType='oneConstant', constValue=n)
def pair(a,b):
    return dict(pType='randBetweenTwoConst',randConst1=a,randConst2=b)
def curve(*keys):
    return dict(pType='curve',curvePoints=[dict(x=t,y=v,z=0) for t,v in keys])
def rgb(v):
    return dict(zip('rgb',bytes.fromhex(v)))
def gradient(a,b):
    return dict(pType='curve',curveColors=[dict(x=x,colorY=rgb(c),colorRand=dict(x=0,y=0,z=0))
                for x,c in [(0,a),(100,b)]])
def example(name,fx,a,b,**args):
    obj=dict(id=1,tagName=name,parType='render',emitterFileName='',localZorder=0,
        texName='texture/fx95_glow.png',maxParticleNum=2000,positionType='relative',
        renderMode='triangles',sourceBlend=770,destBlend=1,angleType='global',
        emissionRate=340,duration=4,isLoop=True,preFireDuration=0,delayTime=0,
        fireArea=dict(fAreaType='circle',inCircleRadius=0,outCircleRadius=8),
        life=pair(1.4,2),startMoveSpeed=pair(24,66),startMoveAngle=pair(0,360),
        startSize=const(18),startAlpha=const(255),startColor=dict(pType='oneConstant',constColor=rgb(a)),
        colorOfLife=gradient(a,b),alphaOfLife=curve((0,30),(15,255),(70,175),(100,0)),
        sizeOfLife=curve((0,6),(20,18),(100,3)),effects=fx)
    obj.update(args)
    path=root/'json'/('z95_'+name+'.par')
    path.write_text(json.dumps(dict(version=2,emitters=[obj]),separators=(',',':'))+'\n',encoding='utf8')
outer=dict(fAreaType='circle',inCircleRadius=92,outCircleRadius=116)
example('noise',dict(noise=240,frequency=1.7),'ffe67e','ff3057',
        startMoveAngle=pair(65,115),startMoveSpeed=pair(55,112),startGravityY=const(30))
example('attractor',dict(attraction=235),'8feaff','9f64ff',fireArea=outer,
        startMoveSpeed=pair(0,12),life=pair(.9,1.15))
example('vortex',dict(attraction=210,vortex=74),'47edff','9d61ff',fireArea=outer,
        startMoveSpeed=pair(0,18),life=pair(1.1,1.45))
example('bounce',dict(bounce=.78,floorY=-75,events=1),'fff2af','ffa034',
        startGravityY=const(-490),startMoveSpeed=pair(110,300),startMoveAngle=pair(60,120),
        emissionRate=120,life=pair(2,3))
example('sheet',dict(columns=4,rows=2,fps=12),'68fff3','235aff',
        texName='texture/fx95_rings.png',emissionRate=26,life=const(.665),startMoveSpeed=const(10),
        sizeOfLife=curve((0,68),(100,100)),fireArea=dict(fAreaType='circle',inCircleRadius=0,outCircleRadius=90))
points=[(-105,-40),(-53,68),(0,-40),(53,68),(105,-40)]
example('path',dict(pathSeconds=2.3),'fffcaa','ff573a',startMoveSpeed=pair(0,15),
        life=const(1.3),fireArea=dict(fAreaType='lines',linePoints=[dict(x=x,y=y) for x,y in points]))
example('mask',dict(mask='texture/fx95_mask.png',cutoff=100),'8fffe8','1d76ff',
        startMoveSpeed=pair(0,8),emissionRate=690)
example('lut',dict(gpuCurve=1),'9afcff','3d16dd',maxParticleNum=8000,
        emissionRate=3200,life=const(2),sizeOfLife=curve((0,2),(60,6),(100,2)))
