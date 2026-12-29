// Lado do 3DS: placa de video, ficheiros, comandos, gravacao e ciclo principal
#include <citro3d.h>
#include <malloc.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include "n3ds.h"
#include "cor_shbin.h"
u32 __stacksize__ = 768 * 1024;
char pasta[256]; static const char *dadosDe = pasta; volatile int fim; volatile uint32_t quadroN; int novo3ds; Thread carregador; int cen_liga;
// ---------- memoria e ficheiros ----------
static uint8_t arena[131072] __attribute__((aligned(64))); static uint32_t arenaN; static int no_carregador(void) { return carregador && threadGetCurrent() == carregador; } static void bl_solta(int); static void poupa(void) { bl_solta(1); g_espera(); extern void anim_poupa(uint32_t), som_poupa(void), tela_poupa(void); anim_poupa(0); tela_poupa(); som_poupa(); }
void arena_zera(void) { arenaN = 0; }
void *plat_mem(size_t n) { if (no_carregador()) { void *p = arena + arenaN; n = (n + 63) & ~63u; if (arenaN + n > sizeof arena) return NULL; arenaN += n; return p; } { void *p = memalign(64, n ? n : 1); if (!p) { poupa(); p = memalign(64, n ? n : 1); if (!p) registra("AVISO: faltou memoria para %d KB\n", (int)(n / 1024)); } return p; } }
void *plat_tex(size_t n) { void *p = linearMemAlign(n, 128); if (!p) { poupa(); p = linearMemAlign(n, 128); if (!p) registra("AVISO: faltou memoria de video para %d KB\n", (int)(n / 1024)); } return p; }
static int linear(const void *p) { uint32_t a = (uint32_t)p; return (a >= 0x14000000 && a < 0x1C000000) || (a >= 0x30000000 && a < 0x40000000); }
void plat_solta(void *p) { if ((uint8_t *)p >= arena && (uint8_t *)p < arena + sizeof arena) return; if (linear(p)) linearFree(p); else free(p); }
void plat_sincroniza(const void *p, uint32_t n) { if (linear(p)) GSPGPU_FlushDataCache(p, n); }
typedef struct { char nome[64]; int fd; } Aberto; static Aberto abertos[2][5];
static int le_uma(Aberto *a, const char *nome, uint32_t pos, void *dst, uint32_t n) { char c[384]; uint8_t *d = dst; if (a->fd < 0) { snprintf(c, sizeof c, "%s%s", dadosDe, nome); a->fd = open(c, O_RDONLY); if (a->fd < 0) return 0; } if (lseek(a->fd, pos, SEEK_SET) != (off_t)pos) return 0; while (n) { int r = read(a->fd, d, n); if (r <= 0) return 0; d += r; n -= r; } return 1; }
static int le_arq(const char *nome, uint32_t pos, void *dst, uint32_t n);
// leituras miudas do jogo: no 3DS cada ida ao cartao custa cerca de 1 ms, por isso vem blocos inteiros, que ficam guardados
#define BLO 131072
typedef struct { uint8_t *m; uint32_t uso; int n; } Bloco; static struct { char nome[40]; uint32_t tam; Bloco b[256]; } blA[12]; static int blN, blMax; static uint32_t blT;
static void bl_solta(int todos) { int i, j, vi = -1, vj = 0; uint32_t v = 0xffffffff; for (i = 0; i < 12; i++) for (j = 0; j < 256; j++) if (blA[i].b[j].m) { if (todos) { free(blA[i].b[j].m); blA[i].b[j].m = NULL; blN--; } else if (blA[i].b[j].uso < v) { v = blA[i].b[j].uso; vi = i; vj = j; } } if (vi >= 0) { free(blA[vi].b[vj].m); blA[vi].b[vj].m = NULL; blN--; } }
static uint32_t tamanho(const char *nome) { char c[384]; struct stat t; snprintf(c, sizeof c, "%s%s", dadosDe, nome); return stat(c, &t) ? 0 : (uint32_t)t.st_size; }
static int le_bloco(const char *nome, uint32_t pos, uint8_t *dst, uint32_t n) { int i; if (!blMax) { int h = ((int)(envGetHeapSize() >> 20) - 22) * 8; blMax = h < 24 ? 24 : h > 220 ? 220 : h; } for (i = 0; i < 12 && strcmp(blA[i].nome, nome); i++) if (!blA[i].nome[0]) { blA[i].tam = tamanho(nome); if (!blA[i].tam) return 0; strncpy(blA[i].nome, nome, 39); break; } if (i == 12 || pos + n > blA[i].tam) return 0;
  while (n) { uint32_t k = pos / BLO, o = pos % BLO, m = BLO - o; Bloco *b; if (k > 255) return 0; b = &blA[i].b[k]; if (m > n) m = n; if (!b->m) { uint32_t z = blA[i].tam - k * BLO; if (z > BLO) z = BLO; if (blN >= blMax) bl_solta(0); b->m = memalign(64, BLO); if (!b->m) { bl_solta(1); return 0; } if (!le_arq(nome, k * BLO, b->m, z)) { free(b->m); b->m = NULL; return 0; } blN++; } b->uso = ++blT; memcpy(dst, b->m + o, m); dst += m; pos += m; n -= m; } return 1; }
uint32_t leN[2], leB[2], leT[2];
int plat_le(const char *nome, uint32_t pos, void *dst, uint32_t n) { int k = no_carregador(), r; uint32_t t = us_agora(); r = !k && n < 65536 && le_bloco(nome, pos, dst, n); if (!r) r = le_arq(nome, pos, dst, n); leN[k]++; leB[k] += n; leT[k] += us_agora() - t; return r; }
void le_diz(const char *q) { rt_diz("  leituras %s: jogo %d (%d KB, %d ms), carregador %d (%d KB, %d ms), blocos %d de %d\n", q, (int)leN[0], (int)(leB[0] / 1024), (int)(leT[0] / 1000), (int)leN[1], (int)(leB[1] / 1024), (int)(leT[1] / 1000), blN, blMax); memset(leN, 0, sizeof leN); memset(leB, 0, sizeof leB); memset(leT, 0, sizeof leT); }
static int le_arq(const char *nome, uint32_t pos, void *dst, uint32_t n) { static int vez[2]; int t = no_carregador(), i; Aberto *a = NULL; for (i = 0; i < 5; i++) if (!strcmp(abertos[t][i].nome, nome)) a = &abertos[t][i]; if (!a) { a = &abertos[t][vez[t]++ % 5]; if (a->nome[0] && a->fd >= 0) close(a->fd); strncpy(a->nome, nome, 63); a->fd = -1; } if (le_uma(a, nome, pos, dst, n)) return 1; if (a->fd >= 0) close(a->fd); a->fd = -1; return le_uma(a, nome, pos, dst, n); }
void rt_diz(const char *f, ...) { static char b[2][2100]; char *q = b[no_carregador()], c[320]; int n, d; va_list v; va_start(v, f); n = vsnprintf(q, sizeof b[0], f, v); va_end(v); if (n > (int)sizeof b[0] - 1) n = sizeof b[0] - 1; snprintf(c, sizeof c, "%sregistro.txt", pasta); d = open(c, O_WRONLY | O_CREAT | O_APPEND, 0777); if (d >= 0) { write(d, q, n); close(d); } }
uint32_t us_agora(void) { return (uint32_t)(svcGetSystemTick() / 268); } static uint64_t tk0; float agora_ms(void) {
#ifdef TESTE
  return quadroN * (1000.f / 60.f);
#else
  return (float)((svcGetSystemTick() - tk0) / 268112.);
#endif
}
static Thread thr[6]; static int nThr; Thread nova_thread(void (*f)(void *), size_t pilha, int prio) { Thread t = NULL; if (novo3ds) t = threadCreate(f, NULL, pilha, prio, 2, false); if (!t) t = threadCreate(f, NULL, pilha, prio, 1, false); if (!t) t = threadCreate(f, NULL, pilha, prio, -2, false); if (t && nThr < 6) thr[nThr++] = t; return t; }
// ---------- desenho: o jogo so escreve a lista; no fim do quadro ela vai de uma vez para a placa, que pinta enquanto se prepara o quadro seguinte ----------
#define NVB 24000
#define NOPS 900
typedef struct { const uint8_t *t; uint32_t ini, n; int16_t tw, th, r[4]; uint8_t tipo, fmt, modo, tri, liso, dobro, sinal; uint8_t c[3], w[3]; } Op; enum { O_DES, O_REC, O_BRILHO };
static Vert *vb[2]; static uint16_t *idx; static Op ops[2][NOPS]; static int nops, usado, qualB, aberta; int nQuad, nTroca;
static C3D_RenderTarget *alvo, *alvoP[2]; static C3D_Tex texCena, texP[2]; static DVLB_s *dvlb; static shaderProgram_s prog; static int uProj; static C3D_Mtx pTela, pCopia;
// cor: as contas de cor_paleta (tom da regiao, saturacao, cinza, escurecer) reduzidas a  cor = D*textura + L(W*textura) + C*alfa
static struct { float d[3], w[3], c[3]; int sinal, dobro, liso; } tom_ = {{1, 1, 1}, {0, 0, 0}, {0, 0, 0}, 0, 0, 1}; static int corMudou;
static void faz_tom(void) { const Cor *c = &cor_; static const float P[3] = {.3f, .59f, .11f}; float s = c->s * (1 - c->cinza), e = 1 - c->esc[3], x0[3], L0 = 0, mx = 0; int j; corMudou = 0; tom_.sinal = tom_.dobro = 0; tom_.liso = 1;
  if (c->pinta) { for (j = 0; j < 3; j++) { tom_.d[j] = tom_.w[j] = 0; tom_.c[j] = c->pc[j] > 1 ? 1 : c->pc[j]; } tom_.liso = 0; return; }
  for (j = 0; j < 3; j++) { x0[j] = .5f * (1 - c->k) * c->m[j]; L0 += P[j] * x0[j]; } for (j = 0; j < 3; j++) { tom_.d[j] = s * e * c->m[j] * c->k; tom_.w[j] = (1 - s) * e * P[j] * c->m[j] * c->k; tom_.c[j] = e * (s * x0[j] + (1 - s) * L0) + c->esc[j] * c->esc[3]; if (tom_.c[j] < 0) tom_.c[j] = 0; if (tom_.d[j] < 0) tom_.d[j] = 0; if (tom_.d[j] > mx) mx = tom_.d[j]; if (tom_.c[j] > mx) mx = tom_.c[j]; if (fabsf(tom_.w[j]) > .004f || tom_.c[j] > .004f) tom_.liso = 0; }
  if (s > 1) { tom_.sinal = 1; for (j = 0; j < 3; j++) tom_.w[j] = -tom_.w[j]; } if (mx > 1.004f) { tom_.dobro = 1; for (j = 0; j < 3; j++) { tom_.d[j] *= .5f; tom_.w[j] *= .5f; tom_.c[j] *= .5f; } } }
void g_cor_muda(void) { corMudou = 1; }
static inline uint8_t b8(float f) { return f <= 0 ? 0 : f >= 1 ? 255 : (uint8_t)(f * 255.f + .5f); }
static uint32_t tinge(uint32_t c) { if (tom_.liso && tom_.d[0] > .996f && tom_.d[1] > .996f && tom_.d[2] > .996f) return c; return (c & 0xff000000) | b8((c & 255) / 255.f * tom_.d[0]) | b8((c >> 8 & 255) / 255.f * tom_.d[1]) << 8 | b8((c >> 16 & 255) / 255.f * tom_.d[2]) << 16; }
static Vert *lugar(const uint8_t *t, int fmt, int tw, int th, int modo, int tri, int n, uint32_t *cor) {
  Op q, *a; Vert *v; if (corMudou) faz_tom(); memset(&q, 0, sizeof q); q.t = t; q.tw = tw; q.th = th; q.fmt = fmt; q.modo = modo; q.tri = tri; q.liso = 1;
  if (t) { if (!tom_.liso) { float al = (*cor >> 24) / 255.f; int j; q.liso = 0; q.sinal = tom_.sinal; for (j = 0; j < 3; j++) { q.c[j] = b8(tom_.c[j] * al); q.w[j] = b8(tom_.w[j] * al * .5f + .5f); } } q.dobro = tom_.dobro; *cor = tinge(*cor); }
  if (usado + n > NVB) return NULL; a = nops ? ops[qualB] + nops - 1 : NULL; q.ini = usado; if (!a || a->tipo != O_DES || a->t != t || a->modo != modo || a->tri != tri || a->fmt != fmt || a->liso != q.liso || a->dobro != q.dobro || a->sinal != q.sinal || memcmp(a->c, q.c, 6)) { if (nops >= NOPS - 1) return NULL; if (!tri) { q.ini = usado = (usado + 3) & ~3; if (usado + n > NVB) return NULL; } a = ops[qualB] + nops++; *a = q; nTroca++; }
  v = vb[qualB] + usado; usado += n; a->n += n; return v; }
static inline void vert(Vert *q, float u, float v, uint32_t c, float x, float y) { q->u = u; q->v = v; q->cor = c; q->x = x; q->y = y; q->z = 0; }
void g_quad(const uint8_t *t, int tw, int th, float u, float v, float w, float h, const float m[6], uint32_t c, int modo) {
  float x0 = m[2], y0 = m[5], ax = m[0] * w, ay = m[3] * w, bx = m[1] * h, by = m[4] * h, a, b; Vert *q; if (!aberta || !c) return;
  a = x0 + (ax < 0 ? ax : 0) + (bx < 0 ? bx : 0); b = x0 + (ax > 0 ? ax : 0) + (bx > 0 ? bx : 0); if (b < 15 || a > 465) return; a = y0 + (ay < 0 ? ay : 0) + (by < 0 ? by : 0); b = y0 + (ay > 0 ? ay : 0) + (by > 0 ? by : 0); if (b < 0 || a > 270) return;
  if (!(q = lugar(t, t ? t[4] : 0, tw, th, modo, 0, 4, &c))) return; { float iu = 1.f / tw, iv = 1.f / th, u0 = u * iu, v0 = 1 - v * iv, u1 = (u + w) * iu, v1 = 1 - (v + h) * iv; vert(q, u0, v0, c, x0, y0); vert(q + 1, u1, v0, c, x0 + ax, y0 + ay); vert(q + 2, u0, v1, c, x0 + bx, y0 + by); vert(q + 3, u1, v1, c, x0 + ax + bx, y0 + ay + by); } nQuad++;
}
void g_tri(const Vert *v, int n, int modo) { uint32_t c = 0; Vert *q; if (!aberta || !(q = lugar(NULL, 0, 1, 1, modo, 1, n, &c))) return; memcpy(q, v, n * sizeof(Vert)); }
// cenario: um lote por pagina, com os cantos ja em pontos da tela
static const uint8_t *pgT; static int pgF, pgL, pgO; static uint32_t pgC; void g_pagina(const uint8_t *t, int fmt, int lado, int opaca, float alfa) { pgT = t; pgF = fmt; pgL = lado; pgO = opaca; pgC = (uint32_t)(alfa * 255.f + .5f) * 0x01010101u; }
#define M_OPACO 4
int g_pedaco(float u, float v, float w, float h, float x0, float y0, float x1, float y1) { uint32_t c = pgC; Vert *q; float i; if (!aberta || !(q = lugar(pgT, pgF, pgL, pgL, pgO ? M_OPACO : M_NORMAL, 0, 4, &c))) return 0; i = 1.f / pgL; x0 = x0 * 1.125f + 15; x1 = x1 * 1.125f + 15; y0 *= 1.125f; y1 *= 1.125f; vert(q, u * i, 1 - v * i, c, x0, y0); vert(q + 1, (u + w) * i, 1 - v * i, c, x1, y0); vert(q + 2, u * i, 1 - (v + h) * i, c, x0, y1); vert(q + 3, (u + w) * i, 1 - (v + h) * i, c, x1, y1); nQuad++; return 1; }
static Op *op_novo(int tipo) { Op *a; if (!aberta || nops >= NOPS - 1) return NULL; a = ops[qualB] + nops++; memset(a, 0, sizeof *a); a->tipo = tipo; return a; }
void g_recorte(int a, int b, int c, int d) { Op *o = op_novo(O_REC); int x0, x1, y0, y1; if (!o) return; x0 = (int)((a - 15) / 1.125f); x1 = (int)((c - 15) / 1.125f + .5f); y0 = (int)(b / 1.125f); y1 = (int)(d / 1.125f + .5f); if (x0 < 0) x0 = 0; if (x1 > 400) x1 = 400; if (x1 < x0) x1 = x0; if (y0 < 0) y0 = 0; if (y1 > 240) y1 = 240; if (y1 < y0) y1 = y0; o->r[0] = x0; o->r[1] = y0; o->r[2] = x1; o->r[3] = y1; }
void g_video(const void *p, int w, int h, const float m[6], float larg, float alt) { int tw = w > 256 ? 512 : 256, th = h > 128 ? 256 : 128; float n[6]; uint32_t c = 0xffffffff; Vert *q; Cor g = cor_; if (!aberta) return; memcpy(n, m, sizeof n); if (m[0] == 1 && larg >= 479) { n[0] *= .9375f; n[4] *= .9375f; n[2] = 15; n[5] = 135 + (m[5] - 135) * .9375f; }   // filme de tela cheia: inteiro, sem cortar os lados
  memset(&cor_, 0, sizeof cor_); cor_.k = cor_.s = cor_.m[0] = cor_.m[1] = cor_.m[2] = 1; corMudou = 1; q = lugar(p, GPU_RGB565, tw, th, M_OPACO, 0, 4, &c); cor_ = g; corMudou = 1; if (!q) return; { float u1 = (float)w / tw, v1 = 1 - (float)h / th, ax = n[0] * larg, ay = n[3] * larg, bx = n[1] * alt, by = n[4] * alt; vert(q, 0, 1, c, n[2], n[5]); vert(q + 1, u1, 1, c, n[2] + ax, n[5] + ay); vert(q + 2, 0, v1, c, n[2] + bx, n[5] + by); vert(q + 3, u1, v1, c, n[2] + ax + bx, n[5] + ay + by); } }
void g_brilho(float lim, float forca) { Op *o; if (forca * 255 < 1 || !(o = op_novo(O_BRILHO))) return; o->c[0] = b8(lim); o->w[0] = b8(forca); }
// ---------- envio para a placa ----------
static void estagio(int i, int f, int s1, int o1, int s2, int o2, int s3, int o3, uint32_t cor) { C3D_TexEnv *e = C3D_GetTexEnv(i); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_RGB, s1, s2, s3); C3D_TexEnvOpRgb(e, o1, o2, o3); C3D_TexEnvFunc(e, C3D_RGB, f); C3D_TexEnvColor(e, cor); }
static void nada(int i) { for (; i < 6; i++) C3D_TexEnvInit(C3D_GetTexEnv(i)); }
#define RC GPU_TEVOP_RGB_SRC_COLOR
#define RA GPU_TEVOP_RGB_SRC_ALPHA
#define RGBK(c) ((uint32_t)(c)[0] | (uint32_t)(c)[1] << 8 | (uint32_t)(c)[2] << 16 | 0xff000000u)
static void combina(const Op *o) {
  C3D_TexEnv *e; int n = 0; C3D_TexEnvBufUpdate(C3D_RGB, 0);
  if (!o->t) { e = C3D_GetTexEnv(0); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_Both, GPU_PRIMARY_COLOR, 0, 0); nada(1); return; }
  if (o->liso) { e = C3D_GetTexEnv(0); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR, 0); C3D_TexEnvFunc(e, C3D_Both, GPU_MODULATE); if (o->dobro) C3D_TexEnvScale(e, C3D_RGB, GPU_TEVSCALE_2); nada(1); return; }
  if (o->w[0] > 128 || o->w[1] > 128 || o->w[2] > 128) {   // parte cinzenta: produto escalar com os pesos
    estagio(0, GPU_INTERPOLATE, GPU_TEXTURE0, RC, GPU_CONSTANT, RC, GPU_CONSTANT, RA, 0x80ffffff); estagio(1, GPU_DOT3_RGB, GPU_PREVIOUS, RC, GPU_CONSTANT, RC, GPU_PREVIOUS, RC, RGBK(o->w)); C3D_TexEnvBufUpdate(C3D_RGB, 2);   // guarda o cinza
    estagio(2, GPU_MODULATE, GPU_TEXTURE0, RA, GPU_CONSTANT, RC, GPU_PREVIOUS, RC, RGBK(o->c)); estagio(3, GPU_MULTIPLY_ADD, GPU_TEXTURE0, RC, GPU_PRIMARY_COLOR, RC, GPU_PREVIOUS, RC, 0); estagio(4, o->sinal ? GPU_SUBTRACT : GPU_ADD, GPU_PREVIOUS, RC, GPU_PREVIOUS_BUFFER, RC, GPU_PREVIOUS, RC, 0); n = 5;
  } else { estagio(0, GPU_MODULATE, GPU_TEXTURE0, RA, GPU_CONSTANT, RC, GPU_PREVIOUS, RC, RGBK(o->c)); estagio(1, GPU_MULTIPLY_ADD, GPU_TEXTURE0, RC, GPU_PRIMARY_COLOR, RC, GPU_PREVIOUS, RC, 0); n = 2; }
  e = C3D_GetTexEnv(n - 1); if (o->dobro) C3D_TexEnvScale(e, C3D_RGB, GPU_TEVSCALE_2); C3D_TexEnvSrc(e, C3D_Alpha, GPU_TEXTURE0, GPU_PRIMARY_COLOR, 0); C3D_TexEnvFunc(e, C3D_Alpha, GPU_MODULATE); nada(n);
}
static void mistura(int m) { switch (m) { case M_SOMA: C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ONE, GPU_ONE, GPU_ONE); break; case M_MULTIPLICA: C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_DST_COLOR, GPU_ZERO, GPU_ZERO, GPU_ONE); break; case M_CLAREIA: C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_DST_COLOR, GPU_ONE, GPU_ZERO, GPU_ONE); break; case M_OPACO: C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO); break; default: C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ONE_MINUS_SRC_ALPHA, GPU_ONE, GPU_ONE_MINUS_SRC_ALPHA); } }
static void poe_tex(const uint8_t *t, int w, int h, int fmt) { static C3D_Tex T[2]; static int k; C3D_Tex *x = T + (k ^= 1); static const uint8_t bpp[16] = {32, 24, 16, 16, 16, 16, 16, 8, 8, 8, 4, 4, 4, 8}; x->data = (void *)t; x->fmt = fmt; x->size = w * h * bpp[fmt & 15] / 8; x->width = w; x->height = h; x->param = GPU_TEXTURE_MAG_FILTER(GPU_LINEAR) | GPU_TEXTURE_MIN_FILTER(GPU_LINEAR) | GPU_TEXTURE_WRAP_S(GPU_CLAMP_TO_EDGE) | GPU_TEXTURE_WRAP_T(GPU_CLAMP_TO_EDGE) | (fmt == GPU_ETC1 ? GPU_TEXTURE_ETC1_PARAM : 0); x->border = 0; x->lodParam = 0; C3D_TexBind(0, x); }
static void poe_buf(int b) { C3D_BufInfo *i = C3D_GetBufInfo(); BufInfo_Init(i); BufInfo_Add(i, vb[b], sizeof(Vert), 3, 0x210); }
// brilho: copia da tela, reduzida duas vezes, menos o limiar, somada de novo
static void copia_quad(int b, float u1, float v0, float x1, float y1) { const float v1 = 1; Vert *q; usado = (usado + 3) & ~3; if (usado + 4 > NVB) return; q = vb[b] + usado; vert(q, 0, v0, 0xffffffff, 0, 0); vert(q + 1, u1, v0, 0xffffffff, x1, 0); vert(q + 2, 0, v1, 0xffffffff, 0, y1); vert(q + 3, u1, v1, 0xffffffff, x1, y1); GSPGPU_FlushDataCache(q, 4 * sizeof(Vert)); C3D_DrawElements(GPU_TRIANGLES, 6, C3D_UNSIGNED_SHORT, idx + usado / 4 * 6); usado += 4; }
static void faz_brilho(const Op *o, int b) {
  C3D_TexEnv *e; int k; C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0); C3D_SyncTextureCopy((u32 *)alvo->frameBuf.colorBuf, GX_BUFFER_DIM(240 * 8 * 4 >> 4, 0), (u32 *)texCena.data, GX_BUFFER_DIM(240 * 8 * 4 >> 4, 16 * 8 * 4 >> 4), 240 * 400 * 4, 8 | GX_TRANSFER_RAW_COPY(1)); mistura(M_OPACO); C3D_TexEnvBufUpdate(C3D_RGB, 0);
  for (k = 0; k < 2; k++) { C3D_FrameDrawOn(alvoP[k]); C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uProj, &pCopia); C3D_TexBind(0, k ? &texP[0] : &texCena); if (!k) { uint32_t l = o->c[0] * 0x010101u | 0xff000000u; e = C3D_GetTexEnv(0); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_RGB, GPU_TEXTURE0, GPU_CONSTANT, 0); C3D_TexEnvFunc(e, C3D_RGB, GPU_SUBTRACT); C3D_TexEnvColor(e, l); nada(1); } else { e = C3D_GetTexEnv(0); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_Both, GPU_TEXTURE0, 0, 0); nada(1); } copia_quad(b, k ? 1 : 240 / 256.f, k ? 0 : 112 / 512.f, 1, 1); }
  C3D_FrameDrawOn(alvo); C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uProj, &pCopia); C3D_TexBind(0, &texP[1]); mistura(M_SOMA); e = C3D_GetTexEnv(0); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_RGB, GPU_TEXTURE0, GPU_CONSTANT, 0); C3D_TexEnvFunc(e, C3D_RGB, GPU_MODULATE); C3D_TexEnvColor(e, o->w[0] * 0x010101u | 0xff000000u); nada(1); copia_quad(b, 1, 0, 1, 1); C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uProj, &pTela);
}
static uint32_t usVideo; static float gpuMs; static int naFila;
static void pinta_lista(int b) { int i, rec[4] = {0, 0, 400, 240}; C3D_FrameDrawOn(alvo); C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uProj, &pTela); poe_buf(b); for (i = 0; i < nops; i++) { const Op *o = ops[b] + i; if (o->tipo == O_REC) memcpy(rec, (int[4]){o->r[0], o->r[1], o->r[2], o->r[3]}, sizeof rec); else if (o->tipo == O_BRILHO) faz_brilho(o, b); if (o->tipo != O_DES) { if (rec[0] <= 0 && rec[1] <= 0 && rec[2] >= 400 && rec[3] >= 240) C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0); else C3D_SetScissor(GPU_SCISSOR_NORMAL, 240 - rec[3], 400 - rec[2], 240 - rec[1], 400 - rec[0]); continue; }
    if (!o->n || rec[2] <= rec[0] || rec[3] <= rec[1]) continue; combina(o); mistura(o->modo); if (o->t) poe_tex(o->fmt == GPU_RGB565 && o->modo == M_OPACO ? o->t : o->t[0] == 'T' && !memcmp(o->t, "T3DS", 4) ? o->t + CABT : o->t, o->tw, o->th, o->fmt); if (o->tri) C3D_DrawArrays(GPU_TRIANGLES, o->ini, o->n); else C3D_DrawElements(GPU_TRIANGLES, o->n / 4 * 6, C3D_UNSIGNED_SHORT, idx + o->ini / 4 * 6); } }
static void abre_quadro(void) { extern void tela_quadro(void); aberta = 1; nops = usado = 0; corMudou = 1; tela_quadro(); }
void g_espera(void) { if (naFila) { C3D_FrameBegin(0); C3D_FrameEnd(0); C3D_FrameBegin(0); C3D_FrameEnd(0); naFila = 0; } }   // antes de soltar memoria que a placa ainda possa ler
static void fecha_lista(void) { aberta = 0; }
static void envia(void) { uint32_t t = us_agora(); int b = qualB; GSPGPU_FlushDataCache(vb[b], usado * sizeof(Vert)); C3D_FrameBegin(C3D_FRAME_SYNCDRAW); usVideo += us_agora() - t; gpuMs += C3D_GetDrawingTime(); C3D_RenderTargetClear(alvo, C3D_CLEAR_COLOR, 0x000000ff, 0); pinta_lista(b); C3D_FrameEnd(0); naFila = 1; qualB ^= 1; quadroN++; { extern void tela_fim_quadro(void); tela_fim_quadro(); } if (!aptMainLoop()) fim = 1; }
static void fecha_quadro(void) { fecha_lista(); envia(); }
void g_mostra(void) { if (!aberta) return; fecha_quadro(); abre_quadro(); }
static void prepara_video(void) {
  C3D_AttrInfo *a; int k; gfxInitDefault(); gfxSet3D(false); C3D_Init(1024 * 1024); alvo = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, -1); C3D_RenderTargetSetOutput(alvo, GFX_TOP, GFX_LEFT, GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
  C3D_TexInitVRAM(&texCena, 256, 512, GPU_RGBA8); C3D_TexSetFilter(&texCena, GPU_LINEAR, GPU_LINEAR); for (k = 0; k < 2; k++) { C3D_TexInitVRAM(&texP[k], 128 >> k, 256 >> k, GPU_RGBA8); C3D_TexSetFilter(&texP[k], GPU_LINEAR, GPU_LINEAR); C3D_TexSetWrap(&texP[k], GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE); alvoP[k] = C3D_RenderTargetCreateFromTex(&texP[k], GPU_TEXFACE_2D, 0, -1); }
  dvlb = DVLB_ParseFile((u32 *)cor_shbin, cor_shbin_size); shaderProgramInit(&prog); shaderProgramSetVsh(&prog, &dvlb->DVLE[0]); C3D_BindProgram(&prog); uProj = shaderInstanceGetUniformLocation(prog.vertexShader, "projection"); a = C3D_GetAttrInfo(); AttrInfo_Init(a); AttrInfo_AddLoader(a, 0, GPU_FLOAT, 2); AttrInfo_AddLoader(a, 1, GPU_UNSIGNED_BYTE, 4); AttrInfo_AddLoader(a, 2, GPU_FLOAT, 3);
  Mtx_OrthoTilt(&pTela, 15, 465, 270, 0, 0, 1, true); Mtx_Ortho(&pCopia, 0, 1, 0, 1, 0, 1, true); C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR); C3D_CullFace(GPU_CULL_NONE); C3D_AlphaTest(false, GPU_ALWAYS, 0);
  vb[0] = linearMemAlign(NVB * sizeof(Vert), 128); vb[1] = linearMemAlign(NVB * sizeof(Vert), 128); idx = linearMemAlign(NVB / 4 * 12, 128); for (k = 0; k < NVB / 4; k++) { idx[6 * k] = 4 * k; idx[6 * k + 1] = 4 * k + 1; idx[6 * k + 2] = 4 * k + 2; idx[6 * k + 3] = 4 * k + 2; idx[6 * k + 4] = 4 * k + 1; idx[6 * k + 5] = 4 * k + 3; } GSPGPU_FlushDataCache(idx, NVB / 4 * 12);
}
// tela de baixo: uma imagem parada com os comandos, no idioma escolhido
void baixo_pinta(void) { static int feito; char n[40], l[4] = "pt"; uint8_t *f, *b; if (!feito++) { gfxSetDoubleBuffering(GFX_BOTTOM, false); gfxSetScreenFormat(GFX_BOTTOM, GSP_BGR8_OES); gfxSwapBuffersGpu(); } if (p_le_guardado("shankIdioma", l, 2) < 2 || memcmp(l, "en", 2)) strcpy(l, "pt"); snprintf(n, sizeof n, "dados/baixo_%s.bin", l); b = malloc(320 * 240 * 3); if (b && plat_le(n, 0, b, 320 * 240 * 3)) { f = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL); memcpy(f, b, 320 * 240 * 3); GSPGPU_FlushDataCache(f, 320 * 240 * 3); } free(b); }
// ---------- comandos ----------
enum { Q_SELECT = 1, Q_START = 8, Q_CIMA = 0x10, Q_DIR = 0x20, Q_BAIXO = 0x40, Q_ESQ = 0x80, Q_L = 0x100, Q_R = 0x200, Q_X = 0x1000, Q_A = 0x2000, Q_B = 0x4000, Q_Y = 0x8000 };   // a mesma ordem da PSP: os testes servem para os dois
#ifdef TESTE   // teste.txt: "b quadros botoes" grava comandos; "j texto" chama a funcao de teste do jogo; "p" fotografa
static char rot[131072], *ro = rot; static int rotN; static unsigned rotB; static int pedeFoto = -1;
static unsigned roteiro(void) { if (rotN > 0) { rotN--; return rotB; } for (;;) { char *l = ro; int a; if (!*l) { static int f; if (!f++) registra("FIM DA PROVA\n"); return 0; } while (*ro && *ro != '\n') ro++; if (*ro) *ro++ = 0; if (*l == 'p') { static int nf; pedeFoto = nf++; return rotB; } if (*l == 'x') { registra("SAINDO\n"); fim = 1; return 0; } if (*l == 'j') { V v = str_c(l + 2); extern V tela_testeF; chamav(tela_testeF, UNDEF, 1, &v); continue; } if (sscanf(l, "b %d %x", &a, &rotB) == 2) { rotN = a - 1; return rotB; } } }
static void foto(void) { char q[320]; int d, k; u8 *f; if (pedeFoto < 0) return; for (k = 0; k < 2; k++) { C3D_FrameBegin(C3D_FRAME_SYNCDRAW); C3D_FrameEnd(0); } gspWaitForVBlank(); snprintf(q, sizeof q, "%sfoto_%02d.bin", pasta, pedeFoto); f = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL); d = open(q, O_WRONLY | O_CREAT | O_TRUNC, 0777); GSPGPU_InvalidateDataCache(f, 240 * 400 * 3); { uint8_t *b = malloc(240 * 400 * 3); memcpy(b, f, 240 * 400 * 3); write(d, b, 240 * 400 * 3); free(b); } close(d); registra("FOTO %d\n", pedeFoto); pedeFoto = -1; }
#endif
unsigned p_botoes(float e[2]) {
  static unsigned antes; static int combo, gran, menuA; circlePosition c; unsigned b = 0, r = 0, k; hidScanInput(); k = hidKeysHeld(); hidCircleRead(&c);
  if (k & KEY_SELECT) b |= Q_SELECT; if (k & KEY_START) b |= Q_START; if (k & KEY_DUP) b |= Q_CIMA; if (k & KEY_DDOWN) b |= Q_BAIXO; if (k & KEY_DLEFT) b |= Q_ESQ; if (k & KEY_DRIGHT) b |= Q_DIR; if (k & KEY_L) b |= Q_L; if (k & KEY_R) b |= Q_R; if (k & KEY_X) b |= Q_X; if (k & KEY_Y) b |= Q_Y;
  // nos menus o A confirma e o B volta; no jogo o B pula e o A esquiva. Ao trocar, espera-se que os dois botoes se soltem
  if (menuA != p_menu) { if (!(k & (KEY_A | KEY_B))) menuA = p_menu; } else { if (k & KEY_A) b |= p_menu ? Q_B : Q_A; if (k & KEY_B) b |= p_menu ? Q_A : Q_B; }
  if (k & (KEY_ZL | KEY_ZR)) r |= 1 << 6;
#ifdef TESTE
  b = roteiro(); c.dx = c.dy = 0; r = 0;
#endif
  e[0] = c.dx / 150.f; e[1] = -c.dy / 150.f; { int i; for (i = 0; i < 2; i++) { if (fabsf(e[i]) < .3f) e[i] = 0; if (e[i] > 1) e[i] = 1; if (e[i] < -1) e[i] = -1; } }
  // SELECT sozinho (ao soltar) e granada; com X ou Y troca a arma
  if (gran > 0) { gran--; r |= 1 << 6; } if (b & Q_SELECT) { if (b & (Q_X | Q_Y)) combo = 1; if (b & Q_X) r |= 1 << 10; if (b & Q_Y) r |= 1 << 11; } else { if ((antes & Q_SELECT) && !combo) gran = 4; if (!(b & (Q_X | Q_Y))) combo = 0; if (!combo) { if (b & Q_Y) r |= 1 << 2; if (b & Q_X) r |= 1 << 3; } }
  if (b & Q_B) r |= 1; if (b & Q_A) r |= 2; if (b & Q_L) r |= 1 << 4; if (b & Q_R) r |= 1 << 5; if (b & Q_START) r |= 1 << 9; if (b & Q_CIMA) r |= 1 << 12; if (b & Q_BAIXO) r |= 1 << 13; if (b & Q_ESQ) r |= 1 << 14; if (b & Q_DIR) r |= 1 << 15; antes = b; return r;
}
// ---------- progresso: o carregador escreve, para o jogo nao parar ----------
int p_le_guardado(const char *k, char *b, int n) { char c[340]; int d, r; snprintf(c, sizeof c, "%sprogresso_%s.txt", pasta, k); d = open(c, O_RDONLY); if (d < 0) { snprintf(c, sizeof c, "%sprogresso_%s.novo", pasta, k); d = open(c, O_RDONLY); } if (d < 0) return -1; r = read(d, b, n); close(d); return r; }
static struct { char k[24]; char *s; int n; volatile int cheio; } gv[4]; static volatile int baixoPede; void p_guarda(const char *k, const char *s, int n) { int i; for (i = 0; i < 4 && gv[i].cheio && strcmp(gv[i].k, k); i++); if (i == 4) return; while (gv[i].cheio == 2) DORME(1000); gv[i].cheio = 0; free(gv[i].s); gv[i].s = malloc(n + 1); if (!gv[i].s) return; memcpy(gv[i].s, s, n); gv[i].n = n; strncpy(gv[i].k, k, 23); BARRA(); gv[i].cheio = 1; }
void guarda_passo(void) { int i; for (i = 0; i < 4; i++) if (gv[i].cheio == 1) { char a[340], b[340]; int d; gv[i].cheio = 2; BARRA(); snprintf(a, sizeof a, "%sprogresso_%s.novo", pasta, gv[i].k); snprintf(b, sizeof b, "%sprogresso_%s.txt", pasta, gv[i].k); d = open(a, O_WRONLY | O_CREAT | O_TRUNC, 0777); if (d >= 0) { int ok = write(d, gv[i].s, gv[i].n) == gv[i].n; close(d); if (ok) { remove(b); rename(a, b); } } if (!strcmp(gv[i].k, "shankIdioma")) baixoPede = 1; BARRA(); gv[i].cheio = 0; } }
// ---------- principal ----------
uint32_t cen_t0, cen_tDes, crono_t[C_N]; static uint32_t crono_i[C_N]; static int crono_n[C_N]; void crono(int p, int l) { if (l) { if (!crono_n[p]++) crono_i[p] = us_agora(); } else if (crono_n[p] > 0 && !--crono_n[p]) crono_t[p] += us_agora() - crono_i[p]; }
static void sai(void) { fim = 1; BARRA(); { int i; for (i = 0; i < nThr; i++) threadJoin(thr[i], 2000000000ull); } guarda_passo(); som_fecha(); g_espera(); C3D_Fini(); gfxExit(); rt_diz("saiu bem\n"); exit(0); }
V N_texto(int, const V *);
static void aviso(const char *t, float y) { V a[8]; a[0] = str_c("B"); a[1] = str_c(t); a[2] = N(240); a[3] = N(y); a[4] = N(12); a[5] = str_c("#fff"); a[6] = N(.5f); a[7] = N(0); N_texto(8, a); }
static int videoOk, letrasOk; void js_fatal(const char *m) { static int ja; rt_diz("PAROU: %s\n", m); if (!ja++ && letrasOk) { int i; char b[120]; snprintf(b, sizeof b, "Parou: %s", m); for (i = 0; i < 360 && !fim; i++) { abre_quadro(); aviso(b, 125); fecha_quadro(); } } else if (videoOk) DORME(1000000); sai(); for (;;) DORME(1000000); }
#ifdef TESTE
#define TEMPO_REG 2500000
#else
#define TEMPO_REG 10000000
#endif
#define CR(p) (int)(crono_t[p] / qL / 1000), (int)(crono_t[p] / qL / 100 % 10)
static void thread_vigia(void *a) { uint32_t q = 0; int n = 0; (void)a; while (!fim) { int k; for (k = 0; k < 20 && !fim; k++) DORME(50000); if (q == quadroN) { if (++n == 6 || n == 7) rt_diz("PARADO ha %d s, em %s\n", n, js_onde); } else n = 0; q = quadroN; } }
extern void jogo_inicia(void); extern int tela_inicia(void), tela_limpeza; extern void tela_fracos(void); extern V *tela_raizes(int *), tela_inicioF;
void rastro(const char *s) { if (quadroN < 3) rt_diz("  quadro %d: %s\n", (int)quadroN, s); }   // so nos primeiros quadros: mostra onde parou
static void limpa(int *ngc, uint32_t *gcMs) { int n; V *r = tela_raizes(&n); if (tela_limpeza || mem_nova > 220000) { uint32_t g = us_agora(); int tudo = tela_limpeza; tela_limpeza = 0; if (tudo) g_espera(); mem_limpa(tudo, r, n); g = us_agora() - g; if (tudo) { mem_limpa(1, r, n); rt_diz("limpeza: %d ms, objetos %d KB, video livre %d KB\n", (int)(g / 1000), (int)(mem_viva / 1024), (int)(linearSpaceFree() / 1024)); } else { (*ngc)++; if (g > *gcMs) *gcMs = g; } } }
#define T_(n) rt_diz("  %s: %d ms\n", n, (int)((svcGetSystemTick() - tk0) / 268112))
static const char *tipoV = "";
int main(int argc, char **argv) {
  int i, ngc = 0; uint32_t gcMs = 0, tL, qL = 0, tJ = 0, pior = 0; char *p; const char *erroA = "";
  __asm__ volatile("fmxr fpscr, %0" :: "r"(0x03000000));   // contas com virgula: sem excecoes, valores minusculos viram zero, arredonda para o mais perto (foi o que desligava a PSP real)
  if (argc > 0 && argv[0] && strstr(argv[0], "sdmc:")) strncpy(pasta, strstr(argv[0], "sdmc:"), sizeof pasta - 1); if ((p = strrchr(pasta, '/'))) p[1] = 0; else strcpy(pasta, "sdmc:/3ds/Shank/");
  { static int cia; cia = !envIsHomebrew(); if (cia) { strcpy(pasta, "sdmc:/3ds/Shank/"); mkdir("sdmc:/3ds", 0777); mkdir("sdmc:/3ds/Shank", 0777); if (R_SUCCEEDED(romfsInit())) dadosDe = "romfs:/"; else rt_diz("AVISO: nao abriu os dados do CIA\n"); } tipoV = cia ? "CIA" : "3dsx"; }   // instalado: dados dentro do titulo; progresso e registro continuam no cartao, na mesma pasta
  for (i = 0; i < 10; i++) abertos[i / 5][i % 5].fd = -1; tk0 = svcGetSystemTick(); { bool n = false; APT_CheckNew3DS(&n); novo3ds = n; } osSetSpeedupEnable(true); APT_SetAppCpuTimeLimit(30);
  rt_diz("\n--- Shank 3DS 1.1 (%s) ---\n%s; memoria %d KB, de video %d KB\n", tipoV, novo3ds ? "New 3DS" : "3DS antigo", (int)(envGetHeapSize() / 1024), (int)(linearSpaceFree() / 1024));
  prepara_video(); videoOk = 1; filme_inicia(); rt_inicia(); rt_fracos = tela_fracos; sorte_s = us_agora() | 1; if (!tela_inicia()) js_fatal("falta dados/imagens.pak"); letrasOk = 1; baixo_pinta(); { int k; for (k = 0; k < 2; k++) { abre_quadro(); aviso("SHANK", 130); fecha_quadro(); } }
#ifdef TESTE
  { char q[320]; int d; snprintf(q, sizeof q, "%steste.txt", pasta); d = open(q, O_RDONLY); if (d >= 0) { read(d, rot, sizeof rot - 1); close(d); } sorte_s = 12345; }
#endif
  T_("imagens"); js_try = 0; if (setjmp(js_buf[js_try++])) { V m = obj_le(js_erro, atomo_c("message")); rt_diz("ERRO ao arrancar: %s\n", TAG(m) == T_STR ? STR(m)->s : "?"); js_fatal("arranque"); }
  cen_inicia(); T_("cenario"); som_inicia(); T_("som"); carga_inicia(); tL = us_agora(); jogo_inicia(); js_try = 0; le_diz("no arranque"); { int n; V *r = tela_raizes(&n); mem_limpa(1, r, n); } rt_diz("arranque: %d ms, objetos %d KB, video livre %d KB\n", (int)((us_agora() - tL) / 1000), (int)(mem_viva / 1024), (int)(linearSpaceFree() / 1024));
  nova_thread(thread_vigia, 0x4000, 0x20); tL = us_agora(); while (!fim) {
    uint32_t t0 = us_agora(), t1, usCpu, usLimpa; abre_quadro(); js_try = 0; if (!setjmp(js_buf[js_try++])) chamav(tela_inicioF, UNDEF, 0, NULL); else { V m = obj_le(js_erro, atomo_c("message")); const char *s = TAG(m) == T_STR ? STR(m)->s : "?"; if (strncmp(erroA, s, 40)) { static char ea[80]; strncpy(ea, s, 79); erroA = ea; rt_diz("ERRO: %s\n", s); } }
    js_try = 0; t1 = us_agora(); tJ += t1 - t0; if (cen_t0) { cen_tDes += t1 - cen_t0; cen_t0 = 0; } { extern int cen_ultimas; extern void cen_conta(void); cen_conta(); cen_ultimas = cen_faltam; } fecha_lista(); usCpu = us_agora() - t0; envia();
#ifdef TESTE
    foto();
#endif
    if (baixoPede) { baixoPede = 0; baixo_pinta(); } qL++; usLimpa = us_agora(); limpa(&ngc, &gcMs); usLimpa = us_agora() - usLimpa; if (usCpu > 400000) { rt_diz("quadro longo: %d ms\n", (int)(usCpu / 1000)); le_diz("ate aqui"); } if (usCpu + usLimpa > pior) pior = usCpu + usLimpa;
    if (us_agora() - tL > TEMPO_REG) { uint32_t d = us_agora() - tL; int fps = (int)(qL * 10000000ull / d), g = (int)(gpuMs / qL * 10); registra("%d.%d fps | jogo %d.%d ms (desenho %d.%d: cenario %d.%d figuras %d.%d barras %d.%d efeitos %d.%d), espera %d.%d ms, placa %d.%d ms, pior %d ms | limpezas %d (%d.%d ms) | figuras %d trocas %d | %s\n", fps / 10, fps % 10, (int)(tJ / qL / 1000), (int)(tJ / qL / 100 % 10), (int)(cen_tDes / qL / 1000), (int)(cen_tDes / qL / 100 % 10), CR(0), CR(1), CR(2), CR(3), (int)(usVideo / qL / 1000), (int)(usVideo / qL / 100 % 10), g / 10, g % 10, (int)(pior / 1000), ngc, (int)(gcMs / 1000), (int)(gcMs / 100 % 10), nQuad / (int)qL, nTroca / (int)qL, cen_estado()); tL = us_agora(); qL = tJ = pior = usVideo = 0; gpuMs = 0; cen_tDes = 0; memset(crono_t, 0, sizeof crono_t); memset(crono_n, 0, sizeof crono_n); ngc = gcMs = nQuad = nTroca = 0; }
  }
  sai(); return 0;
}
