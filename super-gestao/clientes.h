#ifndef CLIENTES_H
#define CLIENTES_H
#include "tipos.h"

Cliente *buscarCliId(int id);
Cliente *buscarCliCpf(const char *cpf);
void cadastrarCli(void);
void listarCli(void);
void removerCli(void);
void menuClientes(void);

#endif
