/* vendas.c - Vendas: PDV, cupom e cancelamento */
#include "sistema.h"

void mostrarCarrinho(const Venda *v) {
    puts("\n========== CARRINHO ==========");
    if (v->nItens == 0) { puts("(vazio)"); return; }
    printf("%-3s %-28s %5s %9s %10s\n", "#", "PRODUTO", "QTD", "UNIT", "TOTAL");
    double sub = 0;
    for (int i = 0; i < v->nItens; i++) {
        const ItemVenda *it = &v->itens[i];
        printf("%-3d %-28.28s %5d %9.2f %10.2f\n", i + 1, it->nome, it->qtd,
               it->preco, it->qtd * it->preco);
        sub += it->qtd * it->preco;
    }
    printf("\nSUBTOTAL: R$ %.2f\n", sub);
}

int qtdNoCarrinho(const Venda *v, int prodId) {
    for (int i = 0; i < v->nItens; i++)
        if (v->itens[i].produtoId == prodId) return v->itens[i].qtd;
    return 0;
}

void adicionarItem(Venda *v) {
    if (v->nItens >= MAX_ITENS) { puts("Carrinho cheio."); return; }
    int id = lerInt("Codigo do produto (0 = buscar por nome)", 0, MAX_PROD);
    if (id == 0) { buscarProdNome(); return; }
    Produto *p = buscarProd(id);
    if (!p) { puts("Produto nao encontrado."); return; }
    if (p->validade != 0 && p->validade < hoje()) {
        puts("BLOQUEADO: produto vencido!");
        return;
    }
    int jaTem = qtdNoCarrinho(v, id);
    int disp = p->estoque - jaTem;
    if (disp <= 0) { puts("Sem estoque disponivel."); return; }
    printf("%s - R$ %.2f (disponivel: %d)\n", p->nome, p->precoVenda, disp);
    int q = lerInt("Quantidade", 1, disp);
    for (int i = 0; i < v->nItens; i++) {
        if (v->itens[i].produtoId == id) { v->itens[i].qtd += q; return; }
    }
    ItemVenda *it = &v->itens[v->nItens++];
    it->produtoId = id;
    strcpy(it->nome, p->nome);
    it->qtd = q;
    it->preco = p->precoVenda;
    it->custo = p->precoCusto;
}

void removerItem(Venda *v) {
    if (v->nItens == 0) { puts("Carrinho vazio."); return; }
    int n = lerInt("Numero do item", 1, v->nItens);
    for (int i = n - 1; i < v->nItens - 1; i++) v->itens[i] = v->itens[i + 1];
    v->nItens--;
    puts("Item removido.");
}

void imprimirCupom(const Venda *v) {
    char d[16];
    fmtData(v->data, d);
    puts("\n==========================================");
    puts("            SUPERMERCADO - CUPOM          ");
    puts("==========================================");
    printf("Venda: %06d   %s %s\n", v->id, d, v->hora);
    printf("Operador: %s\n", v->operador);
    if (v->clienteId) {
        Cliente *c = buscarCliId(v->clienteId);
        if (c) printf("Cliente: %s\n", c->nome);
    }
    puts("------------------------------------------");
    for (int i = 0; i < v->nItens; i++)
        printf("%-24.24s %3d x %7.2f %8.2f\n", v->itens[i].nome, v->itens[i].qtd,
               v->itens[i].preco, v->itens[i].qtd * v->itens[i].preco);
    puts("------------------------------------------");
    printf("Subtotal:                       R$ %8.2f\n", v->subtotal);
    printf("Desconto:                       R$ %8.2f\n", v->desconto);
    printf("TOTAL:                          R$ %8.2f\n", v->total);
    printf("Pagamento (%s):            R$ %8.2f\n", NOME_PAG[v->pagamento], v->valorPago);
    printf("Troco:                          R$ %8.2f\n", v->troco);
    if (v->pontosGanhos) printf("Pontos ganhos: %d\n", v->pontosGanhos);
    puts("==========================================");
}

/* Registra a venda: baixa estoque, pontos e grava em disco (usado pelo PDV e pela API) */
void vendas_gravar(Venda *v) {
    /* baixa de estoque */
    for (int i = 0; i < v->nItens; i++) {
        Produto *p = buscarProd(v->itens[i].produtoId);
        if (p) p->estoque -= v->itens[i].qtd;
    }

    v->id = nVendas + 1;
    v->data = hoje();
    agora(v->hora);
    strcpy(v->operador, usuarioAtual->login);
    v->pontosGanhos = 0;
    if (v->clienteId) {
        Cliente *c = buscarCliId(v->clienteId);
        if (c) { v->pontosGanhos = (int)(v->total / 10.0); c->pontos += v->pontosGanhos; }
    }
    v->cancelada = 0;

    vendas[nVendas++] = *v;
    salvarProd(); salvarCli(); salvarVend();
}

void finalizarVenda(Venda *v) {
    if (v->nItens == 0) { puts("Carrinho vazio."); return; }
    if (nVendas >= MAX_VENDAS) { puts("Limite de vendas atingido."); return; }

    v->subtotal = 0;
    for (int i = 0; i < v->nItens; i++) v->subtotal += v->itens[i].qtd * v->itens[i].preco;

    /* cliente */
    char cpf[15];
    lerStr("CPF do cliente (ENTER = sem identificar): ", cpf, sizeof cpf);
    if (cpf[0]) {
        Cliente *c = buscarCliCpf(cpf);
        if (c) { v->clienteId = c->id; printf("Cliente: %s (%d pontos)\n", c->nome, c->pontos); }
        else puts("Cliente nao encontrado, venda sem identificacao.");
    }

    /* desconto */
    int maxDesc = usuarioAtual->nivel == NIVEL_ADMIN ? 100 : 10;
    double pct = 0;
    printf("Desconto percentual (maximo %d%% para seu perfil)\n", maxDesc);
    for (;;) {
        pct = lerDouble("Desconto %", 0);
        if (pct <= maxDesc) break;
        puts("Acima do permitido.");
    }
    v->desconto = v->subtotal * pct / 100.0;
    v->total = v->subtotal - v->desconto;

    printf("\nTOTAL A PAGAR: R$ %.2f\n", v->total);
    puts("1. Dinheiro\n2. Cartao\n3. Pix");
    v->pagamento = lerInt("Forma de pagamento", 1, 3);
    if (v->pagamento == 1) {
        for (;;) {
            v->valorPago = lerDouble("Valor recebido (R$)", 0);
            if (v->valorPago + 0.001 >= v->total) break;
            puts("Valor insuficiente.");
        }
        v->troco = v->valorPago - v->total;
    } else {
        v->valorPago = v->total;
        v->troco = 0;
    }

    vendas_gravar(v);
    imprimirCupom(v);
}

void pdv(void) {
    Venda *v = calloc(1, sizeof(Venda));
    if (!v) { puts("Sem memoria."); return; }
    int op;
    do {
        mostrarCarrinho(v);
        puts("\n1. Adicionar item\n2. Remover item\n3. Finalizar venda\n0. Cancelar venda");
        op = lerInt("Opcao", 0, 3);
        switch (op) {
            case 1: adicionarItem(v); break;
            case 2: removerItem(v); break;
            case 3:
                if (v->nItens == 0) { puts("Carrinho vazio."); break; }
                finalizarVenda(v);
                free(v);
                return;
        }
    } while (op != 0);
    puts("Venda cancelada.");
    free(v);
}

/* Estorna uma venda: devolve estoque e pontos */
void vendas_estornar(Venda *v) {
    for (int i = 0; i < v->nItens; i++) {
        Produto *p = buscarProd(v->itens[i].produtoId);
        if (p) p->estoque += v->itens[i].qtd;
    }
    if (v->clienteId) {
        Cliente *c = buscarCliId(v->clienteId);
        if (c) { c->pontos -= v->pontosGanhos; if (c->pontos < 0) c->pontos = 0; }
    }
    v->cancelada = 1;
    salvarProd(); salvarCli(); salvarVend();
}

void estornarVenda(void) {
    if (nVendas == 0) { puts("Nenhuma venda registrada."); return; }
    int id = lerInt("Numero da venda a cancelar", 1, nVendas);
    Venda *v = &vendas[id - 1];
    if (v->cancelada) { puts("Venda ja cancelada."); return; }
    imprimirCupom(v);
    if (!lerInt("Confirmar cancelamento? (1=sim 0=nao)", 0, 1)) return;
    vendas_estornar(v);
    puts("Venda cancelada e estoque devolvido.");
}

void consultarVenda(void) {
    if (nVendas == 0) { puts("Nenhuma venda registrada."); return; }
    int id = lerInt("Numero da venda", 1, nVendas);
    imprimirCupom(&vendas[id - 1]);
    if (vendas[id - 1].cancelada) puts("*** VENDA CANCELADA ***");
}

void menuVendas(void) {
    int op;
    do {
        puts("\n--- VENDAS ---");
        puts("1. Nova venda (PDV)\n2. Consultar venda\n3. Cancelar venda (admin)\n0. Voltar");
        op = lerInt("Opcao", 0, 3);
        switch (op) {
            case 1: pdv(); break;
            case 2: consultarVenda(); break;
            case 3:
                if (usuarioAtual->nivel != NIVEL_ADMIN) puts("Apenas administradores.");
                else estornarVenda();
                break;
        }
    } while (op != 0);
}
