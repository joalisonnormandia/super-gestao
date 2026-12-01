#ifndef PRODUTOS_H
#define PRODUTOS_H
#include "tipos.h"

Produto *buscarProd(int id);
void cabecalhoProd(void);
void linhaProd(const Produto *p);
void cadastrarProd(void);
void listarProd(void);
void buscarProdNome(void);
void editarProd(void);
void removerProd(void);
void menuProdutos(void);

#endif
