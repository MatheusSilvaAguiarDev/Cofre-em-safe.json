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

typedef struct No{
    char *chave;
    Entrada entrada;
    struct No *prox;
}No;

struct Dict {

    size_t n;
    size_t m;
    No **baldes;
};

/* TODO: a função hash, que lê os bytes da chave. */

Dict *dict_criar(size_t capacidade) {
    Dict *d = malloc(sizeof(Dict));
    if(d == NULL)
        return NULL; 

    if(capacidade == 0)
        capacidade = 4;
    
    d->n = 0;
    d->m = capacidade;
    
    d->baldes = malloc(d->m * sizeof(No*));
    
    if(d->baldes == NULL){
        free(d);
        return NULL/* TODO */
    }

    for (size_t i = 0; i < d-> m; i++)
        d->baldes[i] = NULL;

    return d;
}

void dict_destruir(Dict *d) {
    if(d == NULL)
        return;
    
    for (size_t i = 0; i < d->m;i++)
    {
        No *no = d->baldes[i];

        while ( no != Null)
        {
            No *prox = no ->prox;
            free(no ->chave);

            free(no ->entrada.valor);
            free(no ->entrada.sal);
            free(no ->entrada.nonce);

            free(no);

            no = prox;
        }
    }
    free(d->baldes);
    free(d);    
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

    return d->n;                              
}

double dict_carga(const Dict *d) {

    return (double) d->n / d->m;
    
}

void dict_percorrer(const Dict *d,
                    void (*visitar)(const char *chave,
                                    const Entrada *e, void *ctx),
                    void *ctx) {
    (void)d; (void)visitar; (void)ctx;         /* TODO */
}
