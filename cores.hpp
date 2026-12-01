#ifndef CORES_HPP
#define CORES_HPP

#include <array>

// Cores escolhidas no menu: nome, cor no HTML e codigo ANSI do terminal.
struct CorKart {
    const char* nome;
    const char* hex;
    const char* ansi;
};

inline const std::array<CorKart, 6>& coresDisponiveis() {
    static const std::array<CorKart, 6> cores{{
        {"azul",     "#3b82f6", "\033[38;5;33m"},
        {"verde",    "#22c55e", "\033[38;5;41m"},
        {"vermelho", "#ef4444", "\033[38;5;196m"},
        {"amarelo",  "#eab308", "\033[38;5;220m"},
        {"roxo",     "#a855f7", "\033[38;5;135m"},
        {"laranja",  "#f97316", "\033[38;5;208m"},
    }};
    return cores;
}

#endif
