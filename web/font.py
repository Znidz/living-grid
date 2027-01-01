# Makes web/osd.woff2, the lettering of the web page: the app's own font (src/font_data.h, from Terminus Font, SIL Open Font License, see pack/OFL.txt),
# every dot widened by half, as a video recorder's text was. Needs: pip install fonttools brotli. Run it again only if the font changes.
import re
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
s=re.sub(r'/\*.*?\*/','',open('../src/font_data.h').read(),flags=re.S); rows=[int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]{2})',s[s.index('rx_font16[95]'):])][:95*16]
U=100; g={}; names=['.notdef']; cm={}
def draw(b):
    p=TTGlyphPen(None)
    for y,r in enumerate(b):
        x=0
        while x<8:
            if r&128>>x:
                e=x
                while e<8 and r&128>>e: e+=1
                x0,x1,y0,y1=x*U,int((e+.5)*U),(12-y-1)*U,(12-y)*U; p.moveTo((x0,y0)); p.lineTo((x0,y1)); p.lineTo((x1,y1)); p.lineTo((x1,y0)); p.closePath(); x=e
            else: x+=1
    return p.glyph()
g['.notdef']=draw([0]*16)
for i in range(95): n='c%d'%(i+32); names.append(n); cm[i+32]=n; g[n]=draw(rows[i*16:i*16+16])
for u,b in((0x25B6,[0,0,0,128,192,224,240,248,240,224,192,128]),(0x2019,[0,24,24,48])): n='u%x'%u; names.append(n); cm[u]=n; g[n]=draw(b+[0]*(16-len(b)))
f=FontBuilder(1600,isTTF=True); f.setupGlyphOrder(names); f.setupCharacterMap(cm); f.setupGlyf(g); f.setupHorizontalMetrics({n:(800,getattr(f.font["glyf"][n],"xMin",0) or 0) for n in names}); f.setupHorizontalHeader(ascent=1200,descent=-400)
f.setupNameTable({'familyName':'Grid OSD','styleName':'Regular','licenseDescription':'SIL Open Font License 1.1. Made from Terminus Font.'}); f.setupOS2(sTypoAscender=1200,sTypoDescender=-400,usWinAscent=1200,usWinDescent=400); f.setupPost(); f.font.flavor='woff2'; f.save('osd.woff2')
