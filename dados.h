#ifndef DADOS_H
#define DADOS_H
#include "tipos.h"

void salvarArq(const char *arq, const void *dados, size_t tam, int n);
int carregarArq(const char *arq, void *dados, size_t tam, int max);
void salvarProd(void);
void salvarCli(void);
void salvarForn(void);
void salvarVend(void);
void salvarUsers(void);
void carregarTudo(void);

#endif
