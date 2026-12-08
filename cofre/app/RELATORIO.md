# Relatório de Implementação

## Etapa 1 - Tabela Hash (`dict.c`)

### Estrutura Escolhida

O dicionário foi implementado utilizando uma **tabela hash com encadeamento separado** para tratamento de colisões.

Cada posição da tabela (balde) armazena um ponteiro para o primeiro elemento de uma lista encadeada. Quando duas ou mais chaves produzem o mesmo índice, suas entradas são armazenadas na mesma lista.

A estrutura principal contém:

- **n**: quantidade de elementos armazenados;
- **m**: quantidade de baldes;
- **baldes**: vetor de ponteiros para listas encadeadas.

A opção por encadeamento separado simplifica as operações de inserção, busca e remoção, além de evitar o uso de lápides, que seriam necessárias em estratégias de endereçamento aberto.

---

### Função Hash

O grupo utilizou a função hash **djb2**, proposta por **Dan Bernstein**.

A função percorre todos os bytes da chave e calcula sucessivamente:

```text
h = h * 33 + c
```

onde `c` representa cada caractere da chave.

A **djb2** foi escolhida por possuir implementação simples, baixo custo computacional e boa distribuição das chaves em aplicações gerais.

Os experimentos do simulador mostraram comportamento próximo ao da hash uniforme, produzindo poucas colisões e mantendo o número médio de comparações por busca próximo do ideal.

---

### Tratamento de Colisões

As colisões são tratadas por **encadeamento separado**.

Quando duas chaves geram o mesmo índice, ambas permanecem armazenadas no mesmo balde através de uma lista encadeada. As inserções são realizadas no início da lista correspondente.

Essa estratégia facilita a remoção de elementos, pois basta ajustar os ponteiros da lista e liberar o nó removido.

---

### Fator de Carga e Redimensionamento

O fator de carga é calculado por:

```text
α = n / m
```

onde:

- **n** é a quantidade de elementos armazenados;
- **m** é a quantidade de baldes.

O grupo adotou limite de carga igual a **1,0**. Quando o fator de carga ultrapassa esse valor, a tabela dobra sua capacidade.

O crescimento consiste em:

1. Criar um novo vetor de baldes com o dobro da capacidade;
2. Recalcular o índice de cada chave usando o novo valor de `m`;
3. Mover todos os nós para a nova tabela.

Esse processo reduz a quantidade média de colisões e mantém as operações próximas de tempo constante.

---

### Gerenciamento de Memória

O dicionário mantém cópias próprias das chaves e dos campos da estrutura `Entrada` (`valor`, `sal` e `nonce`).

Ao atualizar uma chave existente, os campos antigos são liberados antes da substituição.

Da mesma forma, as operações de remoção e destruição liberam toda a memória associada a cada entrada.

Os testes com **AddressSanitizer (`SAN=1`)** foram utilizados para verificar a inexistência de vazamentos de memória.

---

### Complexidade

Considerando uma distribuição aproximadamente uniforme das chaves:

| Operação      | Caso Médio | Pior Caso |
| ------------- | ---------- | --------- |
| Inserção      | O(1)       | O(n)      |
| Busca         | O(1)       | O(n)      |
| Remoção       | O(1)       | O(n)      |
| Percorrer     | O(n)       | O(n)      |
| Redimensionar | O(n)       | O(n)      |

O pior caso ocorre quando muitas chaves são concentradas em um único balde, formando uma lista encadeada de tamanho proporcional ao número total de elementos armazenados.

---

# Etapa 2

## Arquivos Modificados

- `app/arquivo.c`
- `app/cofre.c`

---

## arquivo.c

### Funcionalidades Implementadas

- Implementado o leitor do `safe.json` com um parser próprio para o JSON definido no enunciado;
- O parser aceita espaços, quebras de linha e ordem livre dos campos;
- Valida campos obrigatórios (`safe` e `valor`);
- Valida o formato hexadecimal de `sal`, `nonce` e do valor cifrado quando `safe = "true"`;
- Entradas seguras são lidas e gravadas novamente sem modificação, sem tentativa de decifração.

### Escrita do Arquivo

Foi implementado o escritor do arquivo que:

- Escapa aspas (`"`) e barras (`\`);
- Renomeia o arquivo temporário para `safe.json` ao final da gravação.

---

## cofre.c

### Funcionalidades Implementadas

Implementação da função `main` com suporte às operações:

```text
--get CHAVE
--add CHAVE VALOR
--add --safe CHAVE VALOR
--set CHAVE VALOR
--remove CHAVE
```

### Validação de Argumentos

- Código `1` para uso incorreto da aplicação.

### Códigos de Saída

| Código | Significado                                                         |
| ------ | ------------------------------------------------------------------- |
| 0      | Sucesso                                                             |
| 1      | Argumentos inválidos                                                |
| 2      | Chave repetida no `--add` ou chave inexistente nas demais operações |
| 4      | Arquivo fora do formato esperado                                    |

### Saída do Programa

- A saída padrão (**stdout**) contém apenas a resposta da operação:
  - valor no `--get`;
  - chave nas demais operações.
- Erros e mensagens de uso são enviados para a saída de erro (**stderr**).

### Fluxo de Execução

1. Interpretar argumentos;
2. Criar o dicionário;
3. Carregar `safe.json` no dicionário;
4. Verificar existência da chave;
5. Executar a operação solicitada;
6. Salvar o arquivo, quando houver alteração;
7. Imprimir o resultado;
8. Liberar toda a memória utilizada.

---

## Decisões de Projeto

### 1. Localização do Parser

O parser foi implementado diretamente em `arquivo.c`, sem a criação de um novo módulo.

### 2. Estratégia de Validação

Foi adotada uma validação moderada:

- Exige os campos obrigatórios `safe` e `valor`;
- Valida `sal` e `nonce` quando presentes;
- Ignora campos desconhecidos.

### 3. Tratamento de Falhas na Escrita

Falhas durante a gravação do arquivo resultam no código de saída: `4`

## Etapa 3

### Arquivos Modificados

- app/segredo.c
- app/cofre.c

### segredo.c

#### Funcionalidades Implementadas

Implementada a leitura de senha sem eco de terminal, usando termios para desligar a flag ECHO quando a entrada padrão é um terminal (isatty); quando a entrada vem de um pipe (como nos testes automatizados), a leitura ocorre diretamente, sem tentativa de alterar o terminal. A linha inteira é lida com fgets e a quebra de linha final é removida com strcspn.

Implementada a derivação de chave com Argon2id (CRYPTO_ARGON2_ID, 19456 blocos de 1 KiB, 2 passadas, 1 faixa), conforme os parâmetros mínimos recomendados pela OWASP. A área de trabalho do Argon2 (19 MiB) é alocada no heap, por não caber na pilha padrão do Linux.

Implementada a cifragem com XChaCha20-Poly1305 (crypto_aead_lock), usando o nome da chave do cofre como dado associado (AEAD): qualquer alteração no nome da chave dentro do safe.json invalida a tag de autenticação na decifragem. Sal (16 bytes) e nonce (24 bytes) são gerados a cada cifragem via getrandom, nunca reaproveitados, inclusive em operações de --set.

Implementada a decifragem com crypto_aead_unlock, que recusa o texto sempre que a tag não confere — por senha incorreta, por renomeação da chave no arquivo ou por qualquer byte alterado no sal, nonce ou valor cifrado. Nesses casos, nenhum dado é escrito em claro e a função devolve NULL.

Todas as conversões entre bytes e o formato hexadecimal usado no safe.json (sal, nonce, valor cifrado + tag) foram implementadas localmente em segredo.c, sem depender de biblioteca externa.

#### Proteção da Senha e da Chave em Memória

A senha nunca é gravada em arquivo, impressa em stdout ou usada em mensagens de depuração. Após a derivação da chave e após o uso de qualquer buffer sensível (chave derivada, área de trabalho do Argon2, texto decifrado em caso de falha), os buffers correspondentes são apagados com crypto_wipe, que zera a memória de um jeito que o compilador não elimina por otimização.

#### De Onde Vêm os Bytes Aleatórios

Sal e nonce são obtidos via getrandom, chamada do kernel Linux que usa a mesma fonte de entropia do /dev/urandom. Não é utilizado rand() em nenhum ponto do código: essa função não é adequada para fins criptográficos, pois sua semente é previsível.

### cofre.c (ajustes na etapa 3)

Durante a integração da etapa 3, dois ajustes foram feitos no fluxo principal, compartilhado entre as etapas 2 e 3:

1. _Validação de argumentos do --add --safe sem valor_: a chamada ./cofre --add --safe CHAVE (sem o valor) estava sendo interpretada como um --add comum, tratando --safe como se fosse a própria chave. Corrigida a condição de parsing para que esse caso retorne corretamente código 1 (uso incorreto).

2. _Vazamento de memória na inserção de entradas cifradas_: ao transferir a entrada cifrada (retornada por segredo_cifrar) para o dicionário, os ponteiros do buffer original eram zerados antes da liberação no fim da execução, fazendo com que free fosse chamado sobre NULL em vez do buffer alocado. Corrigido para que a liberação ocorra sobre os ponteiros originais após dict_inserir copiar o conteúdo. Identificado com AddressSanitizer (SAN=1).

### O Que o safe.json Revela Sem a Senha

Mesmo sem a senha, quem abre o safe.json consegue ver: todas as chaves do cofre (os nomes), quais entradas são seguras ("safe": true) e o tamanho aproximado de cada valor seguro, já que o texto cifrado tem o mesmo tamanho do texto original mais 16 bytes de tag. Não é possível recuperar o valor em si, nem inferir a senha usada, mas o tamanho pode vazar informação (por exemplo, distinguir uma senha curta de uma frase longa). Para reduzir esse vazamento, seria possível acolchoar (pad) os valores para um tamanho fixo antes de cifrar, ao custo de gravar mais bytes no arquivo.

### Custo das Operações da Etapa 3

| Operação                          | Custo                                                                          |
| --------------------------------- | ------------------------------------------------------------------------------ |
| segredo_ler_senha                 | O(k), k = tamanho da senha digitada                                            |
| Derivação de chave (Argon2id)     | custo fixo por chamada (~0,15 s), independente do tamanho da senha ou do valor |
| segredo_cifrar / segredo_decifrar | O(n), n = tamanho do valor, além do custo fixo da derivação de chave           |

Como cada execução do cofre recarrega e regrava o safe.json inteiro (etapa 2), o custo total de uma operação segura é dominado pela derivação de chave (Argon2id), não pelo tamanho do arquivo.

### Quem Conduziu Cada Etapa

Etapa 1 conduzida por Matheus Aguiar.
Etapa 2 conduzida por Almir.
Etapa 3 conduzida por Gabriel Sena.
