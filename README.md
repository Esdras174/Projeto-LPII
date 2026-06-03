# Trabalho Pratico 1 - LPII 2026.1

**Aluno:** Esdras Lucas Borges dos Santos  
**Matricula:** 20230013310  
**Problema escolhido:** P3 - Contagem de palavras em um arquivo grande

---

## Descricao do Problema

O programa le um arquivo de texto grande (~50 MB) para um buffer em memoria e conta o numero de palavras (sequencias de caracteres nao-espaco separadas por espacos). A versao sequencial percorre o buffer linearmente; a versao paralela divide o buffer em T fatias contiguas, onde cada thread conta as palavras que **comecam** em sua fatia. O cuidado principal esta na **fronteira**: se o caractere imediatamente anterior ao inicio de uma fatia nao e espaco, a thread comeca com `dentro = 1`, evitando contar uma palavra que ja pertence a fatia anterior. Apos o `pthread_join` de todas as threads, o `main` soma os parciais para obter o total.

---

## Como Compilar

### Via CMake (recomendado)

```bash
cmake -B build && cmake --build build
```

### Comando GCC unico

```bash
gcc -O2 -Wall -Wextra -pthread src/main.c -o meu_exe
```

> **Nota para Windows:** E necessario usar **WSL** (Windows Subsystem for Linux) ou um ambiente online (onlinegdb.com), pois pthreads nao e suportado nativamente no Windows com MSVC.

---

## Como Executar

### 1. Gerar o arquivo de texto de teste (opcional)

```bash
python gerar_texto.py
# Gera 'texto_grande.txt' com ~50 MB
```

### 2. Executar o programa

```bash
# Com arquivo de texto:
./meu_exe texto_grande.txt <num_threads>

# Sem arquivo (gera buffer em memoria automaticamente):
./meu_exe gerar <num_threads>
./meu_exe          # usa gerar + 4 threads por padrao
```

**Exemplos:**
```bash
./meu_exe gerar 1
./meu_exe gerar 2
./meu_exe gerar 4
./meu_exe gerar 8
```

---

## Ambiente de Teste

As medicoes foram realizadas no **OnlineGDB** (onlinegdb.com), pois o ambiente local (Windows) nao oferece suporte nativo a pthreads sem WSL. Conforme indicado pelo enunciado, os numeros de desempenho em ambiente online nao sao tao confiaveis quanto em maquina real por conta de CPUs compartilhadas, mas sao usados aqui para validacao de corretude e demonstracao do comportamento.

| Item | Detalhe |
|---|---|
| **Ambiente** | OnlineGDB (Linux compartilhado) |
| **Sistema operacional local** | Windows 11 |
| **Compilador** | GCC (OnlineGDB padrao) |
| **Flags** | `-O2 -Wall -Wextra -pthread` |
| **Tamanho do buffer** | 50 MB (gerado em memoria) |
| **Execucoes medidas** | 5 (+ 1 aquecimento descartado) |

---

## Resultados de Desempenho

### Q3 - Speedup com 4 threads

| Medicao | Valor |
|---|---|
| T_seq | 0.2458 s |
| T_par (4 threads) | 0.2964 s |
| **Speedup** | **0.83x** |

### Q4 - Estudo de Escalabilidade

| Threads | T_seq (s) | T_par (s) | Speedup | Eficiencia |
|:---:|:---:|:---:|:---:|:---:|
| 1 | 0.2579 | 0.2475 | 1.04x | 104.2% |
| 2 | 0.2404 | 0.2408 | 1.00x | 49.9% |
| 4 | 0.2458 | 0.2964 | 0.83x | 20.7% |
| 8 | 0.2299 | 0.3249 | 0.71x | 8.8% |

### Grafico de Speedup x Numero de Threads

```
Speedup
1.10 |  *
1.00 |        *
0.90 |
0.83 |              *
0.71 |                       *
     +---+---+---+---+---+---+---+---> Threads
         1   2       4           8
```

### Discussao dos Resultados (Q4)

O speedup da contagem de palavras e **decrescente** a medida que aumentamos o numero de threads, chegando a 0.71x com 8 threads. Isso ocorre por dois fatores principais:

1. **Limite de banda de memoria (memory-bound):** O trabalho computacional por byte e minimo - apenas verificar `isspace` e incrementar um contador. O gargalo e a velocidade de leitura da memoria RAM, nao a CPU. Multiplas threads acessando o mesmo buffer ao mesmo tempo **nao aceleram a leitura**, pois a banda de memoria e compartilhada e rapidamente saturada.

2. **Overhead de criacao e juncao de threads:** Criar T threads (`pthread_create`) e aguarda-las (`pthread_join`) tem custo fixo. Para um problema memory-bound com trabalho leve por byte, esse overhead supera o ganho obtido pela divisao do trabalho. Em P1 (multiplicacao de matrizes, CPU-bound com O(n^3) operacoes), o speedup seria proximo ao linear - este e o cenario ideal para paralelismo com pthreads.

---

## Estrutura do Repositorio

```
trabalho-pratico-1/
├── CMakeLists.txt
├── README.md
├── gerar_texto.py
└── src/
    └── main.c
```
