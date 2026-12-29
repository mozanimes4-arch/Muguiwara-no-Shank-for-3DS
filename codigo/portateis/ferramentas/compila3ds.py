# Compila o jogo com o devkitARM. compila3ds.py <pasta do C gerado> <pasta de trabalho> <pasta com shank.smdh> <devkitPro> <processos>: shank.elf e shank.3dsx
import sys, os, glob, shutil, subprocess, concurrent.futures as cf
G, B, ARTE, D, N = sys.argv[1:6]; AQUI = os.path.dirname(os.path.abspath(__file__)); D = D.replace('\\', '/'); X = lambda n: shutil.which(n, path=os.pathsep.join([D+'/devkitARM/bin', D+'/tools/bin', os.environ['PATH']])) or sys.exit('falta '+n)
shutil.rmtree(B, ignore_errors=True); os.makedirs(B)
for p in (AQUI+'/../motor/*.[ch]', AQUI+'/../3ds/motor/*.[ch]', AQUI+'/../3ds/motor/*.pica', G+'/*.[ch]'):
    pasta, m = os.path.split(p)
    for f in glob.glob(os.path.join(glob.escape(pasta), m)): open(os.path.join(B, os.path.basename(f)), 'wb').write(open(f, 'rb').read().replace(b'"../../motor/', b'"'))
def corre(*c, **k):
    r = subprocess.run(list(c), cwd=B, capture_output=True, **k)
    if r.returncode: sys.exit('ERRO em '+' '.join(c[-3:])+'\n'+r.stderr.decode('utf8', 'replace')[-3000:])
    return r.stdout
GCC = X('arm-none-eabi-gcc'); A = '-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft'.split()
corre(X('picasso'), '-o', 'cor.shbin', 'cor.v.pica'); open(B+'/cor_shbin.s', 'wb').write(corre(X('bin2s'), 'cor.shbin')); corre(GCC, '-march=armv6k', '-x', 'assembler-with-cpp', '-c', 'cor_shbin.s', '-o', 'cor_shbin.o'); open(B+'/cor_shbin.h', 'w').write('extern const unsigned char cor_shbin[]; extern const unsigned cor_shbin_size;\n')
C = A+'-mword-relocations -ffunction-sections -fsigned-char -fno-strict-aliasing -fno-math-errno -fno-trapping-math -fsingle-precision-constant -D__3DS__ -I.'.split()+['-I'+D+'/libctru/include', '-I'+D+'/portlibs/3ds/include']; L = sorted((f for f in os.listdir(B) if f.endswith('.c')), key=lambda f: -os.path.getsize(B+'/'+f))
with cf.ThreadPoolExecutor(int(N)) as e: list(e.map(lambda f: corre(GCC, '-Os' if f.startswith('g_') else '-O2', '-w', *C, '-c', f, '-o', f[:-2]+'.o'), L))
corre(GCC, '-specs=3dsx.specs', '-g', *A, '-Wl,--gc-sections', *sorted(f for f in os.listdir(B) if f.endswith('.o')), '-L'+D+'/libctru/lib', '-L'+D+'/portlibs/3ds/lib', *'-lcitro3d -lctru -ljpeg -lz -lm -o shank.elf'.split())
corre(X('3dsxtool'), 'shank.elf', 'shank.3dsx', '--smdh='+os.path.abspath(ARTE).replace('\\', '/')+'/shank.smdh'); print('compilado:', len(L), 'fontes')
