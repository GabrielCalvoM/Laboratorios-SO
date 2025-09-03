#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>

typedef struct {
    int i;
    int j;
    int n;
} MultiplicarArgs;

MultiplicarArgs **argsMatriz;

int **mat1, **mat2, **res;
pthread_t **hilos;
pid_t **forks;

pthread_mutex_t mutex;
pthread_cond_t cond;
int contador = 100;

void **inicializarMatriz(int n, int m, size_t size) {
    void **matriz = malloc(n * sizeof(void *));
    for (int i = 0; i < n; i++) {
        matriz[i] = malloc(m * size);
    }
    return matriz;
}

void **inicializarMatrizFork(int n, int m, size_t size) {
    void **matriz = mmap(NULL, n * sizeof(void *), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, 0, 0);
    for (int i = 0; i < n; i++) {
        matriz[i] = mmap(NULL, m * size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, 0, 0);
    }
    return matriz;
}

void *multiplicarCelda(void *args) {
    pthread_mutex_lock(&mutex);

    while (contador <= 0) {
        pthread_cond_wait(&cond, &mutex);
    }

    contador--;
    pthread_mutex_unlock(&mutex);

    MultiplicarArgs *new_args = args;
    int i = new_args->i;
    int j = new_args->j;
    int n = new_args->n;

    int resultado = 0;

    for (int k = 0; k < n; k++) {        
        resultado += mat1[i][k] * mat2[k][j];
    }
    
    res[i][j] = resultado;
    
    pthread_mutex_lock(&mutex);
    contador++;
    pthread_cond_signal(&cond);
    pthread_mutex_unlock(&mutex);

    return NULL;
}

void generarMatriz(int n, int m) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
            mat1[i][j] = rand() % 5 + 1;
        }
    }
    
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            mat2[i][j] = rand() % 5 + 1;
        }
    }
    
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < m; j++) {
            res[i][j] = 0;
            
            for (int k = 0; k < n; k++) {
                res[i][j] += mat1[i][k] * mat2[k][j];
            }
        }
    }
}

void generarMatrizThread(int n, int m) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
            mat1[i][j] = rand() % 5 + 1;
        }
    }
    
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            mat2[i][j] = rand() % 5 + 1;
        }
    }
    
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < m; j++) {
            pthread_create(&hilos[i][j], NULL, multiplicarCelda, &argsMatriz[i][j]);
        }
    }

    for (int i = 0; i < m; i++) {
        for (int j = 0; j < m; j++) {
            pthread_join(hilos[i][j], NULL);
        }
    }
}

void generarMatrizFork(int n, int m) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
            mat1[i][j] = rand() % 5 + 1;
        }
    }
    
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            mat2[i][j] = rand() % 5 + 1;
        }
    }
    
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < m; j++) {
            pid_t id = fork();

            if (id == 0) {
                int resultado = 0;
                for (int k = 0; k < n; k++) {
                    resultado += mat1[i][k] * mat2[k][j];
                }
                res[i][j] = resultado;
                exit(0);
            }

            forks[i][j] = id;
        }
    }

    for (int i = 0; i < m; i++) {
        for (int j = 0; j < m; j++) {
            waitpid(forks[i][j], NULL, 0);
        }
    }
}

int main(int argc, char *argv[]) {
    int tipo = 0, n = 1000, m = 1000, t = 100;
    
    if (argc > 1)
        tipo = atoi(argv[1]);

    if (argc == 5) {
        n = atoi(argv[2]);
        m = atoi(argv[3]);
        t = atoi(argv[4]);
    }

    void (*funcion)(int, int) = tipo == 0 ? generarMatriz : (tipo == 1 ? generarMatrizThread : generarMatrizFork);

    mat1 = tipo == 0 || tipo == 1 ? (int**) inicializarMatriz(n, m, sizeof(int)) : (int**) inicializarMatrizFork(n, m, sizeof(int));
    mat2 = tipo == 0 || tipo == 1 ? (int**) inicializarMatriz(m, n, sizeof(int)) : (int**) inicializarMatrizFork(m, n, sizeof(int));
    res = tipo == 0 || tipo == 1 ? (int**) inicializarMatriz(m, m, sizeof(int)) : (int**) inicializarMatrizFork(m, m, sizeof(int));

    if (tipo == 1) {
        hilos = (pthread_t**) inicializarMatriz(m, m, sizeof(pthread_t));
        argsMatriz = (MultiplicarArgs**) inicializarMatriz(m, m, sizeof(MultiplicarArgs));
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                argsMatriz[i][j] = (MultiplicarArgs){i, j, m};
            }
        }

        pthread_mutex_init(&mutex, NULL);
        pthread_cond_init(&cond, NULL);
    }

    if (tipo == 2) forks = (pid_t**) inicializarMatriz(m, m, sizeof(pid_t));
    
    double *total_tiempo = malloc(t * sizeof(double));

    for (int i = 0; i < t; i++) {
        double t_start, t_end;
        printf("- Matriz #%d:\n", i + 1);

        t_start = clock();
        funcion(n, m);
        t_end = clock();
        
        total_tiempo[i] = (double) (t_end - t_start) / CLOCKS_PER_SEC * 1000;
        printf("    Tiempo de generación: %fms\n\n", total_tiempo[i]);
    }
    
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);
    
    double promedio = 0, desviacion = 0;
    
    for (int i = 0; i < t; i++) {
        promedio += total_tiempo[i];
    }
    promedio /= t;

    for (int i = 0; i < t; i++) {
        desviacion += (total_tiempo[i] - promedio) * (total_tiempo[i] - promedio);
    }
    desviacion = sqrt(desviacion / t);

    printf("Tiempo promedio: %fms\n", promedio);
    printf("Desviación estándar: %fms\n", desviacion);

    return 0;
}