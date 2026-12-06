/* cofre.c: o programa (etapas 2 e 3).
 *
 *   ./cofre --get CHAVE
 *   ./cofre --add [--safe] CHAVE VALOR
 *   ./cofre --set CHAVE VALOR
 *   ./cofre --remove CHAVE
 *
 * Na saída padrão, só a resposta: o valor no --get, a chave nos outros.
 * O "senha: " e as mensagens de erro vão para a saída de erro.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "dict.h"
#include "monocypher.h"
#include "segredo.h"

#define ARQUIVO "safe.json"

enum {
    OK           = 0,   /* deu certo                                  */
    ERRO_USO     = 1,   /* operação desconhecida, argumentos errados  */
    ERRO_CHAVE   = 2,   /* --add de chave que existe; demais, ausente */
    ERRO_SENHA   = 3,   /* senha incorreta ou entrada adulterada      */
    ERRO_ARQUIVO = 4    /* safe.json fora do formato                  */
};

typedef enum { OP_GET, OP_ADD, OP_SET, OP_REMOVE } Operacao;

/* Interpreta argv. Devolve 0 se a linha de comando está válida, -1 se não. */
static int interpretar(int argc, char **argv, Operacao *op, int *safe,
                       const char **chave, const char **valor) {
    *safe = 0;
    *valor = NULL;

    if (argc >= 3 && strcmp(argv[1], "--get") == 0) {
        if (argc != 3) return -1;
        *op = OP_GET;
        *chave = argv[2];
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "--remove") == 0) {
        if (argc != 3) return -1;
        *op = OP_REMOVE;
        *chave = argv[2];
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "--set") == 0) {
        if (argc != 4) return -1;
        *op = OP_SET;
        *chave = argv[2];
        *valor = argv[3];
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "--add") == 0) {
        if (argc == 4 && strcmp(argv[2], "--safe") != 0) {
            *op = OP_ADD;
            *chave = argv[2];
            *valor = argv[3];
            return 0;
        }
        if (argc == 5 && strcmp(argv[2], "--safe") == 0) {
            *op = OP_ADD;
            *safe = 1;
            *chave = argv[3];
            *valor = argv[4];
            return 0;
        }
    }
    return -1;
}

int main(int argc, char **argv) {
    Operacao op = OP_GET;
    int pedir_safe = 0, seguro = 0, tem_senha = 0, codigo = OK;
    const char *chave = NULL, *valor = NULL;
    const Entrada *atual;
    Dict *d;
    char senha[SEGREDO_MAX_SENHA];
    Entrada nova = { 0, NULL, NULL, NULL };
    char *claro = NULL;

    if (interpretar(argc, argv, &op, &pedir_safe, &chave, &valor) != 0) {
        fprintf(stderr, "cofre: argumentos inválidos\n");
        return ERRO_USO;
    }

    d = dict_criar(8);
    if (d == NULL) {
        fprintf(stderr, "cofre: sem memória\n");
        return ERRO_USO;
    }
    if (arquivo_carregar(ARQUIVO, d) != 0) {
        fprintf(stderr, "cofre: %s fora do formato\n", ARQUIVO);
        dict_destruir(d);
        return ERRO_ARQUIVO;
    }

    atual = dict_buscar(d, chave);
    if ((op == OP_ADD && atual != NULL) || (op != OP_ADD && atual == NULL)) {
        fprintf(stderr, "cofre: chave %s\n",
                op == OP_ADD ? "repetida" : "ausente");
        dict_destruir(d);
        return ERRO_CHAVE;
    }
    /* --add de chave repetida falha antes de pedir qualquer senha. */
    seguro = (op == OP_ADD) ? pedir_safe : atual->safe;

    if (seguro) {
        if (segredo_ler_senha(senha, sizeof senha) != 0) {
            codigo = ERRO_SENHA;
            goto fim;
        }
        tem_senha = 1;

        if (op == OP_ADD) {
            if (segredo_cifrar(senha, chave, valor, &nova) != 0) {
                codigo = ERRO_SENHA;
                goto fim;
            }
        } else {
            /* Confere a tag antes de ler, trocar ou apagar a entrada. */
            claro = segredo_decifrar(senha, chave, atual);
            if (claro == NULL) {
                codigo = ERRO_SENHA;
                goto fim;
            }
            if (op == OP_SET
                && segredo_cifrar(senha, chave, valor, &nova) != 0) {
                codigo = ERRO_SENHA;
                goto fim;
            }
        }
    }

    if (op == OP_ADD || op == OP_SET) {
        Entrada e;
        if (nova.valor != NULL) {
            /* entrada cifrada (etapa 3): e aponta para os mesmos buffers
               de nova. dict_inserir copia o conteúdo; nova continua dona
               dos buffers originais e os libera em "fim". */
            e = nova;
        } else {
            e.safe = 0;
            e.valor = (char *)valor;
            e.sal = NULL;
            e.nonce = NULL;
        }
        if (dict_inserir(d, chave, &e) < 0) {
            codigo = ERRO_USO;
            goto fim;
        }
    } else if (op == OP_REMOVE) {
        dict_remover(d, chave);
    }

    if (op != OP_GET && arquivo_salvar(ARQUIVO, d) != 0) {
        fprintf(stderr, "cofre: falha ao gravar %s\n", ARQUIVO);
        codigo = ERRO_ARQUIVO;
        goto fim;
    }

    if (op == OP_GET) {
        printf("%s\n", seguro ? claro : atual->valor);
    } else {
        printf("%s\n", chave);
    }

fim:
    if (claro != NULL) {
        crypto_wipe(claro, strlen(claro));
        free(claro);
    }
    if (tem_senha) crypto_wipe(senha, sizeof senha);
    free(nova.valor);
    free(nova.sal);
    free(nova.nonce);
    dict_destruir(d);
    return codigo;
}