/* menu.c - Menu principal do modo console */
#include "sistema.h"

void menuPrincipal(void) {
    int op;
    int admin = usuarioAtual->nivel == NIVEL_ADMIN;
    do {
        printf("\n============ SUPERMERCADO ============\n");
        printf("Usuario: %s (%s)\n", usuarioAtual->login, admin ? "Admin" : "Caixa");
        puts("1. Vendas (PDV)");
        puts("2. Consultar produtos");
        puts("3. Clientes");
        if (admin) {
            puts("4. Produtos / Estoque");
            puts("5. Fornecedores");
            puts("6. Relatorios");
            puts("7. Usuarios");
        } else {
            puts("4. Alterar minha senha");
        }
        puts("0. Sair");
        op = lerInt("Opcao", 0, admin ? 7 : 4);
        switch (op) {
            case 1: menuVendas(); break;
            case 2: buscarProdNome(); pausar(); break;
            case 3: menuClientes(); break;
            case 4: if (admin) menuProdutos(); else alterarMinhaSenha(); break;
            case 5: if (admin) menuForn(); break;
            case 6: if (admin) menuRelatorios(); break;
            case 7: if (admin) menuUsuarios(); break;
        }
    } while (op != 0);
}
