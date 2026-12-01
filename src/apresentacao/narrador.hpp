#ifndef NARRADOR_HPP
#define NARRADOR_HPP

#include "nucleo/simulacao.hpp"

#include <iostream>
#include <string>

// Tudo que aparece no terminal. Ele so LE o resultado da simulacao:
// nenhuma regra da corrida mora aqui.
class PainelTerminal {
public:
    explicit PainelTerminal(std::ostream& saida = std::cout, bool cores = true);

    // textoSemente: "15" ou "sorteada a cada corrida" (quem chama sabe qual dos dois)
    void configuracao(const ConfigCorrida& config, const std::string& textoSemente) const;
    void estimativas(const ConfigCorrida& config) const;

    // Replay progressivo: cada evento aparece na hora certa da corrida, so que
    // acelerado. msPorSegundo = milissegundos reais por segundo simulado
    // (0 = tudo de uma vez). Pausas longas sao limitadas a 600 ms.
    void reproduzir(const ResultadoCorrida& resultado, int msPorSegundo) const;

    void classificacao(const ResultadoCorrida& resultado) const;
    void equipes(const ResultadoCorrida& resultado) const;

private:
    std::string cor(const char* codigo) const;
    std::string reset() const;
    std::string corDoKart(const ConfigKart& kart) const;
    std::string corDaRaridade(Raridade raridade) const;

    std::ostream& saida_;
    bool cores_;
};

#endif
