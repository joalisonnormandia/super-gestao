#ifndef TIPOS_H
#define TIPOS_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/* ===================== CONFIGURACOES ===================== */
#define MAX_PROD      1000
#define MAX_CLI        500
#define MAX_FORN       100
#define MAX_VENDAS    5000
#define MAX_USERS       20
#define MAX_ITENS       50

#define ARQ_PROD  "produtos.dat"
#define ARQ_CLI   "clientes.dat"
#define ARQ_FORN  "fornecedores.dat"
#define ARQ_VEND  "vendas.dat"
#define ARQ_USER  "usuarios.dat"

#define NIVEL_ADMIN 1
#define NIVEL_CAIXA 2

/* ===================== ESTRUTURAS ===================== */
typedef struct {
    int id;
    char nome[50];
    char categoria[30];
    int fornecedorId;          /* 0 = nenhum */
    double precoCusto;
    double precoVenda;
    int estoque;
    int estoqueMin;
    int validade;              /* AAAAMMDD, 0 = sem validade */
    int ativo;
} Produto;

typedef struct {
    int id;
    char nome[50];
    char cpf[15];
    char telefone[20];
    int pontos;
    int ativo;
} Cliente;

typedef struct {
    int id;
    char nome[50];
    char cnpj[20];
    char telefone[20];
    int ativo;
} Fornecedor;

typedef struct {
    int produtoId;
    char nome[50];
    int qtd;
    double preco;
    double custo;
} ItemVenda;

typedef struct {
    int id;
    int data;                  /* AAAAMMDD */
    char hora[6];              /* HH:MM */
    int clienteId;             /* 0 = consumidor nao identificado */
    char operador[20];
    int nItens;
    ItemVenda itens[MAX_ITENS];
    double subtotal;
    double desconto;           /* valor em R$ */
    double total;
    int pagamento;             /* 1 dinheiro, 2 cartao, 3 pix */
    double valorPago;
    double troco;
    int pontosGanhos;
    int cancelada;
} Venda;

typedef struct {
    char login[20];
    unsigned long senhaHash;
    int nivel;
    int ativo;
} Usuario;


extern Produto produtos[MAX_PROD];     extern int nProd;
extern Cliente clientes[MAX_CLI];      extern int nCli;
extern Fornecedor fornec[MAX_FORN];    extern int nForn;
extern Venda vendas[MAX_VENDAS];       extern int nVendas;
extern Usuario usuarios[MAX_USERS];    extern int nUsers;
extern Usuario *usuarioAtual;
extern const char *NOME_PAG[];

#endif
