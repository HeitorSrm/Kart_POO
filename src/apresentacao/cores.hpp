#ifndef CORES_HPP
#define CORES_HPP

#include <array>
#include <string>

// Cores que o usuario escolhe para o kart: nome e codigo ANSI do terminal.
struct CorKart {
    const char* nome;
    const char* ansi;
};

inline const std::array<CorKart, 6>& coresDisponiveis() {
    static const std::array<CorKart, 6> cores{{
        {"azul",     "\033[38;5;33m"},
        {"verde",    "\033[38;5;41m"},
        {"vermelho", "\033[38;5;196m"},
        {"amarelo",  "\033[38;5;220m"},
        {"roxo",     "\033[38;5;135m"},
        {"laranja",  "\033[38;5;208m"},
    }};
    return cores;
}

// Codigo ANSI da cor com esse nome; texto vazio se o nome nao existir.
inline std::string ansiDaCor(const std::string& nome) {
    for (const CorKart& cor : coresDisponiveis()) {
        if (nome == cor.nome) return cor.ansi;
    }
    return "";
}

#endif
