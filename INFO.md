# Módulo de Arquivos: Microdados do ENEM

Este módulo é responsável por **manipular os arquivos de microdados do ENEM** e por **responder às consultas** dos demais módulos. Ele converte o CSV oficial do INEP em um arquivo binário enxuto, mantém os dados em memória durante a execução e atende às requisições recebidas pelo núcleo.

> **Regra do projeto:** a integração entre módulos acontece **somente por arquivos de dados**. Nenhum módulo chama funções internas de outro nem acessa suas variáveis. Qualquer alteração em formato de arquivo, struct ou tabela de códigos deste documento **deve ser comunicada imediatamente** aos demais grupos.

---

## 1. Visão geral do fluxo

Existe **um par de arquivos por módulo**: `CONTROLE` (estado) e `CONEXAO` (dados). Só há uma requisição pendente por vez: uma nova consulta só é feita depois que o resultado da anterior foi lido.

```
Módulo X (solicitante)                         Módulo de Arquivos (receptor)
----------------------                         -----------------------------
1. send(Request)  -> grava CONEXAO e FECHA
2. CONTROLE = REQUISICAO_CHEGOU
                                               3. detecta REQUISICAO_CHEGOU
                                               4. receive(): lê o Request na CONEXAO
                                               5. processa a consulta (usa o cache)
                                               6. send(resposta): sobrescreve a CONEXAO e FECHA
                                               7. CONTROLE = RESPOSTA_PRONTA (ou ERRO)
8. detecta RESPOSTA_PRONTA
9. receive(): lê a resposta na CONEXAO
10. CONTROLE = LIVRE
```

### Regras do protocolo

- **Ordem de escrita:** grave e **feche** a `CONEXAO` **antes** de alterar o `CONTROLE`. Assim, o outro lado nunca lê um arquivo incompleto.
- **Quem libera:** quem pediu (módulo X) volta o `CONTROLE` para `LIVRE` depois de ler a resposta.
- **Lista vazia ≠ erro:** nenhum participante encaixar no filtro gera `RESPOSTA_PRONTA` com `CONEXAO` de 0 bytes. Falha gera `ERRO`.
- O `CONTROLE` é um arquivo de **1 byte** (`uint8_t`) com o estado atual.

### Estados do CONTROLE

| Valor | Nome | Significado |
|---|---|---|
| 0 | `LIVRE` | Nenhuma requisição pendente |
| 1 | `REQUISICAO_CHEGOU` | X gravou uma requisição na CONEXAO |
| 2 | `RESPOSTA_PRONTA` | Y gravou a resposta na CONEXAO |
| 3 | `ERRO` | Y não conseguiu atender; o motivo está na CONEXAO (ver seção 5) |

---

## 2. Arquivos

```
projeto/
├── src/                        <- este módulo   
│   ├── files_manager.cpp       
│   ├── files_manager.hpp
│   └── nucleo/
│       └──estruturas.hpp       <- structs compartilhadas (contrato)
└── data/
    ├── enem_<AA>.dat           <- microdados binários enxutos (AA = ano com 2 dígitos)
    ├── controle_<idModulo>.dat <- estado da conexão de cada módulo (1 byte)
    └── conexao_<idModulo>.dat  <- dados da requisição/resposta de cada módulo
```

- Todos os programas devem ser executados a partir da **pasta raiz do projeto**, para o caminho relativo `dados/...` funcionar para todos.
- `enem_<AA>.dat` é gerado **uma vez por ano** por `initializeDataFile`.

---

## 3. Contrato da requisição

```cpp
struct Request {
    uint8_t  year;   // ano com 2 dígitos: year = ano - 2000 (ex.: 2022 -> 22)
    uint8_t  state;  // código da UF (tabela 3.2); 255 = todos os estados
    uint16_t data;   // identificador do campo consultado (tabela 3.1)
};
```

**Anos válidos:** de 2024 em diante (`year` de 24 a 99). Valores fora disso, ou de anos sem `.dat`, retornam `ERRO` com `DATANOTFOUND`.

### 3.1 Campo consultado (`data`)

| data | Campo | Coluna de origem (INEP) |
|---|---|---|
| 0 | sexo | `TP_SEXO` |
| 1 | tipo de ensino médio | `TP_ENSINO` |
| 2 | treineiro | `IN_TREINEIRO` |
| 3 | situação do ensino médio | `TP_ST_CONCLUSAO` |
| 4 | cor/raça | `TP_COR_RACA` |
| 5 | nacionalidade | `TP_NACIONALIDADE` |
| 6 | faixa etária | `TP_FAIXA_ETARIA` |
| 7 | ocupação do pai | `Q003` |
| 8 | ocupação da mãe | `Q004` |
| 9 | renda familiar | `Q006` |
| 10 | quantidade de pessoas na residência | `Q005` |

Valores de `data` fora dessa tabela retornam `ERRO` com `BADREQUEST`.

### 3.2 Código do estado (`state`)

Ordem alfabética pela sigla:

| Cód. | UF | Cód. | UF | Cód. | UF |
|---|---|---|---|---|---|
| 0 | AC | 9 | MA | 18 | RJ |
| 1 | AL | 10 | MG | 19 | RN |
| 2 | AM | 11 | MS | 20 | RO |
| 3 | AP | 12 | MT | 21 | RR |
| 4 | BA | 13 | PA | 22 | RS |
| 5 | CE | 14 | PB | 23 | SC |
| 6 | DF | 15 | PE | 24 | SE |
| 7 | ES | 16 | PI | 25 | SP |
| 8 | GO | 17 | PR | 26 | TO |

`255` = todos os estados. A UF considerada é a de **realização da prova** (`SG_UF_PROVA`).

---

## 4. Contrato da resposta

Em `RESPOSTA_PRONTA`, a `CONEXAO` contém uma **lista de `uint8_t` crus**, sem cabeçalho: **um valor por participante** que atende ao filtro (ano + estado), com o valor do campo pedido em `data`, **na ordem em que os participantes aparecem no arquivo**.

- Quantidade de valores = `tamanho do arquivo / 1`.
- Arquivo de 0 bytes = nenhum participante encaixou no filtro (não é erro).
- O valor `255` significa **"sem informação"** (campo vazio no CSV). Quem consome a lista deve ignorá-lo ou contá-lo à parte.

---

## 5. Códigos de erro

Em `ERRO`, a `CONEXAO` contém **1 byte** com o código:

| Valor | `ReturnCode` | Quando ocorre |
|---|---|---|
| 0 | `SUCCESS` | (não usado em `ERRO`; indica sucesso nas funções) |
| 1 | `DATANOTFOUND` | Ano sem arquivo `.dat`, ou sem dados para o filtro |
| 2 | `BADREQUEST` | `data` ou `state` inválidos |
| 3 | `FILEERROR` | Falha ao abrir, ler ou gravar um arquivo |
| 4 | `UNEXPECTEDERROR` | Erro inesperado |

---

## 6. Registro de participante (arquivo `enem_<AA>.dat`)

Cada ano é um arquivo binário com registros de **tamanho fixo**, gravados com `fwrite` e lidos com `fread`. O total de participantes é `tamanho do arquivo / sizeof(Participant)`.

```cpp
struct Participant {
    uint8_t sexo;          // TP_SEXO
    uint8_t tipoEnsino;    // TP_ENSINO
    uint8_t treineiro;     // IN_TREINEIRO
    uint8_t situacaoEM;    // TP_ST_CONCLUSAO
    uint8_t cor;           // TP_COR_RACA
    uint8_t nacionalidade; // TP_NACIONALIDADE
    uint8_t faixaEtaria;   // TP_FAIXA_ETARIA
    uint8_t ocupPai;       // Q003
    uint8_t ocupMae;       // Q004
    uint8_t rendaFamiliar; // Q006
    uint8_t qtdPessoas;    // Q005
    uint8_t uf;            // SG_UF_PROVA convertido para o código da tabela 3.2
};
```

### Convenções de conversão (CSV → binário)

- Todo campo é gravado como **número** em 1 byte. Nenhum campo de texto vai para o `.dat`.
- Campo vazio no CSV → **`255`** ("sem informação").
- `Q003`, `Q004` e `Q006` vêm como letras no CSV: `A` → 0, `B` → 1, `C` → 2, e assim por diante.
- `TP_SEXO`: `M` → 0, `F` → 1.
- Os demais campos `TP_*` e `IN_*` são gravados com o **mesmo valor numérico do CSV**.
- A coluna é localizada pelo **nome no cabeçalho** do CSV, nunca por posição, pois a ordem das colunas muda entre os anos.

### Significado dos códigos

| Campo | Valores |
|---|---|
| `sexo` | 0 = masculino, 1 = feminino |
| `treineiro` | 0 = não, 1 = sim |
| `cor` | 0 = não declarado, 1 = branca, 2 = preta, 3 = parda, 4 = amarela, 5 = indígena, 6 = não dispõe da informação |
| `nacionalidade` | 0 = não informado, 1 = brasileiro, 2 = brasileiro naturalizado, 3 = estrangeiro, 4 = brasileiro nascido no exterior |
| `situacaoEM` | 1 = já concluiu, 2 = concluirá no ano da prova, 3 = concluirá após o ano da prova, 4 = não concluiu e não está cursando |
| `tipoEnsino` | 1 = regular, 2 = educação especial, 3 = EJA (**a preencher conforme o dicionário**) |
| `faixaEtaria` | 1 a 20, em faixas crescentes de idade (**copiar a tabela do dicionário**) |
| `ocupPai`, `ocupMae` | 0 = A, 1 = B, ... (**copiar a descrição de cada letra do dicionário**) |
| `rendaFamiliar` | 0 = A (nenhuma renda), 1 = B, ... (**copiar as faixas do dicionário**) |
| `qtdPessoas` | número de pessoas na residência (1 a 20) |

---

## 7. Interface do módulo (C++)

```cpp
#pragma once

#include <cstdint>
#include <string>
#include "estruturas.hpp"

enum class ReturnCode : uint8_t {
    SUCCESS = 0,
    DATANOTFOUND,
    BADREQUEST,
    FILEERROR,
    ERROR
};

enum class FileType { PARTICIPANTS };

// ---- Transporte (usadas pelo núcleo e pelos módulos) ----
// Grava a requisição na CONEXAO do módulo, fecha o arquivo e sinaliza REQUISICAO_CHEGOU.
ReturnCode send(int moduleId, const Request &request);

// Lê a resposta da CONEXAO do módulo (lista de uint8_t) quando o CONTROLE estiver em RESPOSTA_PRONTA.
// Ao terminar, volta o CONTROLE para LIVRE.
ReturnCode receive(int moduleId, std::vector<uint8_t> &values);

// ---- Execução da consulta (chamada pelo núcleo; modo síncrono) ----
// Faz UMA checagem do CONTROLE do módulo. Se houver requisição, lê, processa usando o cache,
// grava a resposta e sinaliza RESPOSTA_PRONTA (ou ERRO). Retorna true se processou algo.
bool processRequest(int moduleId);

// ---- Preparação dos dados ----
// Converte o CSV do INEP em dados/enem_<AA>.dat. Roda uma vez por ano.
// Se o ano já estiver em cache, a entrada é descartada.
ReturnCode initializeDataFile(const std::string &csvPath, int year, FileType type);

// Total de participantes do ano (tamanho do arquivo / sizeof(Participant)). -1 em caso de erro.
long getTotalEntrants(int year);
```

---

## 8. Cache em memória

- Ao iniciar, **nada** está carregado.
- A primeira consulta de um ano lê o `enem_<AA>.dat` inteiro com um único `fread` para um `std::vector<Participant>`.
- As consultas seguintes do mesmo ano **reaproveitam o vetor**, sem tocar no disco.
- Se o arquivo não existir ou a leitura falhar, nada é guardado no cache (a próxima consulta tenta de novo).
- Se `initializeDataFile` regenerar um ano, a entrada do cache desse ano é apagada.
- O cache é **interno** deste módulo. Outros módulos não devem manter cópias dos participantes.
- Estimativa de memória: ~12 bytes × 3 a 5 milhões de participantes = **~35 a 60 MB por ano**.

---

## 9. Como usar

1. Rodar `initializeDataFile` uma vez para cada ano que será consultado.
2. Para consultar: montar um `Request`, chamar `send(moduleId, request)`, e pedir ao núcleo que execute `processRequest(moduleId)`.
3. Conferir o `CONTROLE`: se for `RESPOSTA_PRONTA`, chamar `receive(moduleId, valores)`; se for `ERRO`, ler o código na `CONEXAO`.
4. Só fazer outra consulta depois de concluir a anterior.

Exemplo: distribuição de **renda familiar de SP em 2022**:

```cpp
Request r;
r.year  = 22;   // 2022
r.state = 25;   // SP
r.data  = 9;    // renda familiar

send(moduleId, r);
processRequest(moduleId);   // normalmente chamado pelo núcleo

std::vector<uint8_t> rendas;
receive(moduleId, rendas);  // um valor por participante de SP em 2022
```

---

## 10. Pontos em aberto (confirmar com o grupo e o núcleo)

- [ ] O `uf` no `Participant` e o filtro por estado continuam valendo?
- [ ] Tabela de códigos das UFs (3.2): manter a proposta alfabética?
- [ ] Quem chama `processRequest`: o núcleo, logo após cada `send`?
- [ ] Preencher as tabelas de `faixaEtaria`, `ocupPai/ocupMae` e `rendaFamiliar` conforme o dicionário.
- [ ] Os anos suportados (a partir de 2009) estão corretos?
- [ ] Definir se haverá timeout caso o `CONTROLE` nunca saia de `REQUISICAO_CHEGOU`.