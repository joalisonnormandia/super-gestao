/* dados.c - Dados em memoria e persistencia em arquivos .dat */
#include "sistema.h"

Produto produtos[MAX_PROD];     int nProd = 0;
Cliente clientes[MAX_CLI];      int nCli = 0;
Fornecedor fornec[MAX_FORN];    int nForn = 0;
Venda vendas[MAX_VENDAS];       int nVendas = 0;
Usuario usuarios[MAX_USERS];    int nUsers = 0;
Usuario *usuarioAtual = NULL;
const char *NOME_PAG[] = { "", "Dinheiro", "Cartao", "Pix" };

void salvarArq(const char *arq, const void *dados, size_t tam, int n) {
    FILE *f = fopen(arq, "wb");
    if (!f) { printf("ERRO: nao foi possivel gravar %s\n", arq); return; }
    fwrite(&n, sizeof n, 1, f);
    fwrite(dados, tam, (size_t)n, f);
    fclose(f);
}

int carregarArq(const char *arq, void *dados, size_t tam, int max) {
    FILE *f = fopen(arq, "rb");
    if (!f) return 0;
    int n = 0;
    if (fread(&n, sizeof n, 1, f) != 1 || n < 0 || n > max) { fclose(f); return 0; }
    n = (int)fread(dados, tam, (size_t)n, f);
    fclose(f);
    return n;
}

void salvarProd(void)  { salvarArq(ARQ_PROD, produtos, sizeof(Produto), nProd); }

void salvarCli(void)   { salvarArq(ARQ_CLI, clientes, sizeof(Cliente), nCli); }

void salvarForn(void)  { salvarArq(ARQ_FORN, fornec, sizeof(Fornecedor), nForn); }

void salvarVend(void)  { salvarArq(ARQ_VEND, vendas, sizeof(Venda), nVendas); }

void salvarUsers(void) { salvarArq(ARQ_USER, usuarios, sizeof(Usuario), nUsers); }

void carregarTudo(void) {
    nProd   = carregarArq(ARQ_PROD, produtos, sizeof(Produto), MAX_PROD);
    nCli    = carregarArq(ARQ_CLI, clientes, sizeof(Cliente), MAX_CLI);
    nForn   = carregarArq(ARQ_FORN, fornec, sizeof(Fornecedor), MAX_FORN);
    nVendas = carregarArq(ARQ_VEND, vendas, sizeof(Venda), MAX_VENDAS);
    nUsers  = carregarArq(ARQ_USER, usuarios, sizeof(Usuario), MAX_USERS);
    if (nUsers == 0) {
        strcpy(usuarios[0].login, "admin");
        usuarios[0].senhaHash = hashSenha("admin123");
        usuarios[0].nivel = NIVEL_ADMIN;
        usuarios[0].ativo = 1;
        nUsers = 1;
        salvarUsers();
    }
}
