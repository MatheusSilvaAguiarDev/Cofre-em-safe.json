/* segredo.c: senha, Argon2id e XChaCha20-Poly1305 (etapa 3).
 *
 * Use o Monocypher (monocypher/monocypher.h): crypto_argon2,
 * crypto_aead_lock, crypto_aead_unlock e crypto_wipe. Os parâmetros do
 * Argon2id estão no enunciado. Peças prontas para adaptar em
 * apoio/senha.c, apoio/aleatorio.c, apoio/cripto.c e
 * apoio/exemplos_mono.c. Teste com:  make etapa3
 */
#define _DEFAULT_SOURCE        /* getrandom, termios e isatty */
#include "segredo.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <termios.h>
#include <unistd.h>

#include "monocypher.h"

#define TAM_SAL   16
#define TAM_NONCE 24
#define TAM_TAG   16

/* ---------- senha, sem eco ---------- */

int segredo_ler_senha(char *senha, size_t tam) {
    fputs("senha: ", stderr);
    fflush(stderr);

    struct termios antes, sem_eco;
    int tty = isatty(STDIN_FILENO)
              && tcgetattr(STDIN_FILENO, &antes) == 0;
    if (tty) {
        sem_eco = antes;
        sem_eco.c_lflag &= ~(tcflag_t)ECHO;
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &sem_eco);
    }

    char *ok = fgets(senha, (int)tam, stdin);

    if (tty) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &antes);
        fputc('\n', stderr);
    }
    if (ok == NULL) return -1;

    senha[strcspn(senha, "\n")] = '\0';
    return 0;
}

/* ---------- bytes aleatórios do kernel ---------- */

static int bytes_aleatorios(uint8_t *buf, size_t n) {
    size_t lidos = 0;
    while (lidos < n) {
        ssize_t r = getrandom(buf + lidos, n - lidos, 0);
        if (r < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        lidos += (size_t)r;
    }
    return 0;
}

/* ---------- hexadecimal ---------- */

static void para_hex(const uint8_t *b, size_t n, char *saida) {
    static const char dig[] = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) {
        saida[2 * i]     = dig[b[i] >> 4];
        saida[2 * i + 1] = dig[b[i] & 0x0f];
    }
    saida[2 * n] = '\0';
}

static int valor_hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

/* Lê exatamente n bytes de s (2n dígitos hex minúsculos); 0 ok, -1 erro. */
static int de_hex(const char *s, uint8_t *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int alto = valor_hex(s[2 * i]);
        int baixo = alto < 0 ? -1 : valor_hex(s[2 * i + 1]);
        if (baixo < 0) return -1;
        b[i] = (uint8_t)(alto << 4 | baixo);
    }
    return s[2 * n] == '\0' ? 0 : -1;
}

/* ---------- Argon2id ---------- */

/* Senha + sal de 16 bytes -> chave de 32 bytes. 0 ok, -1 sem memória. */
static int derivar_chave(const char *senha, const uint8_t sal[TAM_SAL],
                         uint8_t chave[32]) {
    crypto_argon2_config cfg = {
        .algorithm = CRYPTO_ARGON2_ID,
        .nb_blocks = 19456,     /* 19 MiB, em blocos de 1 KiB */
        .nb_passes = 2,
        .nb_lanes  = 1,
    };
    crypto_argon2_inputs ent = {
        .pass      = (const uint8_t *)senha,
        .pass_size = (uint32_t)strlen(senha),
        .salt      = sal,
        .salt_size = TAM_SAL,
    };

    void *area = malloc((size_t)cfg.nb_blocks * 1024);  /* 19 MiB: no heap */
    if (area == NULL) return -1;

    crypto_argon2(chave, 32, area, cfg, ent, crypto_argon2_no_extras);
    crypto_wipe(area, (size_t)cfg.nb_blocks * 1024);
    free(area);
    return 0;
}

/* ---------- cifrar / decifrar a entrada ---------- */

int segredo_cifrar(const char *senha, const char *chave,
                   const char *claro, Entrada *e) {
    size_t n = strlen(claro);

    uint8_t sal[TAM_SAL], nonce[TAM_NONCE], k[32];
    uint8_t *cif = malloc(n + TAM_TAG);
    char *sal_hex   = malloc(2 * TAM_SAL + 1);
    char *nonce_hex = malloc(2 * TAM_NONCE + 1);
    char *valor_hex_s = malloc(2 * (n + TAM_TAG) + 1);

    if (cif == NULL || sal_hex == NULL || nonce_hex == NULL
        || valor_hex_s == NULL) {
        free(cif); free(sal_hex); free(nonce_hex); free(valor_hex_s);
        return -1;
    }

    if (bytes_aleatorios(sal, TAM_SAL) != 0
        || bytes_aleatorios(nonce, TAM_NONCE) != 0
        || derivar_chave(senha, sal, k) != 0) {
        free(cif); free(sal_hex); free(nonce_hex); free(valor_hex_s);
        return -1;
    }

    /* a tag vai logo depois do cifrado, em cif + n */
    crypto_aead_lock(cif, cif + n, k, nonce,
                     (const uint8_t *)chave, strlen(chave),
                     (const uint8_t *)claro, n);
    crypto_wipe(k, sizeof k);

    para_hex(sal, TAM_SAL, sal_hex);
    para_hex(nonce, TAM_NONCE, nonce_hex);
    para_hex(cif, n + TAM_TAG, valor_hex_s);
    crypto_wipe(cif, n + TAM_TAG);
    free(cif);

    e->safe  = 1;
    e->sal   = sal_hex;
    e->nonce = nonce_hex;
    e->valor = valor_hex_s;
    return 0;
}

char *segredo_decifrar(const char *senha, const char *chave,
                       const Entrada *e) {
    if (e->sal == NULL || e->nonce == NULL || e->valor == NULL)
        return NULL;

    size_t h = strlen(e->valor);
    if (h % 2 != 0 || h < 2 * TAM_TAG) return NULL;
    size_t n = h / 2 - TAM_TAG;      /* bytes de texto em claro */

    uint8_t sal[TAM_SAL], nonce[TAM_NONCE], k[32];
    uint8_t *cif = malloc(n + TAM_TAG);
    char *claro = malloc(n + 1);
    if (cif == NULL || claro == NULL) {
        free(cif); free(claro);
        return NULL;
    }

    if (de_hex(e->sal, sal, TAM_SAL) != 0
        || de_hex(e->nonce, nonce, TAM_NONCE) != 0
        || de_hex(e->valor, cif, n + TAM_TAG) != 0
        || derivar_chave(senha, sal, k) != 0) {
        free(cif); free(claro);
        return NULL;
    }

    int r = crypto_aead_unlock((uint8_t *)claro, cif + n, k, nonce,
                               (const uint8_t *)chave, strlen(chave),
                               cif, n);
    crypto_wipe(k, sizeof k);
    free(cif);

    if (r != 0) {
        crypto_wipe(claro, n + 1);
        free(claro);
        return NULL;
    }

    claro[n] = '\0';
    return claro;
}