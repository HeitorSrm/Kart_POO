#ifndef ENTRADA_HPP
#define ENTRADA_HPP

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <locale>
#include <sstream>
#include <string>
#include <type_traits>

// Converte o texto INTEIRO para um numero do tipo T (int, double, ...).
// Recusa "", "abc", "12abc" e "NaN"; para tipos inteiros recusa tambem "12.5".
// Em caso de falha devolve false e deixa 'valor' como estava.
//
// T nao pode ser deduzido dos argumentos (ele aparece so no 2o parametro,
// que e uma referencia), entao em geral e dado explicitamente: parse_numero<int>(...).
template <typename T>
bool parse_numero(const std::string& texto, T& valor) {
    static_assert(std::is_arithmetic_v<T>, "parse_numero<T>: T precisa ser numerico");

    std::istringstream entrada{texto};
    entrada.imbue(std::locale::classic());   // ponto decimal, sem depender do sistema

    T lido{};
    entrada >> lido;
    if (!entrada) return false;              // nao leu nenhum numero (ou estourou o tipo)

    entrada >> std::ws;                      // aceita espacos no fim...
    if (!entrada.eof()) return false;        // ...mas nada alem deles ("12abc" cai aqui)

    if constexpr (std::is_floating_point_v<T>) {
        if (!std::isfinite(lido)) return false;   // so existe para double/float
    }

    valor = lido;
    return true;
}

// true se minimo <= valor <= maximo. Exige so operator<= do tipo T.
template <typename T>
bool is_between(const T& valor, const T& minimo, const T& maximo) {
    return minimo <= valor && valor <= maximo;
}

// Pergunta ate receber um numero completo dentro de [minimo, maximo].
// Enter (linha vazia) ou fim da entrada devolvem 'padrao', o que evita laco infinito.
// T e deduzido dos argumentos (int ou double), ex.: ler_valor("Voltas", 2, 60, 12).
template <typename T>
T ler_valor(const std::string& pergunta, T minimo, T maximo, T padrao,
            std::istream& in = std::cin, std::ostream& out = std::cout) {
    if (!is_between(padrao, minimo, maximo)) {
        throw std::invalid_argument("ler_valor: padrao fora do intervalo");
    }
    while (true) {
        out << pergunta << " [" << minimo << " a " << maximo << ", Enter = " << padrao << "]: ";
        std::string linha;
        if (!std::getline(in, linha)) return padrao;
        if (linha.find_first_not_of(" \t\r") == std::string::npos) return padrao;

        T valor{};
        if (!parse_numero(linha, valor)) {
            out << "  entrada invalida: digite so um numero (ex.: " << padrao << ").\n";
            continue;
        }
        if (!is_between(valor, minimo, maximo)) {
            out << "  fora do regulamento: aceito de " << minimo << " a " << maximo << ".\n";
            continue;
        }
        return valor;
    }
}

// Texto livre com valor padrao (Enter ou fim da entrada).
inline std::string ler_texto(const std::string& pergunta, const std::string& padrao,
                             std::istream& in = std::cin, std::ostream& out = std::cout) {
    out << pergunta << " [Enter = " << padrao << "]: ";
    std::string linha;
    if (!std::getline(in, linha)) return padrao;
    const auto ini = linha.find_first_not_of(" \t\r");
    if (ini == std::string::npos) return padrao;
    const auto fim = linha.find_last_not_of(" \t\r");
    return linha.substr(ini, fim - ini + 1);
}

#endif
