/* estoque.c - Controle de estoque: movimentacao, alertas e valorizacao */
#include "sistema.h"

void ajustarEstoque(void) {
    int id = lerInt("Codigo do produto", 1, MAX_PROD);
    Produto *p = buscarProd(id);
    if (!p) { puts("Produto nao encontrado."); return; }
    printf("%s - estoque atual: %d\n", p->nome, p->estoque);
    puts("1. Entrada (compra/reposicao)\n2. Saida (perda/quebra)");
    int t = lerInt("Tipo", 1, 2);
    if (t == 1) {
        int q = lerInt("Quantidade", 1, 1000000);
        p->estoque += q;
        if (lerInt("Atualizar validade? (1=sim 0=nao)", 0, 1))
            p->validade = lerData("Nova validade dd/mm/aaaa: ");
    } else {
        int q = lerInt("Quantidade", 1, p->estoque > 0 ? p->estoque : 1);
        if (q > p->estoque) { puts("Estoque insuficiente."); return; }
        p->estoque -= q;
    }
    salvarProd();
    printf("Novo estoque: %d\n", p->estoque);
}

void relEstoqueBaixo(void) {
    cabecalhoProd();
    int c = 0;
    for (int i = 0; i < nProd; i++)
        if (produtos[i].ativo && produtos[i].estoque <= produtos[i].estoqueMin) {
            linhaProd(&produtos[i]);
            Fornecedor *f = buscarForn(produtos[i].fornecedorId);
            if (f) printf("      -> Fornecedor: %s (%s)\n", f->nome, f->telefone);
            c++;
        }
    printf("\n%d produto(s) com estoque baixo.\n", c);
}

void relValidade(void) {
    int h = hoje(), c = 0;
    puts("\nPRODUTOS VENCIDOS OU A VENCER (30 dias) COM ESTOQUE:");
    cabecalhoProd();
    for (int i = 0; i < nProd; i++) {
        Produto *p = &produtos[i];
        if (!p->ativo || p->validade == 0 || p->estoque <= 0) continue;
        if (p->validade < h) { linhaProd(p); printf("      -> VENCIDO\n"); c++; }
        else {
            int dias = diasAte(p->validade);
            if (dias <= 30) { linhaProd(p); printf("      -> vence em %d dia(s)\n", dias); c++; }
        }
    }
    printf("\n%d produto(s) com alerta de validade.\n", c);
}

void relValorEstoque(void) {
    double custo = 0, venda = 0;
    int unid = 0;
    for (int i = 0; i < nProd; i++)
        if (produtos[i].ativo) {
            custo += produtos[i].estoque * produtos[i].precoCusto;
            venda += produtos[i].estoque * produtos[i].precoVenda;
            unid += produtos[i].estoque;
        }
    printf("Unidades em estoque: %d\n", unid);
    printf("Valor a preco de custo: R$ %.2f\n", custo);
    printf("Valor a preco de venda: R$ %.2f\n", venda);
    printf("Margem potencial:       R$ %.2f\n", venda - custo);
}
