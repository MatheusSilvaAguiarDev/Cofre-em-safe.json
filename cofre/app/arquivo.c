/* arquivo.c: leitor e escritor do safe.json (etapa 2).
 *
 * Parser enxuto para o subconjunto de JSON do enunciado: espaços e quebras
 * livres, ordem livre dos campos, apenas \" e \\ como escapes. Entradas
 * seguras são lidas e gravadas de volta intactas (sal, nonce e valor em
 * hex), sem que este módulo saiba decifrar.
 */
#include "arquivo.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *p;
} Parser;

static void pular_espacos(Parser *ps) {
    while (*ps->p == ' ' || *ps->p == '\t'
           || *ps->p == '\n' || *ps->p == '\r') {
        ps->p++;
    }
}

/* hex com tamanho exato (esperado != 0) ou apenas mínimo/minimo par. */
static int eh_hex(const char *s, size_t esperado, size_t minimo) {
    size_t n = strlen(s);
    if (n == 0 || n % 2 != 0 || n < minimo) return 0;
    if (esperado != 0 && n != esperado) return 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')
              || (c >= 'A' && c <= 'F'))) {
            return 0;
        }
    }
    return 1;
}

/* Lê uma string JSON, decodificando \" e \\. O resultado é malloc. */
static int ler_string(Parser *ps, char **out) {
    size_t cap = 16, n = 0;
    char *buf;

    *out = NULL;
    pular_espacos(ps);
    if (*ps->p != '"') return -1;
    ps->p++;

    buf = malloc(cap);
    if (buf == NULL) return -1;

    for (;;) {
        unsigned char c = (unsigned char)*ps->p;
        if (c == '"') {
            ps->p++;
            break;
        }
        if (c == '\0') {
            free(buf);
            return -1;
        }
        if (c == '\\') {
            ps->p++;
            c = (unsigned char)*ps->p;
            if (c != '"' && c != '\\') {
                free(buf);
                return -1;
            }
        } else if (c < 0x20 || c > 0x7e) {
            free(buf);
            return -1;
        }
        ps->p++;

        if (n + 2 > cap) {
            char *maior;
            cap *= 2;
            maior = realloc(buf, cap);
            if (maior == NULL) {
                free(buf);
                return -1;
            }
            buf = maior;
        }
        buf[n++] = (char)c;
    }

    buf[n] = '\0';
    *out = buf;
    return 0;
}

/* Ignora o valor de um campo desconhecido (string, número, objeto etc.). */
static int pular_valor(Parser *ps) {
    int profundidade = 0;

    for (;;) {
        unsigned char c = (unsigned char)*ps->p;
        if (c == '\0') return -1;
        if (c == '"') {
            char *texto;
            if (ler_string(ps, &texto) != 0) return -1;
            free(texto);
            continue;
        }
        if (c == '{' || c == '[') {
            profundidade++;
            ps->p++;
            continue;
        }
        if (c == '}' || c == ']') {
            if (profundidade == 0) return 0;  /* deixa o delimitador ao chamador */
            profundidade--;
            ps->p++;
            continue;
        }
        if (profundidade == 0 && c == ',') return 0;
        ps->p++;
    }
}

static int ler_bool(Parser *ps, int *valor) {
    pular_espacos(ps);
    if (strncmp(ps->p, "true", 4) == 0) {
        ps->p += 4;
        *valor = 1;
        return 0;
    }
    if (strncmp(ps->p, "false", 5) == 0) {
        ps->p += 5;
        *valor = 0;
        return 0;
    }
    return -1;
}

/* Lê o objeto de uma entrada: safe, valor e, se houver, sal e nonce. */
static int ler_entrada(Parser *ps, Entrada *e) {
    char *valor = NULL, *sal = NULL, *nonce = NULL;
    int tem_safe = 0, tem_valor = 0, safe = 0;
    int ok = 0;

    pular_espacos(ps);
    if (*ps->p++ != '{') return -1;
    pular_espacos(ps);

    while (*ps->p != '}') {
        char *campo = NULL;
        if (ler_string(ps, &campo) != 0) goto fim;
        pular_espacos(ps);
        if (*ps->p++ != ':') {
            free(campo);
            goto fim;
        }

        if (strcmp(campo, "safe") == 0) {
            if (tem_safe || ler_bool(ps, &safe) != 0) {
                free(campo);
                goto fim;
            }
            tem_safe = 1;
        } else if (strcmp(campo, "valor") == 0) {
            if (tem_valor || ler_string(ps, &valor) != 0) {
                free(campo);
                goto fim;
            }
            tem_valor = 1;
        } else if (strcmp(campo, "sal") == 0) {
            if (sal != NULL || ler_string(ps, &sal) != 0) {
                free(campo);
                goto fim;
            }
        } else if (strcmp(campo, "nonce") == 0) {
            if (nonce != NULL || ler_string(ps, &nonce) != 0) {
                free(campo);
                goto fim;
            }
        } else if (pular_valor(ps) != 0) {
            free(campo);
            goto fim;
        }
        free(campo);

        pular_espacos(ps);
        if (*ps->p == ',') {
            ps->p++;
            pular_espacos(ps);
            continue;
        }
        if (*ps->p == '}') break;
        goto fim;
    }
    ps->p++;  /* o '}' */

    if (!tem_safe || !tem_valor) goto fim;
    if (sal != NULL && !eh_hex(sal, 32, 32)) goto fim;
    if (nonce != NULL && !eh_hex(nonce, 48, 48)) goto fim;
    if (safe && !eh_hex(valor, 0, 32)) goto fim;

    e->safe = safe;
    e->valor = valor;
    e->sal = sal;
    e->nonce = nonce;
    valor = sal = nonce = NULL;
    ok = 1;

fim:
    free(valor);
    free(sal);
    free(nonce);
    return ok ? 0 : -1;
}

int arquivo_carregar(const char *nome, Dict *d) {
    FILE *f;
    char *buf;
    size_t cap = 4096, n = 0;
    Parser ps;
    int ok = 0;

    f = fopen(nome, "rb");
    if (f == NULL) {
        if (errno == ENOENT) return 0;   /* sem safe.json: cofre vazio */
        return -1;
    }

    buf = malloc(cap);
    if (buf == NULL) {
        fclose(f);
        return -1;
    }
    for (;;) {
        size_t lido;
        if (n == cap) {
            char *maior;
            cap *= 2;
            maior = realloc(buf, cap);
            if (maior == NULL) {
                free(buf);
                fclose(f);
                return -1;
            }
            buf = maior;
        }
        lido = fread(buf + n, 1, cap - n, f);
        n += lido;
        if (lido == 0) {
            if (ferror(f)) {
                free(buf);
                fclose(f);
                return -1;
            }
            break;
        }
    }
    fclose(f);
    buf[n] = '\0';

    ps.p = buf;
    pular_espacos(&ps);
    if (*ps.p++ != '{') goto fim;
    pular_espacos(&ps);

    if (*ps.p == '}') {
        ps.p++;
    } else {
        for (;;) {
            char *chave = NULL;
            Entrada e;
            if (ler_string(&ps, &chave) != 0) goto fim;
            pular_espacos(&ps);
            if (*ps.p++ != ':') {
                free(chave);
                goto fim;
            }
            if (ler_entrada(&ps, &e) != 0) {
                free(chave);
                goto fim;
            }
            if (dict_inserir(d, chave, &e) < 0) {
                free(chave);
                free(e.valor);
                free(e.sal);
                free(e.nonce);
                goto fim;
            }
            free(chave);
            free(e.valor);
            free(e.sal);
            free(e.nonce);

            pular_espacos(&ps);
            if (*ps.p == ',') {
                ps.p++;
                pular_espacos(&ps);
                continue;
            }
            if (*ps.p == '}') {
                ps.p++;
                break;
            }
            goto fim;
        }
    }

    pular_espacos(&ps);
    if (*ps.p != '\0') goto fim;   /* sobrou lixo depois do objeto */
    ok = 1;

fim:
    free(buf);
    return ok ? 0 : -1;
}

/* ------------------------------------------------------------------ */

static int escrever_string(FILE *f, const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    if (fputc('"', f) == EOF) return -1;
    while (*p != '\0') {
        if ((*p == '"' || *p == '\\') && fputc('\\', f) == EOF) return -1;
        if (fputc(*p, f) == EOF) return -1;
        p++;
    }
    return fputc('"', f) == EOF ? -1 : 0;
}

typedef struct {
    FILE *f;
    int primeiro;
    int erro;
} SalvarCtx;

static void salvar_entrada(const char *chave, const Entrada *e, void *ctx) {
    SalvarCtx *c = ctx;
    if (c->erro) return;

    if (fprintf(c->f, "%s  ", c->primeiro ? "" : ",\n") < 0) goto falha;
    c->primeiro = 0;
    if (escrever_string(c->f, chave) != 0) goto falha;
    if (fprintf(c->f, ": {\n    \"safe\": %s,\n",
                e->safe ? "true" : "false") < 0) goto falha;

    if (e->safe) {
        if (fprintf(c->f, "    \"sal\": ") < 0) goto falha;
        if (escrever_string(c->f, e->sal != NULL ? e->sal : "") != 0) goto falha;
        if (fprintf(c->f, ",\n    \"nonce\": ") < 0) goto falha;
        if (escrever_string(c->f, e->nonce != NULL ? e->nonce : "") != 0) goto falha;
        if (fprintf(c->f, ",\n    \"valor\": ") < 0) goto falha;
    } else {
        if (fprintf(c->f, "    \"valor\": ") < 0) goto falha;
    }
    if (escrever_string(c->f, e->valor != NULL ? e->valor : "") != 0) goto falha;
    if (fprintf(c->f, "\n  }") < 0) goto falha;
    return;

falha:
    c->erro = 1;
}

int arquivo_salvar(const char *nome, const Dict *d) {
    size_t tam = strlen(nome) + 5;   /* ".tmp" + '\0' */
    char *tmp = malloc(tam);
    FILE *f;
    SalvarCtx ctx;

    if (tmp == NULL) return -1;
    snprintf(tmp, tam, "%s.tmp", nome);

    f = fopen(tmp, "w");
    if (f == NULL) {
        free(tmp);
        return -1;
    }

    ctx.f = f;
    ctx.primeiro = 1;
    ctx.erro = 0;

    if (fprintf(f, "{") < 0) ctx.erro = 1;
    if (dict_tamanho(d) > 0) {
        if (fputc('\n', f) == EOF) ctx.erro = 1;
        dict_percorrer(d, salvar_entrada, &ctx);
        if (fputc('\n', f) == EOF) ctx.erro = 1;
    }
    if (fprintf(f, "}\n") < 0) ctx.erro = 1;
    if (fclose(f) != 0) ctx.erro = 1;

    if (ctx.erro || rename(tmp, nome) != 0) {
        remove(tmp);
        free(tmp);
        return -1;
    }
    free(tmp);
    return 0;
}
