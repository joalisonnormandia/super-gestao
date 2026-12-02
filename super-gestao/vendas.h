#ifndef VENDAS_H
#define VENDAS_H
#include "tipos.h"

void mostrarCarrinho(const Venda *v);
int qtdNoCarrinho(const Venda *v, int prodId);
void adicionarItem(Venda *v);
void removerItem(Venda *v);
void imprimirCupom(const Venda *v);
void vendas_gravar(Venda *v);
void finalizarVenda(Venda *v);
void pdv(void);
void vendas_estornar(Venda *v);
void estornarVenda(void);
void consultarVenda(void);
void menuVendas(void);

#endif
