# Tela de baixo (320x240, comandos em portugues e ingles) e icone do 3DS, sem assinatura. baixo3ds.py <dados> <pasta do icone>
import sys, os, numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
H = os.path.dirname(os.path.abspath(__file__))+'/../../mugiwara_no_shanks/html/menu/'; T = Image.open(H+'titlescreen_i4.jpg').convert('RGB'); E = 4
def fonte(n, t):
    for p in (os.path.join(os.environ.get('WINDIR', 'C:/Windows'), 'Fonts', n), n, 'DejaVuSans-Bold.ttf'):
        try: return ImageFont.truetype(p, t*E)
        except OSError: pass
    sys.exit('nao achei um tipo de letra: '+n)
TX = {'pt': [('B', 'Pular (duas vezes: segundo pulo)'), ('Y', 'Faca'), ('X', 'Motosserra ou machete'), ('A', 'Rolar; parado, defender'), ('R', 'Arma de fogo'), ('L', 'Agarrar (cima + L: bote)'), ('ZL', 'Granada (também ZR ou SELECT)')],
      'en': [('B', 'Jump (twice: double jump)'), ('Y', 'Knife'), ('X', 'Chainsaw or machete'), ('A', 'Roll; standing still, block'), ('R', 'Gun'), ('L', 'Grapple (up + L: pounce)'), ('ZL', 'Grenade (also ZR or SELECT)')]}
PE = {'pt': ('SELECT + X: trocar a arma pesada     SELECT + Y: trocar a arma de fogo', 'START: pausa'), 'en': ('SELECT + X: change heavy weapon     SELECT + Y: change gun', 'START: pause')}
for l in TX:
    b = T.crop((60, 260, 640, 695)).resize((320*E, 240*E), Image.LANCZOS); b = Image.blend(b, Image.new('RGB', b.size, (14, 2, 2)), .5); d = ImageDraw.Draw(b); lg = T.crop((85, 60, 610, 250)); a = np.asarray(lg).astype(int)
    m = Image.fromarray((((a[..., 0] > 185) & (a[..., 1] < 75) & (a[..., 2] < 75))*255).astype(np.uint8)).filter(ImageFilter.MedianFilter(5)); s = (118*E, 43*E); m = m.resize(s, Image.LANCZOS); f = Image.new('L', (s[0]+16, s[1]+16)); f.paste(m, (8, 8)); b.paste((10, 2, 2), (101*E-8, 6*E-8), f.filter(ImageFilter.MaxFilter(9))); b.paste(lg.resize(s, Image.LANCZOS), (101*E, 6*E), m)
    for i, (k, t) in enumerate(TX[l]):
        y = (64+i*20)*E; w = (26 if len(k) > 1 else 18)*E; x = 34*E-w//2; d.rounded_rectangle((x, y-8*E, x+w, y+8*E), 8*E, fill=(214, 24, 16), outline=(20, 4, 4), width=E); d.text((34*E, y), k, font=fonte('ariblk.ttf', 10), fill='white', anchor='mm'); d.text((56*E, y), t, font=fonte('arialbd.ttf', 13), fill=(244, 226, 190), anchor='lm', stroke_width=E//2, stroke_fill=(20, 4, 4))
    for i, t in enumerate(PE[l]): d.text((160*E, (209+i*15)*E), t, font=fonte('arialbd.ttf', 9 if not i else 10), fill=(236, 190, 120), anchor='mm', stroke_width=E//2, stroke_fill=(20, 4, 4))
    b = b.resize((320, 240), Image.LANCZOS); b.save(sys.argv[2]+'/baixo_'+l+'.png'); np.asarray(b)[::-1, :, ::-1].transpose(1, 0, 2).tofile(sys.argv[1]+'/baixo_'+l+'.bin')
c = T.crop((790, 95, 1070, 375)); c.resize((48, 48), Image.LANCZOS).filter(ImageFilter.UnsharpMask(.6, 70, 0)).save(sys.argv[2]+'/icone48.png'); c.resize((24, 24), Image.LANCZOS).save(sys.argv[2]+'/icone24.png')
