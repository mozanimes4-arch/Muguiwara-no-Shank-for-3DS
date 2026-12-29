# Banner do menu HOME (256x128) a partir da tela de titulo do jogo. banner3ds.py <pasta>: banner.png e banner.wav (3 segundos da musica da primeira fase; precisa do ffmpeg)
import sys, os, subprocess, wave, numpy as np
from PIL import Image, ImageFilter, ImageDraw
H = os.path.dirname(os.path.abspath(__file__))+'/../../mugiwara_no_shanks/html/menu/'; T = Image.open(H+'titlescreen_i4.jpg').convert('RGB'); 
W, A, E = 256, 128, 4
fig = T.crop((640, 40, 1180, 580)).resize((A*E, A*E), Image.LANCZOS); b = Image.new('RGB', (W*E, A*E), (120, 12, 8))
fundo = T.crop((60, 280, 620, 560)).resize((W*E, A*E), Image.LANCZOS); b.paste(Image.blend(fundo, Image.new('RGB', fundo.size, (40, 4, 4)), .35)); m = Image.new('L', fig.size, 255); d = ImageDraw.Draw(m)
for x in range(30*E): d.line((x, 0, x, A*E), fill=int(255*x/(30*E)))
b.paste(fig, ((W-A)*E, 0), m)
lg = T.crop((85, 60, 610, 250)); a = np.asarray(lg).astype(int); k = Image.fromarray((((a[..., 0] > 185) & (a[..., 1] < 75) & (a[..., 2] < 75))*255).astype(np.uint8)).filter(ImageFilter.MedianFilter(5))
s = (142*E, 52*E); k = k.resize(s, Image.LANCZOS); f = Image.new('L', (s[0]+32, s[1]+32)); f.paste(k, (16, 16)); p = (8*E, 38*E); b.paste((10, 2, 2), (p[0]-16, p[1]-16), f.filter(ImageFilter.MaxFilter(17))); b.paste(lg.resize(s, Image.LANCZOS), p, k)
c = Image.new('L', b.size, 0); ImageDraw.Draw(c).rounded_rectangle((2*E, 2*E, (W-2)*E, (A-2)*E), 8*E, fill=255); b.putalpha(c); b.resize((W, A), Image.LANCZOS).save(sys.argv[1]+'/banner.png')
r = 22050; a = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', H+'../sons/musica_city1.ogg', '-ac', '1', '-ar', str(r), '-f', 's16le', '-'], capture_output=True, check=True).stdout, '<i2').astype(float); n = int(2.9*r)
v = [np.sqrt((a[i:i+r//4]**2).mean()) for i in range(0, len(a)-n, r//4)]; k = next(i for i in range(1, len(v)) if v[i] > .6*max(v))*(r//4); b = a[k:k+n].copy(); b *= .7*32767/abs(b).max(); b[:400] *= np.linspace(0, 1, 400); b[-(r//2):] *= np.linspace(1, 0, r//2)
o = wave.open(sys.argv[1]+'/banner.wav', 'wb'); o.setnchannels(1); o.setsampwidth(2); o.setframerate(r); o.writeframes(b.astype('<i2').tobytes()); o.close()
