#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ESTADOS 50
#define MAX_SIMBOLOS 10
#define MAX_TRANS 500

char estados[MAX_ESTADOS][10];
char alfabeto[MAX_SIMBOLOS];

int finais[MAX_ESTADOS];
int novosFinais[MAX_ESTADOS];

int numEstados = 0;
int numSimbolos = 0;
int numTransicoes = 0;
int estadoInicial = -1;

typedef struct {
    int origem;
    char simbolo;
    int destino;
} Transicao;

Transicao transicoes[MAX_TRANS];
Transicao novasTransicoes[MAX_TRANS];
int numNovas = 0;

int fecho[MAX_ESTADOS][MAX_ESTADOS];

int buscarEstado(char nome[]){
    for(int i = 0; i < numEstados; i++){
        if(strcmp(estados[i], nome) == 0)
            return i;
    }
    return -1;
}

void inicializar(){
    numEstados = 0;
    numSimbolos = 0;
    numTransicoes = 0;
    numNovas = 0;
    estadoInicial = -1;

    for(int i = 0; i < MAX_ESTADOS; i++){
        finais[i] = 0;
        novosFinais[i] = 0;
        for(int j = 0; j < MAX_ESTADOS; j++)
            fecho[i][j] = 0;
    }
}

void lerArquivo(char nome[]){
    FILE *f = fopen(nome, "r");

    if(!f){
        printf("Erro ao abrir arquivo %s\n", nome);
        return;
    }

    char linha[200];
    int linhaNum = 0;

    while(fgets(linha, 200, f)){
        linhaNum++;
        // Remove o caractere de nova linha
        size_t len = strlen(linha);
        if(len > 0 && linha[len-1] == '\n')
            linha[len-1] = '\0';
        
        // Remove espaços no início
        int i = 0;
        while(linha[i] == ' ' || linha[i] == '\t') i++;
        
        if(linha[i] == '#' || linha[i] == '\0')
            continue;

        char tipo = linha[i];
        
        if(tipo == 'A'){
            char *tok = strtok(linha + i + 2, " \t\n");
            numSimbolos = 0;
            while(tok && numSimbolos < MAX_SIMBOLOS){
                if(strlen(tok) == 1){
                    alfabeto[numSimbolos++] = tok[0];
                }
                tok = strtok(NULL, " \t\n");
            }
        }
        else if(tipo == 'Q'){
            char *tok = strtok(linha + i + 2, " \t\n");
            numEstados = 0;
            while(tok && numEstados < MAX_ESTADOS){
                strcpy(estados[numEstados++], tok);
                tok = strtok(NULL, " \t\n");
            }
        }
        else if(tipo == 'q'){
            char nomeEstado[10];
            sscanf(linha + i + 2, "%s", nomeEstado);
            estadoInicial = buscarEstado(nomeEstado);
            if(estadoInicial == -1){
                printf("Erro na linha %d: estado inicial '%s' nao encontrado\n", linhaNum, nomeEstado);
            }
        }
        else if(tipo == 'F'){
            char *tok = strtok(linha + i + 2, " \t\n");
            for(int j = 0; j < numEstados; j++)
                finais[j] = 0;
            
            while(tok){
                int idx = buscarEstado(tok);
                if(idx != -1)
                    finais[idx] = 1;
                else
                    printf("Erro na linha %d: estado final '%s' nao encontrado\n", linhaNum, tok);
                tok = strtok(NULL, " \t\n");
            }
        }
        else if(tipo == 'T'){
            char origem[10], destino[10];
            char simbolo;
            
            int numLidos = sscanf(linha + i + 2, "%s %c %s", origem, &simbolo, destino);
            if(numLidos != 3){
                printf("Erro na linha %d: formato de transicao invalido\n", linhaNum);
                continue;
            }
            
            int o = buscarEstado(origem);
            int d = buscarEstado(destino);
            
            if(o == -1){
                printf("Erro na linha %d: estado origem '%s' nao encontrado\n", linhaNum, origem);
            }
            if(d == -1){
                printf("Erro na linha %d: estado destino '%s' nao encontrado\n", linhaNum, destino);
            }
            
            if(o != -1 && d != -1){
                transicoes[numTransicoes].origem = o;
                transicoes[numTransicoes].simbolo = simbolo;
                transicoes[numTransicoes].destino = d;
                numTransicoes++;
            }
        }
        else{
            printf("Erro na linha %d: tipo desconhecido '%c'\n", linhaNum, tipo);
        }
    }

    fclose(f);
    
    // Verificações finais
    if(numEstados == 0){
        printf("Erro: Nenhum estado definido\n");
    }
    if(estadoInicial == -1){
        printf("Erro: Estado inicial nao definido\n");
    }
}

void calcularFecho(){
    // Inicializa matriz de fecho
    for(int i = 0; i < numEstados; i++){
        for(int j = 0; j < numEstados; j++){
            fecho[i][j] = 0;
        }
    }
    
    // Calcula fecho-ε para cada estado
    for(int i = 0; i < numEstados; i++){
        int pilha[MAX_ESTADOS];
        int topo = 0;
        
        fecho[i][i] = 1;
        pilha[topo++] = i;
        
        while(topo > 0){
            int atual = pilha[--topo];
            
            for(int t = 0; t < numTransicoes; t++){
                if(transicoes[t].origem == atual && transicoes[t].simbolo == 'e'){
                    int destino = transicoes[t].destino;
                    
                    if(!fecho[i][destino]){
                        fecho[i][destino] = 1;
                        pilha[topo++] = destino;
                    }
                }
            }
        }
    }
}

int existeTransicao(int o, char s, int d){
    for(int i = 0; i < numNovas; i++){
        if(novasTransicoes[i].origem == o &&
           novasTransicoes[i].simbolo == s &&
           novasTransicoes[i].destino == d)
           return 1;
    }
    return 0;
}

void gerarNovasTransicoes(){
    numNovas = 0;
    
    // Para cada estado
    for(int q = 0; q < numEstados; q++){
        // Para cada símbolo do alfabeto (exceto epsilon)
        for(int s = 0; s < numSimbolos; s++){
            char simbolo = alfabeto[s];
            
            if(simbolo == 'e') continue;
            
            // Conjunto de destinos únicos
            int destinos[MAX_ESTADOS];
            int numDestinos = 0;
            
            // Para cada estado p no fecho-ε de q
            for(int p = 0; p < numEstados; p++){
                if(fecho[q][p]){
                    // Procura transições de p com o símbolo atual
                    for(int t = 0; t < numTransicoes; t++){
                        if(transicoes[t].origem == p && transicoes[t].simbolo == simbolo){
                            int destino = transicoes[t].destino;
                            
                            // Verifica se já não adicionou este destino
                            int jaExiste = 0;
                            for(int k = 0; k < numDestinos; k++){
                                if(destinos[k] == destino){
                                    jaExiste = 1;
                                    break;
                                }
                            }
                            
                            if(!jaExiste){
                                destinos[numDestinos++] = destino;
                            }
                        }
                    }
                }
            }
            
            // Adiciona as transições
            for(int k = 0; k < numDestinos; k++){
                if(!existeTransicao(q, simbolo, destinos[k])){
                    novasTransicoes[numNovas].origem = q;
                    novasTransicoes[numNovas].simbolo = simbolo;
                    novasTransicoes[numNovas].destino = destinos[k];
                    numNovas++;
                }
            }
        }
    }
}

void calcularNovosFinais(){
    // Regra do enunciado: 
    // Um estado é final se seu fecho-ε contém pelo menos um estado final do autômato original
    for(int i = 0; i < numEstados; i++){
        novosFinais[i] = 0;
        
        for(int j = 0; j < numEstados; j++){
            if(fecho[i][j] && finais[j]){
                novosFinais[i] = 1;
                break;
            }
        }
    }
}

void gerarSaida(){
    FILE *out = fopen("saida.txt", "w");

    if(!out){
        printf("Erro ao criar arquivo saida.txt\n");
        return;
    }

    fprintf(out, "# Automato Finito Nao Deterministico equivalente sem epsilon\n\n");

    // Escreve alfabeto (excluindo epsilon)
    fprintf(out, "# Alfabeto\nA ");
    for(int i = 0; i < numSimbolos; i++){
        if(alfabeto[i] != 'e')
            fprintf(out, "%c ", alfabeto[i]);
    }
    fprintf(out, "\n\n");

    // Escreve estados
    fprintf(out, "# Estados\nQ ");
    for(int i = 0; i < numEstados; i++)
        fprintf(out, "%s ", estados[i]);
    fprintf(out, "\n\n");

    // Escreve estado inicial
    if(estadoInicial != -1){
        fprintf(out, "# Estado inicial\nq %s\n\n", estados[estadoInicial]);
    }

    // Escreve estados finais
    fprintf(out, "# Estados finais\nF ");
    int temFinal = 0;
    for(int i = 0; i < numEstados; i++){
        if(novosFinais[i]){
            fprintf(out, "%s ", estados[i]);
            temFinal = 1;
        }
    }
    
    if(!temFinal){
        fprintf(out, "(nenhum)");
    }
    fprintf(out, "\n\n");

    // Escreve transições
    fprintf(out, "# Transicoes\n");
    
    // Ordena as transições para facilitar comparação
    for(int i = 0; i < numNovas - 1; i++){
        for(int j = i + 1; j < numNovas; j++){
            if(novasTransicoes[i].origem > novasTransicoes[j].origem ||
               (novasTransicoes[i].origem == novasTransicoes[j].origem && 
                novasTransicoes[i].simbolo > novasTransicoes[j].simbolo) ||
               (novasTransicoes[i].origem == novasTransicoes[j].origem && 
                novasTransicoes[i].simbolo == novasTransicoes[j].simbolo &&
                novasTransicoes[i].destino > novasTransicoes[j].destino)){
                Transicao temp = novasTransicoes[i];
                novasTransicoes[i] = novasTransicoes[j];
                novasTransicoes[j] = temp;
            }
        }
    }
    
    for(int i = 0; i < numNovas; i++){
        fprintf(out, "T %s %c %s\n",
            estados[novasTransicoes[i].origem],
            novasTransicoes[i].simbolo,
            estados[novasTransicoes[i].destino]);
    }

    fclose(out);

    printf("\nAFND sem epsilon gerado em saida.txt\n");
    printf("Resumo:\n");
    printf("- Estados: %d\n", numEstados);
    printf("- Transicoes: %d\n", numNovas);
    printf("- Estados finais: ");
    for(int i = 0; i < numEstados; i++){
        if(novosFinais[i])
            printf("%s ", estados[i]);
    }
    printf("\n");
}

int main(){
    char nome[100];

    inicializar();

    printf("Digite o arquivo de entrada: ");
    scanf("%s", nome);

    lerArquivo(nome);
    
    if(numEstados == 0){
        printf("Erro: Nao foi possivel processar o arquivo. Verifique o formato.\n");
        return 1;
    }
    
    if(estadoInicial == -1){
        printf("Erro: Estado inicial nao definido.\n");
        return 1;
    }

    printf("\nProcessando...\n");
    printf("Estados: %d\n", numEstados);
    printf("Simbolos: %d\n", numSimbolos);
    printf("Transicoes: %d\n", numTransicoes);
    printf("Estado inicial: %s\n", estados[estadoInicial]);

    calcularFecho();
    gerarNovasTransicoes();
    calcularNovosFinais();

    gerarSaida();

    return 0;
}