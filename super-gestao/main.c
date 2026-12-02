/* main.c - ponto de entrada: interface web (padrao) ou modo console (--cli) */
#include "sistema.h"

int main(int argc, char **argv) {
    carregarTudo();
    if (argc > 1 && strcmp(argv[1], "--cli") == 0) {
        if (!login()) { puts("Acesso negado."); return 1; }
        menuPrincipal();
        return 0;
    }
    servidor_iniciar(argc > 2 ? atoi(argv[2]) : 8080);   /* ex.: ./supermercado --web 9000 */
    return 0;
}
