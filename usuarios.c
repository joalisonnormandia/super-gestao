/* usuarios.c - Login e gestao de usuarios */
#include "sistema.h"

int login(void) {
    for (int t = 0; t < 3; t++) {
        char l[20], s[20];
        puts("\n=== SUPERMERCADO - LOGIN ===");
        lerStr("Usuario: ", l, sizeof l);
        lerStr("Senha: ", s, sizeof s);
        for (int i = 0; i < nUsers; i++) {
            if (usuarios[i].ativo && strcmp(usuarios[i].login, l) == 0 &&
                usuarios[i].senhaHash == hashSenha(s)) {
                usuarioAtual = &usuarios[i];
                return 1;
            }
        }
        puts("Usuario ou senha incorretos.");
    }
    return 0;
}

void cadastrarUsuario(void) {
    if (nUsers >= MAX_USERS) { puts("Limite de usuarios atingido."); return; }
    Usuario u; memset(&u, 0, sizeof u);
    lerStr("Login: ", u.login, sizeof u.login);
    if (u.login[0] == '\0') { puts("Login vazio."); return; }
    for (int i = 0; i < nUsers; i++)
        if (strcmp(usuarios[i].login, u.login) == 0) { puts("Login ja existe."); return; }
    char s[20];
    lerStr("Senha: ", s, sizeof s);
    u.senhaHash = hashSenha(s);
    u.nivel = lerInt("Nivel (1=Admin, 2=Caixa)", 1, 2);
    u.ativo = 1;
    usuarios[nUsers++] = u;
    salvarUsers();
    puts("Usuario cadastrado.");
}

void listarUsuarios(void) {
    linha(40);
    printf("%-20s %-10s %s\n", "LOGIN", "NIVEL", "STATUS");
    linha(40);
    for (int i = 0; i < nUsers; i++)
        printf("%-20s %-10s %s\n", usuarios[i].login,
               usuarios[i].nivel == NIVEL_ADMIN ? "Admin" : "Caixa",
               usuarios[i].ativo ? "Ativo" : "Inativo");
}

void desativarUsuario(void) {
    char l[20];
    lerStr("Login a desativar: ", l, sizeof l);
    for (int i = 0; i < nUsers; i++) {
        if (strcmp(usuarios[i].login, l) == 0) {
            if (&usuarios[i] == usuarioAtual) { puts("Voce nao pode desativar a si mesmo."); return; }
            usuarios[i].ativo = 0;
            salvarUsers();
            puts("Usuario desativado.");
            return;
        }
    }
    puts("Usuario nao encontrado.");
}

void alterarMinhaSenha(void) {
    char s[20];
    lerStr("Nova senha: ", s, sizeof s);
    if (s[0] == '\0') { puts("Senha vazia."); return; }
    usuarioAtual->senhaHash = hashSenha(s);
    salvarUsers();
    puts("Senha alterada.");
}

void menuUsuarios(void) {
    int op;
    do {
        puts("\n--- USUARIOS ---");
        puts("1. Cadastrar\n2. Listar\n3. Desativar\n4. Alterar minha senha\n0. Voltar");
        op = lerInt("Opcao", 0, 4);
        switch (op) {
            case 1: cadastrarUsuario(); break;
            case 2: listarUsuarios(); break;
            case 3: desativarUsuario(); break;
            case 4: alterarMinhaSenha(); break;
        }
    } while (op != 0);
}
