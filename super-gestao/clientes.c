/* clientes.c - Cadastro de clientes e fidelidade */
#include "sistema.h"

Cliente *buscarCliId(int id) {
    if (id >= 1 && id <= nCli && clientes[id - 1].ativo) return &clientes[id - 1];
    return NULL;
}

Cliente *buscarCliCpf(const char *cpf) {
    for (int i = 0; i < nCli; i++)
        if (clientes[i].ativo && strcmp(clientes[i].cpf, cpf) == 0) return &clientes[i];
    return NULL;
}

void cadastrarCli(void) {
    if (nCli >= MAX_CLI) { puts("Limite atingido."); return; }
    Cliente c; memset(&c, 0, sizeof c);
    c.id = nCli + 1;
    lerStr("Nome: ", c.nome, sizeof c.nome);
    if (c.nome[0] == '\0') { puts("Nome obrigatorio."); return; }
    lerStr("CPF: ", c.cpf, sizeof c.cpf);
    if (c.cpf[0] && buscarCliCpf(c.cpf)) { puts("CPF ja cadastrado."); return; }
    lerStr("Telefone: ", c.telefone, sizeof c.telefone);
    c.ativo = 1;
    clientes[nCli++] = c;
    salvarCli();
    printf("Cliente cadastrado com codigo %d.\n", c.id);
}

void listarCli(void) {
    linha(80);
    printf("%-5s %-30s %-15s %-15s %s\n", "COD", "NOME", "CPF", "TELEFONE", "PONTOS");
    linha(80);
    for (int i = 0; i < nCli; i++)
        if (clientes[i].ativo)
            printf("%-5d %-30.30s %-15s %-15s %d\n", clientes[i].id, clientes[i].nome,
                   clientes[i].cpf, clientes[i].telefone, clientes[i].pontos);
}

void removerCli(void) {
    int id = lerInt("Codigo do cliente", 1, MAX_CLI);
    Cliente *c = buscarCliId(id);
    if (!c) { puts("Nao encontrado."); return; }
    c->ativo = 0;
    salvarCli();
    puts("Cliente removido.");
}

void menuClientes(void) {
    int op;
    do {
        puts("\n--- CLIENTES ---");
        puts("1. Cadastrar\n2. Listar\n3. Remover\n0. Voltar");
        op = lerInt("Opcao", 0, 3);
        switch (op) {
            case 1: cadastrarCli(); break;
            case 2: listarCli(); break;
            case 3: removerCli(); break;
        }
    } while (op != 0);
}
