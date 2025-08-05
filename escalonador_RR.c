#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define QUANTUM 3
#define MAX_PROCESSOS 5
#define TEMPO_MAX 6

#define DISCO 2
#define FITA 4
#define IMPRESSORA 6

enum status {
    status_novo,
    preempcao,
    I_O
};

typedef struct IO_ {
    int entrada;
    char tipo;
    int duracao;
    struct IO_ *prox;
} IO;

typedef struct Processo_ {
    int PID;
    int chegada;
    int tempo_cpu;
    int tempo_io_inicio;
    int cpu_executado;
    int prioridade;
    int chegada_fila;
    int tempo_executando;
    IO* io;
    enum status S;
    struct Processo_ *proximo;
} Processo;

typedef struct FILA {
    int prioridade;
    Processo *inicio;
    Processo *final;
} FILA;

typedef struct LISTA {
    Processo* topo;
    Processo* final;
    int qtd;
} LISTA;

typedef struct CPU {
    int instante_chegada;
    Processo* atual;
} CPU;

Processo* cria_processo(int PID, int chegada, int tempo_cpu) {
    Processo* novo = (Processo*) malloc(sizeof(Processo));
    novo->chegada = chegada;
    novo->PID = PID;
    novo->S = status_novo;
    novo->cpu_executado = 0;
    novo->prioridade = 0;
    novo->tempo_cpu = tempo_cpu;
    novo->tempo_executando = 0;
    novo->io = NULL;
    novo->proximo = NULL;
    return novo;
}

void inicializaFILA(FILA *F) {
    F->inicio = NULL;
    F->final = NULL;
}

void insereLISTA(Processo* novo, LISTA* L) {
    if (L->qtd == MAX_PROCESSOS) {
        printf("Lista cheia! Não é possível inserir mais processos.\n");
        return;
    }
    novo->proximo = NULL;
    if (L->topo == NULL) {
        L->topo = novo;
        L->final = novo;
    } else {
        L->final->proximo = novo;
        L->final = novo;
    }
    L->qtd++;
}

void inicializaLISTA(LISTA *L) {
    L->topo = NULL;
    L->topo = NULL;
    L->qtd = 0;
}

void insereFILA(Processo* processo, FILA* F, int instante) {
    processo->prioridade = F->prioridade;
    processo->chegada_fila = instante;
    processo->proximo = NULL;
    processo->tempo_executando = 0;

    if (F->inicio == NULL) {
        F->inicio = processo;
        F->final = processo;
        return;
    }
    F->final->proximo = processo;
    F->final = processo;
}

Processo* retiraLISTA(LISTA* L, int instante) {
    Processo* percorre = L->topo;
    Processo* aux = NULL;

    while (percorre != NULL) {
        if (percorre->chegada == instante) {
            if (aux == NULL) {
                L->topo = percorre->proximo;
            } else {
                aux->proximo = percorre->proximo;
            }
            return percorre;
        }
        aux = percorre;
        percorre = percorre->proximo;
    }
    return NULL;
}

void adicionarIO(Processo* processo, char tipo, int inicio) {
    if (tipo == 'N') return;

    IO* io = (IO*) malloc(sizeof(IO));
    io->entrada = inicio;
    io->tipo = tipo;
    io->prox = NULL;

    switch (tipo) {
        case 'D': io->duracao = DISCO; break;
        case 'F': io->duracao = FITA; break;
        case 'I': io->duracao = IMPRESSORA; break;
        default: printf("Tipo de I/O inválido!\n"); free(io); return;
    }

    IO* atual = processo->io;
    IO* anterior = NULL;

    while (atual != NULL && atual->entrada < io->entrada) {
        anterior = atual;
        atual = atual->prox;
    }

    if (anterior == NULL) {
        io->prox = processo->io;
        processo->io = io;
    } else {
        io->prox = atual;
        anterior->prox = io;
    }
}

Processo* retornoIO(FILA* F, int instante) {
    Processo* percorre = F->inicio;
    Processo* aux = NULL;
    int fim;
    while (percorre != NULL) {
        if (percorre->io == NULL) {
            if (aux == NULL) {
                F->inicio = percorre->proximo;
            } else {
                aux->proximo = percorre->proximo;
            }
            percorre->prioridade = 0;
            printf("Processo %d terminou IO.\n", percorre->PID);
            return percorre;
        }

        fim = percorre->tempo_io_inicio + percorre->io->duracao;

        if (fim == instante) {
            if (aux == NULL) {
                F->inicio = percorre->proximo;
            } else {
                aux->proximo = percorre->proximo;
            }

            if (percorre->io->tipo == 'D') {
                percorre->prioridade = 1;
            } else {
                percorre->prioridade = 0;
            }
            printf("Processo %d terminou IO.\n", percorre->PID);
            IO* temp = percorre->io;
            percorre->io = percorre->io->prox;
            free(temp);
            percorre->tempo_executando = 0;
            return percorre;
        }

        aux = percorre;
        percorre = percorre->proximo;
    }

    return NULL;
}


void feedback(FILA* fila_0, FILA* fila_1, int instante) {
    Processo* percorre = fila_1->inicio;
    Processo* aux = NULL;

    while (percorre != NULL) {
        int espera = instante - percorre->chegada_fila;
        if (espera >= TEMPO_MAX) {
            if (aux == NULL) {
                fila_1->inicio = percorre->proximo;
            } else {
                aux->proximo = percorre->proximo;
            }
            printf("Processo %d vai para a fila de alta prioridade.\n", percorre->PID);
            insereFILA(percorre, fila_0, instante);
            if (aux == NULL){
                percorre = fila_1->inicio;
            }
            else{
                percorre = aux->proximo;
            }
        } else {
            aux = percorre;
            percorre = percorre->proximo;
        }
    }
}

void ordenaFILA(FILA* F) {
    if (F->inicio == NULL || F->inicio->proximo == NULL) return;

    Processo* ordenada = NULL;

    while (F->inicio != NULL) {
        Processo* atual = F->inicio;
        F->inicio = F->inicio->proximo;

        if (ordenada == NULL || atual->chegada_fila < ordenada->chegada_fila ||
            (atual->chegada_fila == ordenada->chegada_fila && atual->S < ordenada->S)) {
            atual->proximo = ordenada;
            ordenada = atual;
        } else {
            Processo* aux = ordenada;
            while (aux->proximo != NULL &&
                   (aux->proximo->chegada_fila < atual->chegada_fila ||
                   (aux->proximo->chegada_fila == atual->chegada_fila && aux->proximo->S <= atual->S))) {
                aux = aux->proximo;
            }
            atual->proximo = aux->proximo;
            aux->proximo = atual;
        }
    }
    F->inicio = ordenada;
    F->final = ordenada;
    while (F->final->proximo != NULL){
        F->final = F->final->proximo;
    }
}

int escalona(FILA* F, CPU* cpu, int instante) {
    if (F->inicio == NULL) return 0;

    Processo* processo = F->inicio;
    F->inicio = F->inicio->proximo;
    cpu->atual = processo;
    cpu->instante_chegada = instante;

    printf("Processo %d começou a executar (resta %d u.t.)\n", cpu->atual->PID, cpu->atual->tempo_cpu);
    return 1;
}

Processo* verifica_CPU(CPU* cpu, int instante) {
    if (cpu->atual == NULL) return NULL;
    
    Processo* aux = cpu->atual;
    aux->tempo_cpu -= 1;
    aux->tempo_executando += 1;
    aux->cpu_executado += 1;

    if (aux->io != NULL && aux->io->entrada == aux->cpu_executado) {
        cpu->atual = NULL;
        aux->prioridade = 2;
        aux->S = I_O;
        aux->tempo_io_inicio = instante;
        printf("Processo %d foi bloqueado. (restante de CPU: %d)\n", aux->PID, aux->tempo_cpu);
        return aux;
    }

    if (aux->tempo_cpu <= 0) {
        int turnaround = instante + 1 - aux->chegada;
        printf("Processo %d terminou. Turnaround: %d\n", aux->PID, turnaround);
        free(aux);
        cpu->atual = NULL;
        return NULL;
    }

    if (aux->tempo_executando >= QUANTUM) {
        cpu->atual = NULL;
        aux->prioridade = 1;
        aux->S = preempcao;
        aux->tempo_executando = 0;
        printf("Processo %d foi preemptado.\n", aux->PID);
        return aux;
    }

    return NULL;
}

void liberaProcessos(Processo* p) {
    while (p != NULL) {
        IO* io = p->io;
        while (io != NULL) {
            IO* temp_io = io;
            io = io->prox;
            free(temp_io);
        }
        Processo* temp = p;
        p = p->proximo;
        free(temp);
    }
}

void printaProcessos(LISTA* L) {
    Processo* percorre = L->topo;
    while (percorre != NULL) {
        printf("Tabela de Processos:\n");
        printf("PID: P%d, Tempo de Execucao: %d,Tempo de Chegada: %d, ",
               percorre->PID, percorre->tempo_cpu, percorre->chegada);
        if(percorre->io == NULL){
            printf("Tipo de I/O: - , Tempo de I/O: - \n");
        }
        else{
            if(percorre->io->prox == NULL){
                printf("Tipo de I/O: %c , Tempo de I/O: %d \n", percorre->io->tipo, percorre->io->entrada);
            }
            else{
                printf("Tipo de I/O: %c, %c , Tempo de I/O: %d, %d \n", percorre->io->tipo, percorre->io->prox->tipo, percorre->io->duracao, percorre->io->prox->entrada);
            }
        }
        percorre = percorre->proximo;
    }
}

int main() {
    LISTA* lista = (LISTA*) malloc(sizeof(LISTA));
    FILA* fila_0 = (FILA*) malloc(sizeof(FILA));
    FILA* fila_1 = (FILA*) malloc(sizeof(FILA));
    FILA* fila_2 = (FILA*) malloc(sizeof(FILA));

    inicializaFILA(fila_0);
    inicializaFILA(fila_1);
    inicializaFILA(fila_2);
    inicializaLISTA(lista);
    fila_0->prioridade = 0;
    fila_1->prioridade = 1;
    fila_2->prioridade = 2;

    Processo* aux;
    aux = cria_processo(1, 0, 12);
    adicionarIO(aux, 'D', 3);
    insereLISTA(aux, lista);

    aux = cria_processo(2, 2, 10);
    adicionarIO(aux, 'F', 2);
    adicionarIO(aux, 'I', 5);
    insereLISTA(aux, lista);

    aux = cria_processo(3, 5, 6);
    adicionarIO(aux, 'N', 0);
    insereLISTA(aux, lista);

    aux = cria_processo(4, 7, 9);
    adicionarIO(aux, 'I', 6);
    insereLISTA(aux, lista);

    aux = cria_processo(5, 10, 15);
    adicionarIO(aux, 'D', 3);
    adicionarIO(aux, 'F', 8);
    insereLISTA(aux, lista);

    printaProcessos(lista);

    CPU cpu;
    cpu.atual = NULL;
    cpu.instante_chegada = 0;

    int tempo = 0;

    while (1) {
        printf("\n--- Tempo: %d ---\n", tempo);

        Processo* novo = retiraLISTA(lista, tempo);
        while (novo) {
            novo->S = status_novo;
            insereFILA(novo, fila_0, tempo);
            novo = retiraLISTA(lista, tempo);
        }

        if (cpu.atual == NULL) {
            if (!escalona(fila_0, &cpu, tempo)) {
                escalona(fila_1, &cpu, tempo);
            }
        }

        Processo* retornado = retornoIO(fila_2, tempo);
        while (retornado) {
            insereFILA(retornado, (retornado->prioridade == 0 ? fila_0 : fila_1), tempo);
            retornado = retornoIO(fila_2, tempo);
        }

        feedback(fila_0, fila_1, tempo);
        ordenaFILA(fila_0);
        ordenaFILA(fila_1);

        Processo* resultado = verifica_CPU(&cpu, tempo);
        if (resultado != NULL) {
            if (resultado->S == I_O) {
                insereFILA(resultado, fila_2, tempo);
            } else if (resultado->S == preempcao) {
                insereFILA(resultado, fila_1, tempo);
            }
        } else if (cpu.atual == NULL && fila_0->inicio == NULL && fila_1->inicio == NULL &&
                   fila_2->inicio == NULL && lista->topo == NULL) {
            break;
        }

        tempo++;
    }

    liberaProcessos(fila_0->inicio);
    liberaProcessos(fila_1->inicio);
    liberaProcessos(fila_2->inicio);
    liberaProcessos(lista->topo);

    if (cpu.atual != NULL) {
        liberaProcessos(cpu.atual);
    }

    free(fila_0);
    free(fila_1);
    free(fila_2);
    free(lista);

    printf("\nSimulação finalizada.\n");
    return 0;
}