#ifndef MODELO_HPP
#define MODELO_HPP

#include "regulamento.hpp"

#include <algorithm>

// Modelo fisico simplificado (escala de jogo, nao de engenharia).
// Todas as constantes ficam aqui para ajustar o equilibrio em um so lugar.
namespace modelo {
    // velocidade media: cresce com a potencia, mas com retorno decrescente
    constexpr double V_MAX_KMH = 90.0;
    constexpr double K_CV = 15.0;

    // consumo (L/km): base + parcela que cresce com o QUADRADO da potencia
    constexpr double CONSUMO_BASE = 0.4;
    constexpr double CONSUMO_QUAD = 0.0016;
    constexpr double RESERVA_L = 0.15;

    // desgaste desde o ultimo pit
    constexpr double PRESSAO_APOS_PIT_KPA = 84.0;
    constexpr double TEMPERATURA_APOS_PIT_C = 90.0;

    // pit lane: limite de velocidade e distancias de entrada/saida
    constexpr double LIMITE_PIT_KMH = 30.0;
    constexpr double DIST_ENTRADA_KM = 0.060;
    constexpr double DIST_SAIDA_KM = 0.050;

    constexpr int VOLTAS_POR_SORTEIO = 2;

    inline double velocidadeMedia(const PerfilKart& p) {
        const double v = V_MAX_KMH * p.potenciaCv / (p.potenciaCv + K_CV);
        return std::min(v, static_cast<double>(p.velocidadeMaxKmh));
    }

    inline double consumoPorVolta(const PerfilKart& p, double kmPorVolta) {
        return (CONSUMO_BASE + CONSUMO_QUAD * p.potenciaCv * p.potenciaCv) * kmPorVolta;
    }

    inline double tempoDeVolta(const PerfilKart& p, double kmPorVolta) {
        return kmPorVolta / velocidadeMedia(p) * 3600.0;
    }

    inline double pressaoPneu(const PerfilKart& p, int voltasDesdeOPit) {
        return PRESSAO_APOS_PIT_KPA - 2.0 * (velocidadeMedia(p) / 50.0) * voltasDesdeOPit;
    }

    inline double temperaturaMotor(const PerfilKart& p, int voltasDesdeOPit) {
        return TEMPERATURA_APOS_PIT_C + (3.0 + 0.1 * p.potenciaCv) * voltasDesdeOPit;
    }

    inline double tempoEntradaPit() { return DIST_ENTRADA_KM / LIMITE_PIT_KMH * 3600.0; }
    inline double tempoSaidaPit() { return DIST_SAIDA_KM / LIMITE_PIT_KMH * 3600.0; }
}

#endif
