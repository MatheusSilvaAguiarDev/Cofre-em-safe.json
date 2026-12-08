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

Falhas durante a gravação do arquivo resultam no código de saída:
