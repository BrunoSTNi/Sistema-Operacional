#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <locale.h>

#ifdef _WIN32
  #include <windows.h>
  static void msleep(unsigned int ms) { Sleep(ms); }
#else
  #include <unistd.h>
  static void msleep(unsigned int ms) { usleep(ms * 1000); }
#endif

/* ------------------------------
   Configurações gerais
   ------------------------------ */
#define MAX_PROCESSOS 50
#define MAX_NOME 64
#define TOTAL_MEMORIA 1024 /* unidades de memória simulada (MB fictício) */

/* ------------------------------
   Estruturas para processos e memória
   ------------------------------ */
typedef enum {READY, RUNNING, BLOCKED, TERMINATED} EstadoProcesso;

typedef struct {
    int pid;
    char nome[MAX_NOME];
    int memoria; /* quantidade de memória alocada (unidades) */
    EstadoProcesso estado;
} Processo;

Processo processos[MAX_PROCESSOS];
int qtdProcessos = 0;
int proxPID = 1000;
int memoriaDisponivel = TOTAL_MEMORIA;

/* ------------------------------
   Sistema de Arquivos (simples, em memória)
   - árvore com diretórios e arquivos
   ------------------------------ */
#define MAX_CHILDREN 20
#define MAX_FILE_CONTENT 512

typedef enum {NODE_DIR, NODE_FILE} NodeType;

typedef struct FSNode {
    NodeType type;
    char nome[MAX_NOME];
    /* para diretório */
    struct FSNode *children[MAX_CHILDREN];
    int childCount;
    /* para arquivo */
    char conteudo[MAX_FILE_CONTENT];
} FSNode;

FSNode *fsRoot = NULL;

FSNode* novoNode(NodeType t, const char *nome) {
    FSNode *n = (FSNode*)malloc(sizeof(FSNode));
    n->type = t;
    strncpy(n->nome, nome, MAX_NOME-1);
    n->nome[MAX_NOME-1] = '\0';
    n->childCount = 0;
    n->conteudo[0] = '\0';
    for (int i=0;i<MAX_CHILDREN;i++) n->children[i] = NULL;
    return n;
}

FSNode* pathToNode(const char *path) {
    if (!path || path[0] != '/') return NULL;
    if (strcmp(path, "/") == 0) return fsRoot;

    char temp[256]; strncpy(temp, path+1, sizeof(temp)-1); temp[255]='\0';
    char *token = strtok(temp, "/");
    FSNode *cur = fsRoot;
    while (token && cur) {
        int found = 0;
        for (int i=0;i<cur->childCount;i++) {
            if (strcmp(cur->children[i]->nome, token) == 0) {
                cur = cur->children[i];
                found = 1; break;
            }
        }
        if (!found) return NULL;
        token = strtok(NULL, "/");
    }
    return cur;
}

int criarDiretorio(const char *path) {
    /* path: /dir1/dir2 (cria dir2 dentro de dir1) */
    if (!path || path[0] != '/') return 0;
    if (strcmp(path, "/") == 0) return 0;

    char temp[256]; strncpy(temp, path+1, sizeof(temp)-1); temp[255]='\0';
    char *parts[50]; int pcount = 0;
    char *tk = strtok(temp, "/");
    while (tk && pcount < 50) { parts[pcount++] = tk; tk = strtok(NULL, "/"); }

    FSNode *cur = fsRoot;
    for (int i=0;i<pcount;i++) {
        /* procurar child com esse nome */
        FSNode *next = NULL;
        for (int j=0;j<cur->childCount;j++) if (strcmp(cur->children[j]->nome, parts[i])==0) next = cur->children[j];
        if (!next) {
            if (cur->childCount >= MAX_CHILDREN) return 0; /* sem espaço */
            next = novoNode(NODE_DIR, parts[i]);
            cur->children[cur->childCount++] = next;
        }
        cur = next;
    }
    return 1;
}

int criarArquivo(const char *path, const char *conteudo) {
    /* path: /dir1/arquivo.txt */
    char copy[256]; strncpy(copy, path, sizeof(copy)-1); copy[255]='\0';
    char *lastSlash = strrchr(copy, '/');
    if (!lastSlash) return 0;
    if (lastSlash == copy) { /* raiz */
        char *fname = lastSlash + 1;
        if (strlen(fname) == 0) return 0;
        FSNode *parent = fsRoot;
        /* criar arquivo no root */
        if (parent->childCount >= MAX_CHILDREN) return 0;
        FSNode *f = novoNode(NODE_FILE, fname);
        strncpy(f->conteudo, conteudo ? conteudo : "", MAX_FILE_CONTENT-1);
        parent->children[parent->childCount++] = f;
        return 1;
    }
    *lastSlash = '\0';
    FSNode *parent = pathToNode(copy);
    char *fname = lastSlash + 1;
    if (!parent || parent->type != NODE_DIR) return 0;
    if (parent->childCount >= MAX_CHILDREN) return 0;
    FSNode *f = novoNode(NODE_FILE, fname);
    strncpy(f->conteudo, conteudo ? conteudo : "", MAX_FILE_CONTENT-1);
    parent->children[parent->childCount++] = f;
    return 1;
}
 /* recursivamente liberar árvore */
            void freeNode(FSNode *n) {
                for (int k=0;k<n->childCount;k++) freeNode(n->children[k]);
                free(n);
            }

int deletarNode(const char *path) {
    if (!pathToNode(path)) return 0;
    if (strcmp(path, "/") == 0) return 0; /* não deletar root */
    char copy[256]; strncpy(copy, path, sizeof(copy)-1); copy[255]='\0';
    char *lastSlash = strrchr(copy, '/');
    *lastSlash = '\0';
    char *fname = lastSlash + 1;
    FSNode *parent = pathToNode(copy[0] ? copy : "/");
    if (!parent) return 0;
    for (int i=0;i<parent->childCount;i++) {
        if (strcmp(parent->children[i]->nome, fname) == 0) {
            /* liberando recursivamente */
            FSNode *toDel = parent->children[i];
            /* shift */
            for (int j=i;j<parent->childCount-1;j++) parent->children[j] = parent->children[j+1];
            parent->childCount--;
            /* free */
           
            freeNode(toDel);
            return 1;
        }
    }
    return 0;
}

void listarDiretorio(const char *path) {
    FSNode *n = pathToNode(path);
    if (!n) { printf("Caminho não existe.\n"); return; }
    if (n->type == NODE_FILE) { printf("%s (arquivo)\n", n->nome); return; }
    printf("Conteúdo de %s:\n", path);
    for (int i=0;i<n->childCount;i++) {
        printf(" - %s %s\n", n->children[i]->nome, (n->children[i]->type==NODE_DIR)?"(dir)":"(file)");
    }
}

void lerArquivo(const char *path) {
    FSNode *n = pathToNode(path);
    if (!n || n->type != NODE_FILE) { printf("Arquivo não encontrado.\n"); return; }
    printf("--- Conteúdo de %s ---\n%s\n", path, n->conteudo);
}

/* ------------------------------
   Simulação de Dispositivos de Entrada/Saída
   - Impressora (fila)
   - Rede (mensagens)
   - Disco (já usando FS em memória)
   ------------------------------ */
#define PRINT_QUEUE_SIZE 10
char *printQueue[PRINT_QUEUE_SIZE];
int printQHead = 0, printQTail = 0, printQCount = 0;

void enfileirarImpressao(const char *texto) {
    if (printQCount >= PRINT_QUEUE_SIZE) { printf("Fila da impressora cheia.\n"); return; }
    printQueue[printQTail++] = strdup(texto);
    if (printQTail >= PRINT_QUEUE_SIZE) printQTail = 0;
    printQCount++;
    printf("Documento enviado para impressora (fila).\n");
}

void processarImpressora() {
    if (printQCount == 0) { printf("Nenhum trabalho na impressora.\n"); return; }
    char *t = printQueue[printQHead++];
    if (printQHead >= PRINT_QUEUE_SIZE) printQHead = 0;
    printQCount--;
    printf("Imprimindo:\n%s\n", t);
    free(t);
}

void simularRedeEnviar(const char *dest, const char *msg) {
    printf("Enviando para %s: %s\n", dest, msg);
    msleep(400);
    printf("Pacote enviado com sucesso.\n");
}

/* ------------------------------
   Utilitários e UI para processos/memória
   ------------------------------ */

void listarProcessos() {
    if (qtdProcessos == 0) { printf("\nNenhum processo ativo.\n"); return; }
    printf("\n--- PROCESSOS ATIVOS ---\n");
    for (int i=0;i<qtdProcessos;i++) {
        printf("PID %d → %s | Memoria: %d | Estado: %s\n",
               processos[i].pid, processos[i].nome, processos[i].memoria,
               (processos[i].estado==READY)?"READY":(processos[i].estado==RUNNING)?"RUNNING":(processos[i].estado==BLOCKED)?"BLOCKED":"TERMINATED");
    }
}

void criarProcesso() {
    if (qtdProcessos >= MAX_PROCESSOS) { printf("Limite de processos atingido.\n"); return; }
    int memoriaReq = 0;
    int c; while ((c = getchar()) != '\n' && c != EOF) { }
    printf("Nome do processo: ");
    if (!fgets(processos[qtdProcessos].nome, MAX_NOME, stdin)) processos[qtdProcessos].nome[0]='\0';
    processos[qtdProcessos].nome[strcspn(processos[qtdProcessos].nome, "\n")] = '\0';
    printf("Memória solicitada (unidades, max %d): ", memoriaDisponivel);
    if (scanf("%d", &memoriaReq) != 1) { printf("Entrada inválida.\n"); int ch; while ((ch=getchar())!='\n' && ch!=EOF){} return; }
    if (memoriaReq <= 0) memoriaReq = 1;
    if (memoriaReq > memoriaDisponivel) { printf("Memória insuficiente. Pedido: %d, disponível: %d\n", memoriaReq, memoriaDisponivel); return; }

    processos[qtdProcessos].pid = proxPID++;
    processos[qtdProcessos].memoria = memoriaReq;
    processos[qtdProcessos].estado = READY;
    memoriaDisponivel -= memoriaReq;
    qtdProcessos++;
    printf("Processo criado → PID %d: %s (mem %d)\n", proxPID-1, processos[qtdProcessos-1].nome, memoriaReq);
}

void matarProcesso() {
    if (qtdProcessos == 0) { printf("Nenhum processo para encerrar.\n"); return; }
    int pid; printf("PID para encerrar: ");
    if (scanf("%d", &pid) != 1) { printf("Entrada inválida.\n"); int ch; while ((ch=getchar())!='\n' && ch!=EOF){} return; }
    for (int i=0;i<qtdProcessos;i++) {
        if (processos[i].pid == pid) {
            memoriaDisponivel += processos[i].memoria;
            printf("Processo %s (PID %d) encerrado. Memória liberada: %d\n", processos[i].nome, pid, processos[i].memoria);
            /* shift */
            for (int j=i;j<qtdProcessos-1;j++) processos[j] = processos[j+1];
            qtdProcessos--;
            return;
        }
    }
    printf("PID não encontrado.\n");
}

void escalaSimples() {
    /* Scheduler muito simples: seleciona o primeiro READY e o coloca RUNNING por um "quantum" breve */
    for (int i=0;i<qtdProcessos;i++) {
        if (processos[i].estado == READY) {
            processos[i].estado = RUNNING;
            printf("Escalonador: PID %d (%s) está RUNNING\n", processos[i].pid, processos[i].nome);
            msleep(300);
            processos[i].estado = READY;
            return;
        }
    }
    printf("Nenhum processo pronto para execução.\n");
}

/* ------------------------------
   Segurança comportamental e monitor de ameaças
   (mantidos, integrados com estado do sistema)
   ------------------------------ */
void segurancaComportamental() {
    printf("\nAnalisando comportamento do usuário...\n");
    msleep(500);
    printf("✔ Ritmo de digitação estável.\n"); msleep(200);
    printf("✔ Movimento do mouse normal.\n"); msleep(200);
    printf("✔ Horário dentro do padrão comum.\n"); msleep(200);
    int anomalia = rand() % 4;
    if (anomalia == 0) printf("\n⚠ ANOMALIA DETECTADA! Ativando Modo Furtivo...\n"); else printf("\nNenhuma anomalia detectada.\n");
}

void monitorAmeacas() {
    printf("\nMonitorando ameaças em tempo real...\n"); msleep(400);
    const char *eventos[] = {
        "Nenhuma atividade suspeita.",
        "Tentativa de login falhou (bloqueada).",
        "Processo desconhecido tentando acessar dados.",
        "Atenção: uso de CPU anormal detectado.",
        "Conexão externa não autorizada bloqueada."
    };
    int evento = rand() % (sizeof(eventos)/sizeof(eventos[0]));
    printf("→ %s\n", eventos[evento]);
}

/* ------------------------------
   Interface do Cofre -> agora mapeado ao sistema de arquivos
   ------------------------------ */
void acessarCofreMenu() {
    int op; int c; while ((c=getchar())!='\n' && c!=EOF){}
    printf("\n--- COFRE / SISTEMA DE ARQUIVOS ---\n");
    printf("1 - Criar diretório\n");
    printf("2 - Listar diretório\n");
    printf("3 - Criar arquivo\n");
    printf("4 - Ler arquivo\n");
    printf("5 - Deletar arquivo/diretório\n");
    printf("6 - Enviar arquivo para impressora\n");
    printf("Escolha: ");
    if (scanf("%d", &op) != 1) { printf("Entrada inválida.\n"); int ch; while ((ch=getchar())!='\n' && ch!=EOF){} return; }
    int ch; while ((ch=getchar())!='\n' && ch!=EOF){}
    if (op == 1) {
        char path[256]; printf("Caminho do diretório (ex: /docs/proj): "); fgets(path, sizeof(path), stdin); path[strcspn(path, "\n")]='\0';
        if (criarDiretorio(path)) printf("Diretório criado (ou já existia).\n"); else printf("Falha ao criar diretório.\n");
    } else if (op == 2) {
        char path[256]; printf("Caminho para listar (ex: / ou /docs): "); fgets(path, sizeof(path), stdin); path[strcspn(path, "\n")]='\0';
        if (strlen(path)==0) strcpy(path, "/"); listarDiretorio(path);
    } else if (op == 3) {
        char path[256]; char content[MAX_FILE_CONTENT];
        printf("Caminho do arquivo (ex: /docs/t1.txt): "); fgets(path, sizeof(path), stdin); path[strcspn(path, "\n")]='\0';
        printf("Conteudo do arquivo: "); fgets(content, sizeof(content), stdin); content[strcspn(content, "\n")]='\0';
        if (criarArquivo(path, content)) printf("Arquivo criado com sucesso.\n"); else printf("Falha ao criar arquivo. Verifique o caminho.\n");
    } else if (op == 4) {
        char path[256]; printf("Caminho do arquivo: "); fgets(path, sizeof(path), stdin); path[strcspn(path, "\n")]='\0';
        lerArquivo(path);
    } else if (op == 5) {
        char path[256]; printf("Caminho do arquivo/diretorio a deletar: "); fgets(path, sizeof(path), stdin); path[strcspn(path, "\n")]='\0';
        if (deletarNode(path)) printf("Deletado com sucesso.\n"); else printf("Falha ao deletar (não existe ou diretorio não vazio).\n");
    } else if (op == 6) {
        char path[256]; printf("Qual arquivo enviar para impressora: "); fgets(path, sizeof(path), stdin); path[strcspn(path, "\n")]='\0';
        FSNode *n = pathToNode(path);
        if (!n || n->type != NODE_FILE) { printf("Arquivo não encontrado.\n"); }
        else enfileirarImpressao(n->conteudo);
    } else printf("Opção inválida.\n");
}

/* ------------------------------
   Inicialização do FS com diretório raiz
   ------------------------------ */
void iniciarFS() {
    fsRoot = novoNode(NODE_DIR, "");
}

/* ------------------------------
   Menu principal e loop
   ------------------------------ */
int main(void) {
    setlocale(LC_ALL, "pt_BR.UTF-8");
    system("chcp 65001 > nul");
    srand((unsigned)time(NULL));
    iniciarFS();

    int opcao;
    while (1) {
        printf("\n===== SENTINEL OS SIMULATOR (com Memoria, FS e I/O) =====\n");
        printf("Memoria total: %d | Memoria disponivel: %d\n", TOTAL_MEMORIA, memoriaDisponivel);
        printf("1 - Mostrar processos\n");
        printf("2 - Criar processo\n");
        printf("3 - Encerrar processo\n");
        printf("4 - Escalonador (rodar 1 quantum)\n");
        printf("5 - Monitor de ameaças\n");
        printf("6 - Segurança comportamental\n");
        printf("7 - Sistema de arquivos / Cofre\n");
        printf("8 - Processar impressora (imprimir próximo)\n");
        printf("9 - Simular envio de rede\n");
        printf("0 - Sair\n");
        printf("Opção: ");
        if (scanf("%d", &opcao) != 1) { printf("Entrada inválida.\n"); int ch; while ((ch=getchar())!='\n' && ch!=EOF){} continue; }
        switch (opcao) {
            case 1: listarProcessos(); break;
            case 2: criarProcesso(); break;
            case 3: matarProcesso(); break;
            case 4: escalaSimples(); break;
            case 5: monitorAmeacas(); break;
            case 6: segurancaComportamental(); break;
            case 7: acessarCofreMenu(); break;
            case 8: processarImpressora(); break;
            case 9: {
                int c; while ((c=getchar())!='\n' && c!=EOF){}
                char dest[64], msg[128];
                printf("Destino: "); fgets(dest, sizeof(dest), stdin); dest[strcspn(dest, "\n")]='\0';
                printf("Mensagem: "); fgets(msg, sizeof(msg), stdin); msg[strcspn(msg, "\n")]='\0';
                simularRedeEnviar(dest, msg);
                break;
            }
            case 0: printf("Encerrando simulador...\n"); return 0;
            default: printf("Opção inválida.\n");
        }
    }
    return 0;
}
