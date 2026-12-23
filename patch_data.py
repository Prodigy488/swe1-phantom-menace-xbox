# Xbox text change in the staged game data (run once; safe to run again): the title screen's QUIT becomes DASHBOARD.
import struct
p='disc/GAMEDATA/localize.lab'; d=bytearray(open(p,'rb').read())
n=struct.unpack_from('<I',d,8)[0]; base=16+n*16
for i in range(n):
    e=16+i*16; no,off,sz=struct.unpack_from('<III',d,e)
    if d[base+no:d.find(b'\0',base+no)]==b'xswinfo.txt':
        body=bytes(d[off:off+sz]); old=b'STRING  3 "QUIT"'
        if old in body:
            body=body.replace(old,b'STRING  3 "DASHBOARD"',1)
            struct.pack_into('<II',d,e+4,len(d),len(body)); d+=body
            open(p,'wb').write(d); print('patched')
        else: print('already patched')

# "XBOX EDITION" under the logo, painted into the title background (needs Pillow). Always drawn onto the untouched copy.
import io, os
from PIL import Image, ImageDraw, ImageFont
p='disc/GAMEDATA/big.lab'; d=bytearray(open(p,'rb').read())
n=struct.unpack_from('<I',d,8)[0]; base=16+n*16
for i in range(n):
    no,off,sz=struct.unpack_from('<III',d,16+i*16)
    if d[base+no:d.find(b'\0',base+no)]!=b'splash3.BMP': continue
    keep='analysis/splash3.orig.bmp'
    os.makedirs('analysis', exist_ok=True)
    if not os.path.exists(keep): open(keep,'wb').write(bytes(d[off:off+sz]))
    im=Image.open(keep).convert('RGB')
    S=4; font=ImageFont.truetype('C:/Windows/Fonts/timesbd.ttf', 23*S)
    text='XBOX EDITION'; gap=2*S
    wide=sum(int(font.getlength(c))+gap for c in text)-gap
    layer=Image.new('RGBA',(wide+16*S,34*S),(0,0,0,0)); dr=ImageDraw.Draw(layer); x=8*S
    for c in text:
        dr.text((x,3*S),c,font=font,fill=(124,205,40,255),stroke_width=int(1.4*S),stroke_fill=(0,0,0,255)); x+=int(font.getlength(c))+gap
    w,h=int(layer.width*0.86/S),layer.height//S
    layer=layer.resize((w,h),Image.LANCZOS)
    im.paste(layer,(188-w//2,122),layer)
    out=io.BytesIO(); im.save(out,'BMP'); b=out.getvalue()
    if len(b)>sz: b=b[:sz]
    d[off:off+len(b)]=b; open(p,'wb').write(d); print('title painted',sz,len(out.getvalue()))

# The pause menu's Quit goes back to the title screen, so it gets its own label (string 59 is unused by the game).
p='disc/GAMEDATA/localize.lab'; d=bytearray(open(p,'rb').read())
n=struct.unpack_from('<I',d,8)[0]; base=16+n*16
for i in range(n):
    e=16+i*16; no,off,sz=struct.unpack_from('<III',d,e)
    if d[base+no:d.find(b'\0',base+no)]==b'xswinfo.txt':
        body=bytes(d[off:off+sz]); old=b'STRING 59 ""'
        if old in body:
            body=body.replace(old,b'STRING 59 "MAIN MENU"',1)
            struct.pack_into('<II',d,e+4,len(d),len(body)); d+=body
            open(p,'wb').write(d); print('main menu label added')
