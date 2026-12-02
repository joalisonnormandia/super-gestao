/* fornecedores.c - Cadastro de fornecedores */
#include "sistema.h"

Fornecedor *buscarForn(int id) {
    if (id >= 1 && id <= nForn && fornec[id - 1].ativo) return &fornec[id - 1];
    return NULL;
}

void cadastrarForn(void) {
    if (nForn >= MAX_FORN) { puts("Limite atingido."); return; }
    Fornecedor f; memset(&f, 0, sizeof f);
    f.id = nForn + 1;
    lerStr("Nome/Razao social: ", f.nome, sizeof f.nome);
    if (f.nome[0] == '\0') { puts("Nome obrigatorio."); return; }
    lerStr("CNPJ: ", f.cnpj, sizeof f.cnpj);
    lerStr("Telefone: ", f.telefone, sizeof f.telefone);
    f.ativo = 1;
    fornec[nForn++] = f;
    salvarForn();
    printf("Fornecedor cadastrado com codigo %d.\n", f.id);
}

void listarForn(void) {
    linha(80);
    printf("%-5s %-34s %-20s %s\n", "COD", "NOME", "CNPJ", "TELEFONE");
    linha(80);
    for (int i = 0; i < nForn; i++)
        if (fornec[i].ativo)
            printf("%-5d %-34.34s %-20s %s\n", fornec[i].id, fornec[i].nome,
                   fornec[i].cnpj, fornec[i].telefone);
}

void removerForn(void) {
    int id = lerInt("Codigo do fornecedor", 1, MAX_FORN);
    Fornecedor *f = buscarForn(id);
    if (!f) { puts("Nao encontrado."); return; }
    f->ativo = 0;
    salvarForn();
    puts("Fornecedor removido.");
}

void menuForn(void) {
    int op;
    do {
        puts("\n--- FORNECEDORES ---");
        puts("1. Cadastrar\n2. Listar\n3. Remover\n0. Voltar");
        op = lerInt("Opcao", 0, 3);
        switch (op) {
            case 1: cadastrarForn(); break;
            case 2: listarForn(); break;
            case 3: removerForn(); break;
        }
    } while (op != 0);
}
