#ifndef FORMATO_HPP
#define FORMATO_HPP

#include <iomanip>
#include <sstream>
#include <string>

// Pequenos formatadores de texto usados pela simulacao e pelo terminal.

inline std::string numero(double valor, int casas) {
    std::ostringstream saida;
    saida << std::fixed << std::setprecision(casas) << valor;
    return saida.str();
}

// 674.9 -> "11:14.9"
inline std::string minutosSegundos(double segundos) {
    const int minutos = static_cast<int>(segundos) / 60;
    const double resto = segundos - minutos * 60;
    std::ostringstream saida;
    saida << minutos << ':' << std::setfill('0') << std::setw(4) << std::fixed
          << std::setprecision(1) << resto;
    return saida.str();
}

// Largura em caracteres (UTF-8): conta so os bytes que iniciam um caractere,
// para que "Trovão" ocupe 6 colunas e nao 7.
inline int larguraUtf8(const std::string& texto) {
    int largura = 0;
    for (unsigned char c : texto) {
        if ((c & 0xC0) != 0x80) ++largura;
    }
    return largura;
}

inline std::string preencher(const std::string& texto, int largura) {
    const int falta = largura - larguraUtf8(texto);
    return falta > 0 ? texto + std::string(static_cast<std::size_t>(falta), ' ') : texto;
}

#endif
