/* util.c - Utilitarios: entrada de dados, datas, hash */
#include "sistema.h"

void lerStr(const char *prompt, char *buf, size_t tam) {
    printf("%s", prompt);
    if (!fgets(buf, (int)tam, stdin)) { buf[0] = '\0'; return; }
    buf[strcspn(buf, "\n")] = '\0';
}

int lerInt(const char *prompt, int min, int max) {
    char b[64];
    for (;;) {
        printf("%s [%d-%d]: ", prompt, min, max);
        if (!fgets(b, sizeof b, stdin)) exit(0);
        char *fim;
        long v = strtol(b, &fim, 10);
        if (fim != b && (*fim == '\n' || *fim == '\0') && v >= min && v <= max)
            return (int)v;
        puts("Valor invalido.");
    }
}

double lerDouble(const char *prompt, double min) {
    char b[64];
    for (;;) {
        printf("%s: ", prompt);
        if (!fgets(b, sizeof b, stdin)) exit(0);
        for (char *p = b; *p; p++) if (*p == ',') *p = '.';
        char *fim;
        double v = strtod(b, &fim);
        if (fim != b && (*fim == '\n' || *fim == '\0') && v >= min) return v;
        puts("Valor invalido.");
    }
}

void pausar(void) {
    char b[8];
    printf("\nENTER para continuar...");
    if (!fgets(b, sizeof b, stdin)) exit(0);
}

void linha(int n) { for (int i = 0; i < n; i++) putchar('-'); putchar('\n'); }

int hoje(void) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    return (tm->tm_year + 1900) * 10000 + (tm->tm_mon + 1) * 100 + tm->tm_mday;
}

void agora(char *out) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    snprintf(out, 6, "%02d:%02d", tm->tm_hour, tm->tm_min);
}

void fmtData(int d, char *out) {
    if (d == 0) { strcpy(out, "--/--/----"); return; }
    sprintf(out, "%02d/%02d/%04d", d % 100, (d / 100) % 100, d / 10000);
}

/* Converte "dd/mm/aaaa" para AAAAMMDD. Retorna -1 se invalida, 0 se vazia. */
int parseData(const char *s) {
    if (s[0] == '\0') return 0;
    int d, m, a;
    if (sscanf(s, "%d/%d/%d", &d, &m, &a) != 3) return -1;
    if (a < 1900 || a > 2200 || m < 1 || m > 12 || d < 1 || d > 31) return -1;
    return a * 10000 + m * 100 + d;
}

int lerData(const char *prompt) {
    char b[32];
    for (;;) {
        lerStr(prompt, b, sizeof b);
        int d = parseData(b);
        if (d >= 0) return d;
        puts("Data invalida. Use dd/mm/aaaa.");
    }
}

int diasAte(int aaaammdd) {
    struct tm tm = {0};
    tm.tm_year = aaaammdd / 10000 - 1900;
    tm.tm_mon  = (aaaammdd / 100) % 100 - 1;
    tm.tm_mday = aaaammdd % 100;
    tm.tm_hour = 12;
    time_t alvo = mktime(&tm);
    return (int)((alvo - time(NULL)) / 86400);
}

unsigned long hashSenha(const char *s) {
    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char)*s++)) h = ((h << 5) + h) + c;
    return h;
}

int contem(const char *texto, const char *busca) {
    char a[100], b[100];
    size_t i;
    for (i = 0; texto[i] && i < 99; i++) a[i] = (char)tolower((unsigned char)texto[i]);
    a[i] = '\0';
    for (i = 0; busca[i] && i < 99; i++) b[i] = (char)tolower((unsigned char)busca[i]);
    b[i] = '\0';
    return strstr(a, b) != NULL;
}
