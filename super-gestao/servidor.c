/* servidor.c - servidor HTTP local (so aceita conexoes deste computador) + API JSON da interface web */
#include <stdarg.h>
#include <signal.h>
#include "sistema.h"

#ifdef _WIN32
  #include <winsock2.h>
  typedef SOCKET sock_t;
  #define FECHAR closesocket
  #define strncasecmp _strnicmp
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <strings.h>
  #include <unistd.h>
  typedef int sock_t;
  #define FECHAR close
  #define INVALID_SOCKET (-1)
#endif

#define BUFMAX 65536

/* ---------- buffer de resposta e JSON ---------- */
typedef struct { char *d; size_t n, cap; } Buf;

static void bput(Buf *b, const char *fmt, ...) {
    char t[2048]; va_list a;
    va_start(a, fmt); int n = vsnprintf(t, sizeof t, fmt, a); va_end(a);
    if (n < 0) return;
    if (n >= (int)sizeof t) n = (int)sizeof t - 1;
    if (b->n + (size_t)n + 1 > b->cap) { b->cap = (b->n + (size_t)n + 1) * 2; b->d = realloc(b->d, b->cap); }
    memcpy(b->d + b->n, t, (size_t)n); b->n += (size_t)n; b->d[b->n] = 0;
}

static void bstr(Buf *b, const char *s) {
    bput(b, "\"");
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') bput(b, "\\%c", *s);
        else if ((unsigned char)*s < 32) bput(b, " ");
        else bput(b, "%c", *s);
    }
    bput(b, "\"");
}

static const char *jfind(const char *j, const char *k) {
    char p[40]; snprintf(p, sizeof p, "\"%s\"", k);
    const char *s = strstr(j, p);
    if (!s) return NULL;
    s = strchr(s + strlen(p), ':');
    return s ? s + 1 : NULL;
}

static double jnum(const char *j, const char *k, double def) {
    const char *s = jfind(j, k);
    if (!s) return def;
    while (*s == ' ') s++;
    if (*s == '"') s++;
    return atof(s);
}

static void jtxt(const char *j, const char *k, char *out, size_t n) {
    out[0] = 0;
    const char *s = jfind(j, k);
    if (!s) return;
    while (*s == ' ') s++;
    if (*s != '"') return;
    size_t i = 0;
    for (s++; *s && *s != '"' && i < n - 1; s++) { if (*s == '\\' && s[1]) s++; out[i++] = *s; }
    out[i] = 0;
}

static int erro(Buf *o, int st, const char *m) {
    bput(o, "{\"erro\":"); bstr(o, m); bput(o, "}");
    return st;
}

/* ---------- sessoes ---------- */
static struct { char tok[33]; Usuario *u; } sess[16];
static int nSess = 0;

static Usuario *sessao(const char *tok) {
    for (int i = 0; i < nSess; i++) if (strcmp(sess[i].tok, tok) == 0) return sess[i].u;
    return NULL;
}

static int h_login(Buf *o, const char *b) {
    char l[20], s[40];
    jtxt(b, "login", l, sizeof l); jtxt(b, "senha", s, sizeof s);
    for (int i = 0; i < nUsers; i++) {
        if (!usuarios[i].ativo || strcmp(usuarios[i].login, l) || usuarios[i].senhaHash != hashSenha(s)) continue;
        int k = nSess < 16 ? nSess++ : 0;
        snprintf(sess[k].tok, sizeof sess[k].tok, "%08x%08x%08x%08x",
                 (unsigned)rand(), (unsigned)rand(), (unsigned)rand(), (unsigned)rand());
        sess[k].u = &usuarios[i];
        bput(o, "{\"token\":\"%s\",\"nivel\":%d,\"login\":", sess[k].tok, usuarios[i].nivel);
        bstr(o, l); bput(o, "}");
        return 200;
    }
    return erro(o, 401, "Usuario ou senha incorretos");
}

/* ---------- endpoints ---------- */
static int h_dash(Buf *o) {
    int h = hoje(), n = 0, venc = 0; double fat = 0, vc = 0, vv = 0;
    for (int i = 0; i < nVendas; i++)
        if (vendas[i].data == h && !vendas[i].cancelada) { n++; fat += vendas[i].total; }
    for (int i = 0; i < nProd; i++) {
        Produto *p = &produtos[i];
        if (!p->ativo) continue;
        vc += p->estoque * p->precoCusto; vv += p->estoque * p->precoVenda;
        if (p->validade && p->validade < h && p->estoque > 0) venc++;
    }
    bput(o, "{\"hoje\":{\"vendas\":%d,\"faturamento\":%.2f},\"valorEstoque\":{\"custo\":%.2f,\"venda\":%.2f},"
            "\"vencidos\":%d,\"estoqueBaixo\":[", n, fat, vc, vv, venc);
    int f = 1;
    for (int i = 0; i < nProd; i++) {
        Produto *p = &produtos[i];
        if (!p->ativo || p->estoque > p->estoqueMin) continue;
        if (!f) bput(o, ",");
        f = 0;
        bput(o, "{\"nome\":"); bstr(o, p->nome);
        bput(o, ",\"estoque\":%d,\"minimo\":%d}", p->estoque, p->estoqueMin);
    }
    bput(o, "]}");
    return 200;
}

static int h_prod_lista(Buf *o) {
    int f = 1;
    bput(o, "[");
    for (int i = 0; i < nProd; i++) {
        Produto *p = &produtos[i];
        if (!p->ativo) continue;
        if (!f) bput(o, ",");
        f = 0;
        bput(o, "{\"id\":%d,\"nome\":", p->id); bstr(o, p->nome);
        bput(o, ",\"categoria\":"); bstr(o, p->categoria);
        bput(o, ",\"custo\":%.2f,\"preco\":%.2f,\"estoque\":%d,\"minimo\":%d,\"validade\":%d}",
             p->precoCusto, p->precoVenda, p->estoque, p->estoqueMin, p->validade);
    }
    bput(o, "]");
    return 200;
}

static int h_prod_novo(Buf *o, const char *b) {
    if (nProd >= MAX_PROD) return erro(o, 400, "Limite de produtos atingido");
    Produto p; memset(&p, 0, sizeof p);
    char v[20];
    jtxt(b, "nome", p.nome, sizeof p.nome); jtxt(b, "categoria", p.categoria, sizeof p.categoria);
    jtxt(b, "validade", v, sizeof v);
    if (!p.nome[0]) return erro(o, 400, "Nome obrigatorio");
    p.precoCusto = jnum(b, "custo", 0); p.precoVenda = jnum(b, "preco", 0);
    if (p.precoVenda <= 0) return erro(o, 400, "Preco de venda invalido");
    p.estoque = (int)jnum(b, "estoque", 0); p.estoqueMin = (int)jnum(b, "minimo", 0);
    if (p.estoque < 0 || p.estoqueMin < 0) return erro(o, 400, "Quantidade invalida");
    if ((p.validade = parseData(v)) < 0) return erro(o, 400, "Validade invalida (dd/mm/aaaa)");
    p.id = nProd + 1; p.ativo = 1;
    produtos[nProd++] = p;
    salvarProd();
    bput(o, "{\"id\":%d}", p.id);
    return 200;
}

static int h_prod_rem(Buf *o, const char *b) {
    Produto *p = buscarProd((int)jnum(b, "id", 0));
    if (!p) return erro(o, 404, "Produto nao encontrado");
    p->ativo = 0; salvarProd();
    bput(o, "{\"ok\":true}");
    return 200;
}

static int h_estoque(Buf *o, const char *b) {
    Produto *p = buscarProd((int)jnum(b, "id", 0));
    int q = (int)jnum(b, "qtd", 0);
    if (!p) return erro(o, 404, "Produto nao encontrado");
    if (q == 0) return erro(o, 400, "Quantidade invalida");
    if (p->estoque + q < 0) return erro(o, 400, "Estoque insuficiente para a saida");
    p->estoque += q; salvarProd();
    bput(o, "{\"estoque\":%d}", p->estoque);
    return 200;
}

static int h_vendas_lista(Buf *o) {
    int f = 1;
    bput(o, "[");
    for (int i = nVendas - 1; i >= 0 && i >= nVendas - 30; i--) {
        Venda *v = &vendas[i];
        if (!f) bput(o, ",");
        f = 0;
        bput(o, "{\"id\":%d,\"data\":%d,\"hora\":\"%s\",\"operador\":", v->id, v->data, v->hora);
        bstr(o, v->operador);
        bput(o, ",\"pagamento\":%d,\"total\":%.2f,\"cancelada\":%d}", v->pagamento, v->total, v->cancelada);
    }
    bput(o, "]");
    return 200;
}

static int falha(Venda *v, Buf *o, const char *m) { free(v); return erro(o, 400, m); }

static int h_venda(Buf *o, const char *b) {
    Venda *v = calloc(1, sizeof *v);
    if (!v) return erro(o, 500, "Sem memoria");
    if (nVendas >= MAX_VENDAS) return falha(v, o, "Limite de vendas atingido");
    char msg[100];
    const char *p = jfind(b, "itens");
    while (p && (p = strchr(p, '{'))) {
        const char *e = strchr(p, '}');
        if (!e) break;
        char t[120]; size_t n = (size_t)(e - p);
        if (n >= sizeof t) n = sizeof t - 1;
        memcpy(t, p, n); t[n] = 0; p = e + 1;
        int id = (int)jnum(t, "id", 0), q = (int)jnum(t, "qtd", 0);
        Produto *pr = buscarProd(id);
        if (!pr || q <= 0) return falha(v, o, "Item invalido");
        if (pr->validade && pr->validade < hoje()) {
            snprintf(msg, sizeof msg, "Produto vencido: %.50s", pr->nome); return falha(v, o, msg);
        }
        if (pr->estoque - qtdNoCarrinho(v, id) < q) {
            snprintf(msg, sizeof msg, "Estoque insuficiente: %.50s", pr->nome); return falha(v, o, msg);
        }
        ItemVenda *it = NULL;
        for (int i = 0; i < v->nItens; i++) if (v->itens[i].produtoId == id) it = &v->itens[i];
        if (!it) {
            if (v->nItens >= MAX_ITENS) return falha(v, o, "Carrinho cheio");
            it = &v->itens[v->nItens++];
            it->produtoId = id; strcpy(it->nome, pr->nome);
            it->preco = pr->precoVenda; it->custo = pr->precoCusto;
        }
        it->qtd += q;
    }
    if (v->nItens == 0) return falha(v, o, "Carrinho vazio");
    for (int i = 0; i < v->nItens; i++) v->subtotal += v->itens[i].qtd * v->itens[i].preco;

    double pct = jnum(b, "desconto", 0);
    if (pct < 0 || pct > (usuarioAtual->nivel == NIVEL_ADMIN ? 100 : 10)) return falha(v, o, "Desconto acima do permitido");
    v->desconto = v->subtotal * pct / 100.0;
    v->total = v->subtotal - v->desconto;

    v->pagamento = (int)jnum(b, "pagamento", 1);
    if (v->pagamento < 1 || v->pagamento > 3) return falha(v, o, "Forma de pagamento invalida");
    if (v->pagamento == 1) {
        v->valorPago = jnum(b, "recebido", v->total);
        if (v->valorPago + 0.001 < v->total) return falha(v, o, "Valor recebido insuficiente");
        v->troco = v->valorPago - v->total;
    } else v->valorPago = v->total;

    char cpf[15]; jtxt(b, "cpf", cpf, sizeof cpf);
    if (cpf[0]) { Cliente *c = buscarCliCpf(cpf); if (c) v->clienteId = c->id; }

    vendas_gravar(v);
    bput(o, "{\"id\":%d,\"total\":%.2f,\"troco\":%.2f,\"pontos\":%d}", v->id, v->total, v->troco, v->pontosGanhos);
    free(v);
    return 200;
}

static int h_cancelar(Buf *o, const char *b) {
    int id = (int)jnum(b, "id", 0);
    if (id < 1 || id > nVendas) return erro(o, 404, "Venda nao encontrada");
    if (vendas[id - 1].cancelada) return erro(o, 400, "Venda ja cancelada");
    vendas_estornar(&vendas[id - 1]);
    bput(o, "{\"ok\":true}");
    return 200;
}

/* ---------- roteador ---------- */
static int rota(const char *m, const char *r, const char *tok, const char *b, Buf *o) {
    int post = !strcmp(m, "POST");
    if (post && !strcmp(r, "/api/login")) return h_login(o, b);
    usuarioAtual = sessao(tok);
    if (!usuarioAtual) return erro(o, 401, "Sessao expirada");
    if (!post) {
        if (!strcmp(r, "/api/dashboard")) return h_dash(o);
        if (!strcmp(r, "/api/produtos"))  return h_prod_lista(o);
        if (!strcmp(r, "/api/vendas"))    return h_vendas_lista(o);
        return erro(o, 404, "Rota nao encontrada");
    }
    if (!strcmp(r, "/api/vendas")) return h_venda(o, b);
    if (usuarioAtual->nivel != NIVEL_ADMIN) return erro(o, 403, "Apenas administradores");
    if (!strcmp(r, "/api/produtos"))          return h_prod_novo(o, b);
    if (!strcmp(r, "/api/produtos/remover"))  return h_prod_rem(o, b);
    if (!strcmp(r, "/api/estoque"))           return h_estoque(o, b);
    if (!strcmp(r, "/api/vendas/cancelar"))   return h_cancelar(o, b);
    return erro(o, 404, "Rota nao encontrada");
}

/* ---------- camada HTTP ---------- */
static const char *cabecalho(const char *req, const char *nome) {
    size_t n = strlen(nome);
    const char *p = strstr(req, "\r\n");
    while (p && p[2] != '\r') {
        p += 2;
        if (strncasecmp(p, nome, n) == 0 && p[n] == ':') { p += n + 1; while (*p == ' ') p++; return p; }
        p = strstr(p, "\r\n");
    }
    return NULL;
}

static void enviar(sock_t c, int st, const char *tipo, const char *d, size_t n) {
    char h[256];
    int hl = snprintf(h, sizeof h, "HTTP/1.1 %d OK\r\nContent-Type: %s\r\nContent-Length: %lu\r\nConnection: close\r\n\r\n",
                      st, tipo, (unsigned long)n);
    send(c, h, hl, 0);
    for (size_t env = 0; env < n; ) {
        int r = send(c, d + env, (int)(n - env), 0);
        if (r <= 0) break;
        env += (size_t)r;
    }
}

static void atender(sock_t c) {
    static char req[BUFMAX];
    int total = 0; char *fim = NULL; size_t cl = 0;
    while (total < BUFMAX - 1) {
        int r = recv(c, req + total, BUFMAX - 1 - total, 0);
        if (r <= 0) break;
        total += r; req[total] = 0;
        if (!fim && (fim = strstr(req, "\r\n\r\n"))) {
            const char *h = cabecalho(req, "Content-Length");
            cl = h ? (size_t)atol(h) : 0;
        }
        if (fim && (size_t)(total - (fim + 4 - req)) >= cl) break;
    }
    if (!fim) return;

    char metodo[8] = "", caminho[200] = "", tok[40] = "";
    sscanf(req, "%7s %199s", metodo, caminho);
    char *q = strchr(caminho, '?'); if (q) *q = 0;
    const char *t = cabecalho(req, "X-Token");
    if (t) { size_t i = 0; while (t[i] && t[i] != '\r' && i < sizeof tok - 1) { tok[i] = t[i]; i++; } tok[i] = 0; }

    if (!strcmp(metodo, "GET") && (!strcmp(caminho, "/") || !strcmp(caminho, "/index.html"))) {
        FILE *f = fopen("web/index.html", "rb");
        if (!f) { const char *m = "web/index.html nao encontrado (rode o programa na pasta do projeto)"; enviar(c, 404, "text/plain", m, strlen(m)); return; }
        fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
        char *d = malloc((size_t)n + 1);
        size_t got = d ? fread(d, 1, (size_t)n, f) : 0;
        fclose(f);
        if (d) { enviar(c, 200, "text/html; charset=utf-8", d, got); free(d); }
        return;
    }
    Buf o = {0};
    int st = rota(metodo, caminho, tok, fim + 4, &o);
    enviar(c, st, "application/json; charset=utf-8", o.d ? o.d : "{}", o.d ? o.n : 2);
    free(o.d);
}

void servidor_iniciar(int porta) {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    srand((unsigned)time(NULL) ^ (unsigned)clock());
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    int on = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof on);
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons((unsigned short)porta); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(s, (struct sockaddr *)&a, sizeof a) < 0 || listen(s, 8) < 0) {
        printf("Nao foi possivel abrir a porta %d (ja esta em uso?).\n", porta);
        return;
    }
    printf("\n  Supermercado rodando!  Abra no navegador:  http://localhost:%d\n"
           "  Login inicial: admin / admin123      (Ctrl+C para encerrar)\n\n", porta);
    for (;;) {
        sock_t c = accept(s, NULL, NULL);
        if (c == INVALID_SOCKET) continue;
        atender(c);
        FECHAR(c);
    }
}
