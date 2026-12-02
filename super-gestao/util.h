#ifndef UTIL_H
#define UTIL_H
#include "tipos.h"

void lerStr(const char *prompt, char *buf, size_t tam);
int lerInt(const char *prompt, int min, int max);
double lerDouble(const char *prompt, double min);
void pausar(void);
void linha(int n);
int hoje(void);
void agora(char *out);
void fmtData(int d, char *out);
int parseData(const char *s);
int lerData(const char *prompt);
int diasAte(int aaaammdd);
unsigned long hashSenha(const char *s);
int contem(const char *texto, const char *busca);

#endif
