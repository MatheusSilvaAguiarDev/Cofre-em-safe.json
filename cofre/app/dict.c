/* dict.c: a tabela hash do grupo (etapa 1).
 *
 * Implemente aqui todas as funções de dict.h. Escolha a função hash e o
 * tratamento de colisões (encadeamento ou endereçamento aberto) com a
 * ajuda de algoritmos_hash.html e cenarios.html, e justifique no
 * RELATORIO.md. Teste com:  make etapa1   (ou make etapa1 SAN=1)
 */
#include "dict.h"

#include <stdlib.h>
#include <string.h>

struct Dict {
    /* TODO: os campos da tabela (os baldes, n, m, ...) */
    size_t n;
};

/* TODO: a função hash, que lê os bytes da chave. */

Dict *dict_criar(size_t capacidade) {
    (void)capacidade;
    return NULL;                               /* TODO */
}

void dict_destruir(Dict *d) {
    (void)d;                                   /* TODO */
}

int dict_inserir(Dict *d, const char *chave, const Entrada *e) {
    (void)d; (void)chave; (void)e;
    return -1;                                 /* TODO */
}

const Entrada *dict_buscar(const Dict *d, const char *chave) {
    (void)d; (void)chave;
    return NULL;                               /* TODO */
}

int dict_remover(Dict *d, const char *chave) {
    (void)d; (void)chave;
    return 0;                                  /* TODO */
}

size_t dict_tamanho(const Dict *d) {
    (void)d;
    return 0;                                  /* TODO */
}

double dict_carga(const Dict *d) {
    (void)d;
    return 0.0;                                /* TODO */
}

void dict_percorrer(const Dict *d,
                    void (*visitar)(const char *chave,
                                    const Entrada *e, void *ctx),
                    void *ctx) {
    (void)d; (void)visitar; (void)ctx;         /* TODO */
}
