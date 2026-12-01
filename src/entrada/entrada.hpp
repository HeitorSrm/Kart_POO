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
// O compilador deduz T pelo tipo da variavel passada em 'valor':
//   int n;    parse_numero("12", n);     // T = int
//   double d; parse_numero("12.5", d);   // T = double
// Tambem da para dizer o tipo na chamada: parse_numero<int>("12", n).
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

// true se minimo <= valor <= maximo. Exige so operator<= do tipo T,
// entao serve para int, double e ate std::string.
template <typename T>
bool is_between(const T& valor, const T& minimo, const T& maximo) {
    return minimo <= valor && valor <= maximo;
}

// Pergunta ate receber um numero COMPLETO dentro de [minimo, maximo].
// Enter (linha vazia) ou fim da entrada devolvem 'padrao': assim o programa
// nunca fica preso repetindo a pergunta quando nao ha mais o que ler.
//
// minimo, maximo e padrao precisam ser do MESMO tipo, porque e por eles que o
// compilador deduz T: ler_valor("Tanque", 1.0, 20.0, 10.0) funciona (double);
// ler_valor("Tanque", 1, 20.0, 10.0) nao compila (int misturado com double).
// 'entrada' e 'saida' valem cin e cout, mas podem ser trocados para testar
// com digitacao falsa (std::istringstream).
template <typename T>
T ler_valor(const std::string& pergunta, T minimo, T maximo, T padrao,
            std::istream& entrada = std::cin, std::ostream& saida = std::cout) {
    if (!is_between(padrao, minimo, maximo)) {
        throw std::invalid_argument("ler_valor: o padrao esta fora do intervalo");
    }
    while (true) {
        saida << pergunta << " [" << minimo << " a " << maximo << ", Enter = " << padrao << "]: ";

        std::string linha;
        if (!std::getline(entrada, linha)) return padrao;                       // acabou a entrada
        if (linha.find_first_not_of(" \t\r") == std::string::npos) return padrao;  // so Enter

        T valor{};
        if (!parse_numero(linha, valor)) {
            saida << "  entrada invalida: digite so um numero (ex.: " << padrao << ").\n";
            continue;
        }
        if (!is_between(valor, minimo, maximo)) {
            saida << "  fora do regulamento: aceito de " << minimo << " a " << maximo << ".\n";
            continue;
        }
        return valor;
    }
}

// Texto livre com valor padrao (Enter ou fim da entrada).
inline std::string ler_texto(const std::string& pergunta, const std::string& padrao,
                             std::istream& entrada = std::cin, std::ostream& saida = std::cout) {
    saida << pergunta << " [Enter = " << padrao << "]: ";
    std::string linha;
    if (!std::getline(entrada, linha)) return padrao;
    const auto inicio = linha.find_first_not_of(" \t\r");
    if (inicio == std::string::npos) return padrao;
    const auto fim = linha.find_last_not_of(" \t\r");
    return linha.substr(inicio, fim - inicio + 1);
}

#endif
