#ifndef N3DS_H_
#define N3DS_H_
#include <3ds.h>
#include "rt.h"
#include "plat.h"
extern volatile int fim; extern volatile uint32_t quadroN; extern Thread carregador; extern char pasta[256]; extern int nQuad, nTroca, novo3ds;
#define BARRA() __sync_synchronize()   // o 3DS tem varios nucleos: o que um escreve tem de chegar ao outro antes do aviso
#define DORME(us) svcSleepThread((s64)(us) * 1000)
#define CABT 128   // cabecalho das texturas: "T3DS" e o formato
void rastro(const char *s);
uint32_t us_agora(void); void arena_zera(void); void guarda_passo(void); void som_inicia(void); void som_fecha(void); void carga_inicia(void); int som_carga(void); int cen_carga(void); void cen_inicia(void); void filme_inicia(void); void registra(const char *, ...); const char *cen_estado(void); void baixo_pinta(void);
Thread nova_thread(void (*f)(void *), size_t pilha, int prio);
// desenho: usado pelo cenario, que ja junta os pedacos por pagina
void g_pagina(const uint8_t *tex, int fmt, int lado, int opaca, float alfa); int g_pedaco(float u, float v, float w, float h, float x0, float y0, float x1, float y1);
#endif
