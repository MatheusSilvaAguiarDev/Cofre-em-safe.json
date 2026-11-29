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
/* hash: djb2, de Dan Bernstein. */
static size_t hash(const char *chave){
    size_t h = 5381;
    unsigned char c;
    while ((c = (unsigned char)*chave++))
    {
        h = ((h << 5) + h) + c;
    }

    return h;
}

static size_t indice(const Dict *d, const char *chave){
    return hash(chave) % d->m;

}

static int dict_redimensionar(Dict *d, size_t nova_capacidade)
{
    No **novos_baldes = malloc(nova_capacidade * sizeof(No*));
    if (novos_baldes == NULL) {
        return -1;
    }

    for (size_t i = 0; i < nova_capacidade; i++) {
        novos_baldes[i] = NULL;
    }


    for (size_t i = 0; i < d->m; i++) {
        No *no = d->baldes[i];
        while (no != NULL) {
            No *prox = no->prox;
            size_t novo_indice = hash(no->chave) % nova_capacidade;
            no->prox = novos_baldes[novo_indice];
            novos_baldes[novo_indice] = no;
            no = prox;
        }
    }

    free(d->baldes);
    d->baldes = novos_baldes;
    d->m = nova_capacidade;

    return 0;
}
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
        return NULL;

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

        while ( no != NULL)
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
/*função auxiliar para substituir o 'strdup'*/ 
/*seguindo conselho da IA para não vazar memória*/
static char *copiar_string(const char *s)
{
    if (s == NULL)
        return NULL;

    char *copia = malloc(strlen(s) + 1);

    if (copia == NULL)
        return NULL;

    strcpy(copia, s);

    return copia;
}

int dict_inserir(Dict *d, const char *chave, const Entrada *e)
{
    size_t i = indice(d, chave);
    No *atual = d->baldes[i];

    while (atual != NULL) {

        if (strcmp(atual->chave, chave) == 0) {

            char *novo_valor =
                e->valor ? copiar_string(e->valor) : NULL;

            char *novo_sal =
                e->sal ? copiar_string(e->sal) : NULL;

            char *novo_nonce =
                e->nonce ? copiar_string(e->nonce) : NULL;

            if ((e->valor && novo_valor == NULL) ||
                (e->sal   && novo_sal   == NULL) ||
                (e->nonce && novo_nonce == NULL))
            {
                free(novo_valor);
                free(novo_sal);
                free(novo_nonce);
                return -1;
            }

            free(atual->entrada.valor);
            free(atual->entrada.sal);
            free(atual->entrada.nonce);

            atual->entrada.safe = e->safe;
            atual->entrada.valor = novo_valor;
            atual->entrada.sal = novo_sal;
            atual->entrada.nonce = novo_nonce;

            return 0;
        }

        atual = atual->prox;
    }

    No *novo = malloc(sizeof(No));

    if (novo == NULL)
        return -1;

    novo->chave = NULL;
    novo->entrada.valor = NULL;
    novo->entrada.sal = NULL;
    novo->entrada.nonce = NULL;
    novo->prox = NULL;

    novo->chave = copiar_string(chave);

    if (novo->chave == NULL) {
        free(novo);
        return -1;
    }

    novo->entrada.safe = e->safe;

    novo->entrada.valor =
        e->valor ? copiar_string(e->valor) : NULL;

    novo->entrada.sal =
        e->sal ? copiar_string(e->sal) : NULL;

    novo->entrada.nonce =
        e->nonce ? copiar_string(e->nonce) : NULL;

    if ((e->valor && novo->entrada.valor == NULL) ||
        (e->sal   && novo->entrada.sal   == NULL) ||
        (e->nonce && novo->entrada.nonce == NULL))
    {
        free(novo->chave);
        free(novo->entrada.valor);
        free(novo->entrada.sal);
        free(novo->entrada.nonce);
        free(novo);

        return -1;
    }

    novo->prox = d->baldes[i];
    d->baldes[i] = novo;

    d->n++;

    if (dict_carga(d) > 1.0) {
        dict_redimensionar(d, d->m * 2);
    }
    return 1;
}

const Entrada *dict_buscar(const Dict *d, const char *chave) {
   
    size_t i = indice(d, chave);
    No *atual = d->baldes[i];

    while (atual != NULL)
    {
        if(strcmp(atual->chave, chave) == 0){
            return &atual->entrada;
        }
        atual = atual->prox;
    }
    return NULL;
}

int dict_remover(Dict *d, const char *chave) {

    size_t i = indice(d, chave);
    No *atual = d->baldes[i];
    No *anterior = NULL;

    while (atual != NULL)
    {
        if(strcmp(atual->chave, chave) == 0){
            if(anterior == NULL){
                d->baldes[i] = atual->prox;
            }else{
                anterior->prox = atual->prox;
            }

            free(atual->chave);

            free(atual->entrada.valor);
            free(atual->entrada.sal);
            free(atual->entrada.nonce);

            free(atual);

            d->n--;
            return 1; 
        }
        anterior = atual;
        atual = atual->prox;
    }
    return 0;
}

size_t dict_tamanho(const Dict *d) {

    return d->n;  

}

double dict_carga(const Dict *d) {

    return (double) d->n / d->m;
}

void dict_percorrer(const Dict *d,
    void (*visitar)(const char *chave,const Entrada *e, void *ctx),
    void *ctx) {

    for (size_t i = 0; i < d->m; i++) {

        No *atual = d->baldes[i];

        while (atual != NULL) {

            visitar(atual->chave,
                     &atual->entrada,
                     ctx);

            atual = atual->prox;
        }
    }
}
