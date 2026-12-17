# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import ctypes as ct
import sys, os
import numpy as np
import cv2 as cv
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
cv.setNumThreads(1)
root=Path(__file__).resolve().parent
out=Path(sys.argv[1]).resolve()
os.chdir(root)
render=ct.CDLL(str(out/'render.dylib')).render
render.argtypes=[ct.POINTER(ct.c_void_p),ct.c_void_p,ct.c_int,ct.c_float,ct.c_float]
render.restype=None
art=[cv.imread(f'{i}.png') for i in range(6)]+[cv.imread('../twiddle/waveshare.png')]
art[4]=cv.imread("boiler.png")
assert all(im.shape==(1254,1254,3) for im in art)
def ease(x):
    x=min(1,max(0,x))
    return x*x*(3-2*x)
def pose(t):
    if t<3:return 0
    if t<21:return (t-3)/3.6
    if t<26:return 5+(t-21)/5
    if t<33:return 5-(t-26)*5/7
    return 0
def draw(t,size,journey=None):
    if journey is None:journey=pose(t)
    frame=np.empty((size,size,3),np.uint8)
    maps=art.copy()
    maps[6]=art[0]  # Exposed die reference for occlusion by the lid and gripper.
    if t<3 or t>33:maps[0]=robot(min(t,(35-t)*1.5))
    elif journey<1:maps[0]=rest
    pointers=(ct.c_void_p*7)(*[a.ctypes.data for a in maps])
    render(pointers,frame.ctypes.data,size,t,journey)
    return frame
def mask(poly):
    m=np.zeros((1254,1254),np.uint8)
    cv.fillPoly(m,[np.array(poly,np.int32)],255,lineType=cv.LINE_AA)
    return m
def patch(dst,src,m):
    cv.copyTo(src,m,dst)
chip=mask([(231,619),(399,498),(524,623),(389,753),(363,751)])
lid=mask([(199,620),(213,506),(402,366),(398,500)])
bot=mask([(444,563),(486,539),(512,545),(529,520),(485,523),(470,485),(490,451),(490,422),(529,398),(572,391),(624,399),(643,369),(662,372),(658,411),(683,427),(691,470),(679,514),(662,535),(700,615),(672,618),(626,553),(589,630),(557,633),(561,604),(589,546),(532,601),(514,637),(484,613),(507,581),(469,591)])
board=art[6]
# Hinged cover in local panel coordinates. The gripper stays on its leading corner.
def robot(t):
    if t<=0:return board
    frame=board.copy()
    phase=ease((t-1.65)/1.1)
    walk=ease((t-.32)/1.18)
    rise=ease(t/.48)
    if phase>0:
        patch(frame,art[0],chip)
        angle=phase*2.25
        a=np.float32([255,620]); b=np.float32([382,500])
        side=np.float32([124,125])*np.cos(angle)+np.float32([118,-70])*np.sin(angle)
        corners=np.float32([a,b,b+side,a+side])
        grip=corners[2]
        closed=np.float32([[260,624],[383,504],[505,624],[383,750]])
        opened=np.float32([[199,620],[398,500],[402,366],[213,506]])
        inner=angle>np.pi/2
        matrix=cv.getPerspectiveTransform(opened if inner else closed,corners)
        cv.copyTo(cv.warpPerspective(art[0] if inner else board,matrix,(1254,1254)),mask(corners),frame)
    else:grip=np.float32([505,624])
    x=493+82*np.sin(walk*np.pi)+77*walk
    y=1036-537*walk+6*np.sin(walk*32)
    scale=rise*(.28+.72*ease(walk*2))
    if not scale:return frame
    def point(u,v):return (int(x+(u-570)*scale),int(y+(v-499)*scale))
    def link(a,b):
        for color,w in [((5,9,17),22),((22,76,150),15),((70,172,237),6)]:
            cv.line(frame,a,b,color,max(1,int(w*scale)),cv.LINE_AA)
        for color,w in [((10,19,22),14),((43,129,219),11),((14,36,54),7),((140,179,194),4)]:
            cv.circle(frame,b,max(1,int(w*scale)),color,-1,cv.LINE_AA)
    end=np.float32(point(452,464))
    end=tuple(map(int,end+(grip-end)*ease((t-1.22)/.61)))
    elbow=(int(x-123*scale),int((y+end[1])*.5-50*scale))
    link(point(521,460),elbow)
    link(elbow,end)
    for side in [-1,1]:
        for k in range(2):
            lift=11*np.sin(walk*39+k*np.pi)*side
            knee=point(570+side*97,491+60*k)
            link(point(570+side*55,487+52*k),knee)
            link(knee,point(570+side*133,530+79*k+lift))
    affine=np.float32([[scale,0,x-570*scale],[0,scale,y-499*scale]])
    patch(frame,cv.warpAffine(art[0],affine,(1254,1254)),cv.warpAffine(bot,affine,(1254,1254)))
    return frame

# Store one palette and just the visible pixels in 200 SD sectors.
y,x=np.indices((360,360))
visible=(2*x-359)**2+(2*y-359)**2<360**2
record=200*512
assert visible.sum()+512<=record
rest=robot(3)
if sys.argv[2]=='check':
    # At fixed mechanical time both sides of each camera handoff must agree.
    for boundary in range(1,6):
        for t in [3+boundary*3.6,26+(5-boundary)*1.4]:
            a=draw(t,540,boundary-.00001)
            b=draw(t,540,boundary+.00001)
            assert cv.absdiff(a,b).mean()<2, (boundary,t)
elif sys.argv[2]=='proof':
    times=[float(i) for i in sys.argv[3:]]
    with ThreadPoolExecutor(8) as pool:
        frames=list(pool.map(lambda t:draw(t,240),times))
    cv.imwrite(str(out/'sheet.jpg'),np.vstack([np.hstack(frames[i:i+5]) for i in range(0,len(times),5)]))
elif sys.argv[2] in ('master','draft'):
    # Bound the queue so a slow encoder cannot accumulate a film in RAM.
    import subprocess
    draft=sys.argv[2]=='draft'
    size=540 if draft else 1080
    rate=24 if draft else 48
    def render_frame(n):
        # Spatial supersampling on the machined edges and microscopic wires.
        t=n/rate
        raw=draw(t,size if draft else (size*2 if pose(t)>=2 else 1440))
        return cv.resize(raw,(size,size),interpolation=cv.INTER_AREA)
    process=subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pix_fmt','bgr24','-s',f'{size}x{size}','-r',str(rate),'-i','-','-c:v','libx264','-threads','5','-preset','veryfast','-crf','15','-pix_fmt','yuv420p','-movflags','+faststart',str(out/('draft.mp4' if draft else 'inside.mp4'))],stdin=subprocess.PIPE)
    with ThreadPoolExecutor(6) as pool:
        for base in range(0,35*rate,24):
            for frame in pool.map(render_frame,range(base,base+24)):
                process.stdin.write(frame)
    process.stdin.close()
    assert process.wait()==0
elif sys.argv[2]=='sample':
    import struct
    from PIL import Image
    video=cv.VideoCapture(str(out/'inside.mp4'))
    def sample(frame):
        rgb=cv.resize(frame,(360,360),interpolation=cv.INTER_AREA)[:,:,::-1]
        indexed=Image.fromarray(rgb & np.uint8([248,252,248])).quantize(256)
        colours=np.array(indexed.getpalette(),dtype='<u2').reshape(-1,3)
        r,g,b=colours.T
        palette=((r>>3)<<11)|((g>>2)<<5)|(b>>3)
        return palette.tobytes().ljust(512,b'\0')+np.asarray(indexed)[visible].tobytes()
    def frames():
        for n in range(12):
            ok,frame=video.read()
            assert ok and video.grab()
            yield frame
    with open(out/'emit.bin','wb') as f, ThreadPoolExecutor(6) as pool:
        f.write(struct.pack('<4sII',b'EMP1',24,840).ljust(512,b'\0'))
        for _ in range(70):
            for data in pool.map(sample,frames()):
                assert len(data)==512+visible.sum()
                f.write(data.ljust(record,b'\0'))
elif sys.argv[2]=='preview':
    import struct,subprocess
    page=cv.imread(str(out/'screens/own-8.bmp'))
    assert page.shape==(360,360,3)
    encoder=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','bgr24','-s','360x360','-r','24','-i','-','-c:v','libx264','-crf','15','-pix_fmt','yuv420p','-movflags','+faststart',str(out/'Knob.mp4')],stdin=subprocess.PIPE)
    y,x=np.indices((360,360))
    def pivot(board,n):
        angle=ease(n/24)*1.4
        c,s=np.cos(angle),np.sin(angle)
        u=np.rint(400+(x-400)*c+(y+40)*s).astype(int)
        v=np.rint(-40-(x-400)*s+(y+40)*c).astype(int)
        disc=(u-180)**2+(v-180)**2
        im=board.copy()
        im[disc<186**2]=[82,74,67]
        im[disc<183**2]=[179,174,166]
        inside=disc<180**2
        im[inside]=page[v[inside],u[inside]]
        im[(x-180)**2+(y-180)**2>=180**2]=0
        encoder.stdin.write(im)
    with open(out/'emit.bin','rb') as f:
        assert struct.unpack_from('<4sII',f.read(512))==(b'EMP1',24,840)
        board=np.zeros((360,360,3),np.uint8)
        for n in range(840):
            data=f.read(record)
            assert len(data)==record
            palette=np.frombuffer(data,'<u2',256)
            pixels=palette[np.frombuffer(data,np.uint8,visible.sum(),512)]
            board[visible]=np.stack([(pixels<<3)&248,(pixels>>3)&252,pixels>>8],axis=1)
            if not n:
                for step in range(24):pivot(board,step)
            encoder.stdin.write(board)
        assert not f.read()
        for step in reversed(range(24)):pivot(board,step)
    encoder.stdin.close()
    assert encoder.wait()==0
