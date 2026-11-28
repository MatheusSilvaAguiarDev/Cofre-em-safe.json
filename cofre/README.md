# Cofre: trabalho final de IMD0029

Estrutura de Dados Básicas I · IMD/UFRN · 2026.2 · Prof. Alexandre Varella

O cofre em `safe.json`: um programa em C que guarda pares chave e valor num arquivo JSON, sobre um dicionário (tabela hash) feito pelo grupo, com entradas opcionalmente cifradas por senha (Argon2id e XChaCha20-Poly1305, via Monocypher).

Este repositório reúne o enunciado, o material de apoio e o repositório inicial que os grupos recebem.

> **Aviso: fins didáticos.** Este código foi feito para ensinar tabelas hash, arquivos e o uso correto de uma biblioteca de criptografia numa disciplina de graduação. Ele não foi auditado e não deve ser usado como gerenciador de senhas nem como ferramenta de uso frequente para guardar dados reais. O `safe.json` deixa as chaves e o tamanho de cada valor visíveis a quem abre o arquivo, e cada operação regrava o arquivo inteiro. Para uso real, prefira uma ferramenta mantida e revisada, como um gerenciador de senhas estabelecido.

## Como o repositório está distribuído

| Caminho | O que é |
|---|---|
| [`enunciado.html`](enunciado.html) | o enunciado completo: as três etapas, o formato do `safe.json`, os códigos de saída, os testes por etapa e o relatório |
| [`apoio.html`](apoio.html) | o material de apoio: o repositório etapa por etapa, arquivos em C, JSON à mão, hexadecimal, senha sem eco, `getrandom`, cifrar com o Monocypher, o Makefile e os erros mais comuns |
| [`app/`](app/) | o repositório inicial entregue aos grupos, autocontido, com o próprio [`README.md`](app/README.md) |

### Dentro de `app/`

```
app/
├── README.md          guia do aluno: etapas, testes, regras e entrega
├── Makefile           make, make etapa1|etapa2|etapa3, make testes, SAN=1, make clean
├── dict.h             contrato do TAD dicionário (não muda)
├── dict.c             a tabela hash do grupo (etapa 1)
├── arquivo.h/.c       ler e gravar o safe.json (etapa 2)
├── segredo.h/.c       senha, Argon2id e XChaCha20-Poly1305 (etapa 3)
├── cofre.c            o main: argumentos, operação, saída (etapas 2 e 3)
├── monocypher/        Monocypher 4.0.2, compilado junto (não muda)
├── testes/            testes das três etapas (não mudam)
│   ├── teste_dict.c   etapa 1, usa só o dict.h
│   ├── etapa2.sh      etapa 2, entradas comuns
│   ├── etapa3.sh      etapa 3, entradas seguras
│   ├── comum.sh       funções usadas pelos dois scripts
│   ├── esperadas/     saídas esperadas das etapas 2 e 3
│   └── dados/         safe_exemplo.json, o exemplo do enunciado
└── apoio/             os trechos de código do apoio.html, para copiar e adaptar
```

Os esqueletos (`dict.c`, `arquivo.c`, `segredo.c`, `cofre.c`) só têm as assinaturas e `TODO`: nenhuma lógica vem pronta, então `make testes` só passa depois que o grupo implementa as etapas. Os detalhes de cada etapa, as regras e o que entregar estão em [`app/README.md`](app/README.md), e não se repetem aqui.

### Materiais citados que não estão aqui

O `app/README.md` e o `apoio.html` citam `enunciado.pdf`, `algoritmos_hash.html` e `cenarios.html`. Eles são distribuídos à parte: o PDF é gerado a partir de `enunciado.html` e as outras duas páginas são o material sobre funções hash e tratamento de colisões.

## Uso rápido

Roda no Linux, com `gcc` e `make` (`sudo apt install build-essential` no Ubuntu ou no Debian). Não há outra dependência.

```bash
cd app
make                 # compila ./cofre
make testes          # etapas 1, 2 e 3, nesta ordem
make testes SAN=1    # o mesmo, com o sanitizer
make clean           # apaga executáveis, safe.json e saídas dos testes
```

## Distribuir para os grupos

O que vai para os grupos é o conteúdo de `app/`, junto com as páginas do enunciado e do apoio. Rode `make clean` em `app/` antes de compactar, para não levar executáveis nem `safe.json`.
