/*
 * UFPB - Centro de Informatica - LPII - 2026.1
 * Trabalho Pratico 1 - Problema P3: Contagem de palavras
 *
 * Aluno: Esdras Lucas Borges dos Santos
 * Matricula: 20230013310
 *
 * Descricao:
 *   Le um arquivo de texto grande para um buffer e conta as palavras
 *   (sequencias de caracteres nao-espaco separadas por espacos).
 *   Compara o desempenho da versao sequencial com a versao paralela
 *   usando pthreads. Suporta modo "gerar" para criar o buffer em
 *   memoria sem necessitar de arquivo externo (util em ambientes online).
 *
 * Compilacao:
 *   cmake -B build && cmake --build build
 *   ou:
 *   gcc -O2 -Wall -Wextra -pthread src/main.c -o meu_exe
 *
 * Execucao com arquivo:
 *   ./meu_exe texto_grande.txt 4
 *
 * Execucao sem arquivo (gera buffer em memoria):
 *   ./meu_exe gerar 4
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <pthread.h>

/* Numero de execucoes: 1 de aquecimento + 5 medidas */
#define NUM_EXECUCOES 6

/* Tamanho do buffer gerado em memoria (~50 MB) */
#define TAM_BUFFER_GERADO (50L * 1024L * 1024L)

/* Estrutura de argumentos passada para cada thread */
typedef struct {
    const char *texto;   /* ponteiro para o buffer completo (somente leitura) */
    long        ini;     /* inicio da fatia (inclusivo) */
    long        fim;     /* fim da fatia (exclusivo) */
    long        resultado; /* contagem parcial calculada por esta thread */
} Arg;

/*
 * worker - funcao executada por cada thread
 *
 * Conta palavras que COMECAM dentro da fatia [ini, fim).
 * Trata a fronteira: verifica o caractere anterior a ini para saber
 * se ja estava no meio de uma palavra (nesse caso, nao conta novamente).
 */
static void *worker(void *p) {
    Arg *a = (Arg *)p;
    long total = 0;

    /*
     * Se o caractere imediatamente antes do inicio da fatia nao e
     * espaco, estamos no meio de uma palavra - nao contamos aqui.
     */
    int dentro = (a->ini > 0 &&
                  !isspace((unsigned char)a->texto[a->ini - 1])) ? 1 : 0;

    for (long i = a->ini; i < a->fim; i++) {
        if (isspace((unsigned char)a->texto[i])) {
            dentro = 0;
        } else if (!dentro) {
            dentro = 1;
            total++;
        }
    }

    a->resultado = total;
    return NULL;
}

/*
 * contar_palavras - versao sequencial fornecida pelo enunciado
 *
 * Conta palavras (sequencias de nao-espacos) num buffer de 'tam' bytes.
 */
static long contar_palavras(const char *texto, long tam) {
    long total = 0;
    int dentro = 0;
    for (long i = 0; i < tam; i++) {
        if (isspace((unsigned char)texto[i])) {
            dentro = 0;
        } else if (!dentro) {
            dentro = 1;
            total++;
        }
    }
    return total;
}

/* Retorna o tempo atual em segundos com precisao de nanosegundos */
static double tempo_agora(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + t.tv_nsec / 1e9;
}

/* Calcula a media de um vetor de doubles */
static double calcular_media(const double *v, int n) {
    double soma = 0.0;
    for (int i = 0; i < n; i++) soma += v[i];
    return soma / n;
}

/*
 * gerar_buffer - cria um buffer em memoria com palavras aleatorias
 *
 * Util para executar em ambientes online sem upload de arquivos.
 * As palavras sao geradas com um gerador linear congruencial simples
 * (semente fixa para reproducibilidade).
 */
static char *gerar_buffer(long tam) {
    char *buf = malloc((size_t)tam);
    if (!buf) return NULL;

    /* gerador linear congruencial (semente fixa para reproducibilidade) */
    unsigned long semente = 42;
    int dentro = 0;
    int tamanho_palavra = 0;
    int max_palavra = 10;

    for (long i = 0; i < tam; i++) {
        semente = semente * 1664525UL + 1013904223UL;

        if (!dentro) {
            /* inicio de nova palavra */
            buf[i] = 'a' + (char)(semente % 26);
            tamanho_palavra = 3 + (int)(semente % max_palavra);
            dentro = 1;
        } else {
            tamanho_palavra--;
            if (tamanho_palavra <= 0) {
                /* fim de palavra: insere espaco */
                buf[i] = ' ';
                dentro = 0;
            } else {
                buf[i] = 'a' + (char)(semente % 26);
            }
        }
    }
    /* garante que o ultimo byte nao deixa palavra cortada */
    buf[tam - 1] = ' ';
    return buf;
}

int main(int argc, char *argv[]) {
    /* Se nao receber argumentos, roda no modo "gerar" com 4 threads */
    const char *fonte       = (argc >= 2) ? argv[1] : "gerar";
    int         num_threads = (argc >= 3) ? atoi(argv[2]) : 4;

    if (num_threads < 1) num_threads = 1;

    if (num_threads < 1) {
        fprintf(stderr, "Erro: numero de threads deve ser >= 1\n");
        return 1;
    }

    /* ================================================================
     * SETUP: carrega o buffer - FORA do cronometro
     * ================================================================ */
    char *texto = NULL;
    long  tam   = 0;

    if (strcmp(fonte, "gerar") == 0) {
        /* modo sem arquivo: gera buffer em memoria */
        tam   = TAM_BUFFER_GERADO;
        texto = gerar_buffer(tam);
        if (!texto) {
            fprintf(stderr, "Erro: sem memoria para gerar buffer de %ld bytes\n", tam);
            return 1;
        }
        printf("Modo: buffer gerado em memoria\n");
    } else {
        /* modo normal: le arquivo do disco */
        FILE *f = fopen(fonte, "rb");
        if (!f) {
            perror("Erro ao abrir arquivo");
            return 1;
        }
        fseek(f, 0, SEEK_END);
        tam = ftell(f);
        fseek(f, 0, SEEK_SET);

        texto = malloc((size_t)tam);
        if (!texto) {
            fprintf(stderr, "Erro: sem memoria para alocar buffer de %ld bytes\n", tam);
            fclose(f);
            return 1;
        }
        if ((long)fread(texto, 1, (size_t)tam, f) != tam) {
            fprintf(stderr, "Erro ao ler arquivo\n");
            free(texto);
            fclose(f);
            return 1;
        }
        fclose(f);
        printf("Modo: arquivo '%s'\n", fonte);
    }

    printf("=======================================================\n");
    printf(" LPII 2026.1 - Trabalho Pratico 1 - P3: Palavras\n");
    printf(" Aluno: Esdras Lucas Borges dos Santos\n");
    printf(" Matricula: 20230013310\n");
    printf("=======================================================\n");
    printf("Tamanho do buffer : %.2f MB\n", tam / (1024.0 * 1024.0));
    printf("Threads           : %d\n", num_threads);
    printf("Execucoes medidas (+ 1 aquecimento): %d\n\n", NUM_EXECUCOES - 1);

    /* ================================================================
     * VERSAO SEQUENCIAL
     * ================================================================ */
    printf("--- Versao Sequencial ---\n");

    long   resultado_seq = 0;
    double tempos_seq[NUM_EXECUCOES];

    for (int r = 0; r < NUM_EXECUCOES; r++) {
        double t0 = tempo_agora();
        resultado_seq = contar_palavras(texto, tam);
        double t1 = tempo_agora();

        tempos_seq[r] = t1 - t0;

        if (r == 0)
            printf("  [aquecimento] %.4f s - %ld palavras\n", tempos_seq[r], resultado_seq);
        else
            printf("  Execucao %d : %.4f s - %ld palavras\n", r, tempos_seq[r], resultado_seq);
    }

    /* media descartando o aquecimento (indice 0) */
    double t_seq = calcular_media(&tempos_seq[1], NUM_EXECUCOES - 1);
    printf("  Tempo medio (T_seq): %.4f s\n\n", t_seq);

    /* ================================================================
     * VERSAO PARALELA
     * ================================================================ */
    printf("--- Versao Paralela (%d threads) ---\n", num_threads);

    pthread_t *threads = malloc((size_t)num_threads * sizeof(pthread_t));
    Arg       *args    = malloc((size_t)num_threads * sizeof(Arg));

    if (!threads || !args) {
        fprintf(stderr, "Erro: sem memoria para alocar threads/args\n");
        free(texto);
        return 1;
    }

    long   resultado_par = 0;
    double tempos_par[NUM_EXECUCOES];

    for (int r = 0; r < NUM_EXECUCOES; r++) {
        long fatia = tam / num_threads;

        double t0 = tempo_agora();

        /* cria T threads, cada uma com sua fatia do buffer */
        for (int t = 0; t < num_threads; t++) {
            args[t].texto     = texto;
            args[t].ini       = (long)t * fatia;
            args[t].fim       = (t == num_threads - 1) ? tam : (long)(t + 1) * fatia;
            args[t].resultado = 0;
            pthread_create(&threads[t], NULL, worker, &args[t]);
        }

        /* aguarda todas as threads e combina os parciais no main */
        resultado_par = 0;
        for (int t = 0; t < num_threads; t++) {
            pthread_join(threads[t], NULL);
            resultado_par += args[t].resultado; /* reducao: soma dos parciais */
        }

        double t1 = tempo_agora();
        tempos_par[r] = t1 - t0;

        if (r == 0)
            printf("  [aquecimento] %.4f s - %ld palavras\n", tempos_par[r], resultado_par);
        else
            printf("  Execucao %d : %.4f s - %ld palavras\n", r, tempos_par[r], resultado_par);
    }

    /* media descartando o aquecimento */
    double t_par = calcular_media(&tempos_par[1], NUM_EXECUCOES - 1);
    printf("  Tempo medio (T_par): %.4f s\n\n", t_par);

    /* ================================================================
     * VERIFICACAO DE CORRETUDE
     * Ancora: contagem paralela deve ser exatamente igual a sequencial
     * ================================================================ */
    printf("--- Verificacao de Corretude ---\n");
    if (resultado_seq == resultado_par) {
        printf("  OK - sequencial == paralelo == %ld palavras\n\n", resultado_seq);
    } else {
        printf("  FALHA - sequencial=%ld, paralelo=%ld\n\n",
               resultado_seq, resultado_par);
    }

    /* ================================================================
     * RELATORIO DE DESEMPENHO
     * ================================================================ */
    double speedup    = t_seq / t_par;
    double eficiencia = speedup / num_threads;

    printf("--- Desempenho ---\n");
    printf("  T_seq      = %.4f s\n",       t_seq);
    printf("  T_par      = %.4f s\n",       t_par);
    printf("  Speedup    = %.4fx\n",         speedup);
    printf("  Eficiencia = %.4f (%.1f%%)\n\n", eficiencia, eficiencia * 100.0);

    printf("=======================================================\n");

    free(threads);
    free(args);
    free(texto);
    return 0;
}
