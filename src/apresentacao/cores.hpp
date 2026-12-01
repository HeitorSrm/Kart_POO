#ifndef CORES_HPP
#define CORES_HPP

#include <array>
#include <string>

// Cores que o usuario escolhe para o kart: nome, codigo ANSI do terminal e cor no HTML.
struct CorKart {
    const char* nome;
    const char* ansi;
    const char* hex;
};

inline const std::array<CorKart, 6>& coresDisponiveis() {
    static const std::array<CorKart, 6> cores{{
        {"azul",     "\033[38;5;33m",  "#3b82f6"},
        {"verde",    "\033[38;5;41m",  "#22c55e"},
        {"vermelho", "\033[38;5;196m", "#ef4444"},
        {"amarelo",  "\033[38;5;220m", "#eab308"},
        {"roxo",     "\033[38;5;135m", "#a855f7"},
        {"laranja",  "\033[38;5;208m", "#f97316"},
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

// Cor em hexadecimal para o HTML; cinza se o nome nao existir.
inline std::string hexDaCor(const std::string& nome) {
    for (const CorKart& cor : coresDisponiveis()) {
        if (nome == cor.nome) return cor.hex;
    }
    return "#94a3b8";
}

#endif
