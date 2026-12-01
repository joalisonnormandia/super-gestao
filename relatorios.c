/* relatorios.c - Relatorios de vendas */
#include "sistema.h"

void relVendasPeriodo(int ini, int fim) {
    double total = 0, lucro = 0, porPag[4] = {0};
    int n = 0, canc = 0;
    linha(70);
    printf("%-8s %-11s %-6s %-14s %-10s %s\n", "VENDA", "DATA", "HORA", "OPERADOR", "PAGTO", "TOTAL");
    linha(70);
    for (int i = 0; i < nVendas; i++) {
        Venda *v = &vendas[i];
        if (v->data < ini || v->data > fim) continue;
        char d[16]; fmtData(v->data, d);
        if (v->cancelada) {
            printf("%06d   %-11s %-6s %-14s %-10s CANCELADA\n", v->id, d, v->hora,
                   v->operador, NOME_PAG[v->pagamento]);
            canc++;
            continue;
        }
        printf("%06d   %-11s %-6s %-14s %-10s %9.2f\n", v->id, d, v->hora,
               v->operador, NOME_PAG[v->pagamento], v->total);
        total += v->total;
        porPag[v->pagamento] += v->total;
        double custo = 0;
        for (int j = 0; j < v->nItens; j++) custo += v->itens[j].qtd * v->itens[j].custo;
        lucro += v->total - custo;
        n++;
    }
    linha(70);
    printf("Vendas validas: %d | Canceladas: %d\n", n, canc);
    printf("Faturamento: R$ %.2f | Lucro bruto estimado: R$ %.2f\n", total, lucro);
    if (n > 0) printf("Ticket medio: R$ %.2f\n", total / n);
    printf("Dinheiro: R$ %.2f | Cartao: R$ %.2f | Pix: R$ %.2f\n",
           porPag[1], porPag[2], porPag[3]);
}

void relMaisVendidos(void) {
    static int qtd[MAX_PROD];
    static double receita[MAX_PROD];
    memset(qtd, 0, sizeof qtd);
    memset(receita, 0, sizeof receita);
    for (int i = 0; i < nVendas; i++) {
        if (vendas[i].cancelada) continue;
        for (int j = 0; j < vendas[i].nItens; j++) {
            int pid = vendas[i].itens[j].produtoId - 1;
            if (pid >= 0 && pid < MAX_PROD) {
                qtd[pid] += vendas[i].itens[j].qtd;
                receita[pid] += vendas[i].itens[j].qtd * vendas[i].itens[j].preco;
            }
        }
    }
    puts("\nTOP 10 PRODUTOS MAIS VENDIDOS");
    linha(60);
    printf("%-4s %-30s %8s %12s\n", "#", "PRODUTO", "QTD", "RECEITA");
    linha(60);
    for (int r = 1; r <= 10; r++) {
        int melhor = -1;
        for (int i = 0; i < nProd; i++)
            if (qtd[i] > 0 && (melhor < 0 || qtd[i] > qtd[melhor])) melhor = i;
        if (melhor < 0) break;
        printf("%-4d %-30.30s %8d %12.2f\n", r, produtos[melhor].nome, qtd[melhor], receita[melhor]);
        qtd[melhor] = 0;
    }
}

void menuRelatorios(void) {
    int op;
    do {
        puts("\n--- RELATORIOS ---");
        puts("1. Vendas de hoje\n2. Vendas por periodo\n3. Estoque baixo / reposicao\n"
             "4. Validade (vencidos e a vencer)\n5. Valor do estoque\n"
             "6. Produtos mais vendidos\n0. Voltar");
        op = lerInt("Opcao", 0, 6);
        switch (op) {
            case 1: relVendasPeriodo(hoje(), hoje()); break;
            case 2: {
                int a = lerData("Data inicial dd/mm/aaaa: ");
                int b = lerData("Data final   dd/mm/aaaa: ");
                relVendasPeriodo(a, b ? b : 99999999);
                break;
            }
            case 3: relEstoqueBaixo(); break;
            case 4: relValidade(); break;
            case 5: relValorEstoque(); break;
            case 6: relMaisVendidos(); break;
        }
    } while (op != 0);
}
