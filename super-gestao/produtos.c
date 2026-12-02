/* produtos.c - Cadastro e consulta de produtos */
#include "sistema.h"

Produto *buscarProd(int id) {
    if (id >= 1 && id <= nProd && produtos[id - 1].ativo) return &produtos[id - 1];
    return NULL;
}

void cabecalhoProd(void) {
    linha(98);
    printf("%-5s %-26s %-14s %9s %9s %7s %7s %s\n",
           "COD", "NOME", "CATEGORIA", "CUSTO", "VENDA", "ESTOQ", "MIN", "VALIDADE");
    linha(98);
}

void linhaProd(const Produto *p) {
    char d[16];
    fmtData(p->validade, d);
    printf("%-5d %-26.26s %-14.14s %9.2f %9.2f %7d %7d %s%s\n",
           p->id, p->nome, p->categoria, p->precoCusto, p->precoVenda,
           p->estoque, p->estoqueMin, d,
           p->estoque <= p->estoqueMin ? "  [BAIXO]" : "");
}

void cadastrarProd(void) {
    if (nProd >= MAX_PROD) { puts("Limite de produtos atingido."); return; }
    Produto p; memset(&p, 0, sizeof p);
    p.id = nProd + 1;
    lerStr("Nome: ", p.nome, sizeof p.nome);
    if (p.nome[0] == '\0') { puts("Nome obrigatorio."); return; }
    lerStr("Categoria: ", p.categoria, sizeof p.categoria);
    listarForn();
    p.fornecedorId = lerInt("Codigo do fornecedor (0 = nenhum)", 0, MAX_FORN);
    if (p.fornecedorId && !buscarForn(p.fornecedorId)) {
        puts("Fornecedor inexistente, ficara sem fornecedor.");
        p.fornecedorId = 0;
    }
    p.precoCusto = lerDouble("Preco de custo (R$)", 0);
    p.precoVenda = lerDouble("Preco de venda (R$)", 0.01);
    if (p.precoVenda < p.precoCusto)
        puts("ATENCAO: preco de venda menor que o custo!");
    p.estoque    = lerInt("Estoque inicial", 0, 1000000);
    p.estoqueMin = lerInt("Estoque minimo", 0, 1000000);
    p.validade   = lerData("Validade dd/mm/aaaa (ENTER = sem validade): ");
    p.ativo = 1;
    produtos[nProd++] = p;
    salvarProd();
    printf("Produto cadastrado com codigo %d.\n", p.id);
}

void listarProd(void) {
    cabecalhoProd();
    int c = 0;
    for (int i = 0; i < nProd; i++)
        if (produtos[i].ativo) { linhaProd(&produtos[i]); c++; }
    printf("\n%d produto(s).\n", c);
}

void buscarProdNome(void) {
    char b[50];
    lerStr("Buscar por nome/categoria: ", b, sizeof b);
    cabecalhoProd();
    int c = 0;
    for (int i = 0; i < nProd; i++)
        if (produtos[i].ativo && (contem(produtos[i].nome, b) || contem(produtos[i].categoria, b)))
            { linhaProd(&produtos[i]); c++; }
    printf("\n%d resultado(s).\n", c);
}

void editarProd(void) {
    int id = lerInt("Codigo do produto", 1, MAX_PROD);
    Produto *p = buscarProd(id);
    if (!p) { puts("Produto nao encontrado."); return; }
    cabecalhoProd(); linhaProd(p);
    char b[50];
    lerStr("Novo nome (ENTER mantem): ", b, sizeof b);
    if (b[0]) strcpy(p->nome, b);
    lerStr("Nova categoria (ENTER mantem): ", b, sizeof b);
    if (b[0]) strcpy(p->categoria, b);
    p->precoCusto = lerDouble("Novo preco de custo", 0);
    p->precoVenda = lerDouble("Novo preco de venda", 0.01);
    p->estoqueMin = lerInt("Novo estoque minimo", 0, 1000000);
    salvarProd();
    puts("Produto atualizado.");
}

void removerProd(void) {
    int id = lerInt("Codigo do produto", 1, MAX_PROD);
    Produto *p = buscarProd(id);
    if (!p) { puts("Produto nao encontrado."); return; }
    printf("Remover '%s'? ", p->nome);
    if (lerInt("1=sim 0=nao", 0, 1)) {
        p->ativo = 0;
        salvarProd();
        puts("Produto removido.");
    }
}

void menuProdutos(void) {
    int op;
    do {
        puts("\n--- PRODUTOS / ESTOQUE ---");
        puts("1. Cadastrar\n2. Listar todos\n3. Buscar\n4. Editar\n"
             "5. Entrada/Saida de estoque\n6. Remover\n0. Voltar");
        op = lerInt("Opcao", 0, 6);
        switch (op) {
            case 1: cadastrarProd(); break;
            case 2: listarProd(); break;
            case 3: buscarProdNome(); break;
            case 4: editarProd(); break;
            case 5: ajustarEstoque(); break;
            case 6: removerProd(); break;
        }
    } while (op != 0);
}
