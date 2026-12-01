#ifndef REGULAMENTO_HPP
#define REGULAMENTO_HPP

// Caracteristicas de um kart. Antes viviam como numeros fixos dentro do Kart
// (120 km/h, 10 L, 5 L iniciais); agora cada kart nasce com o seu perfil.
struct PerfilKart {
    double potenciaCv;
    double tanqueLitros;
    int velocidadeMaxKmh;
};

// Faixas validas aceitas pelo programa (usadas pelo menu e pela validacao).
namespace regulamento {
    constexpr double POTENCIA_MIN_CV = 10.0;
    constexpr double POTENCIA_MAX_CV = 40.0;
    constexpr double POTENCIA_PADRAO_CV = 30.0;

    constexpr double TANQUE_MIN_L = 1.0;
    constexpr double TANQUE_MAX_L = 20.0;
    constexpr double TANQUE_PADRAO_L = 5.0;

    constexpr int VELOCIDADE_MIN_KMH = 20;
    constexpr int VELOCIDADE_MAX_KMH = 120;
    constexpr int VELOCIDADE_PADRAO_KMH = 90;

    constexpr double KM_VOLTA_MIN = 0.2;
    constexpr double KM_VOLTA_MAX = 5.0;
    constexpr double KM_VOLTA_PADRAO = 0.8;

    constexpr int VOLTAS_MIN = 2;
    constexpr int VOLTAS_MAX = 60;
    constexpr int VOLTAS_PADRAO = 12;

    constexpr int KARTS_MIN = 1;
    constexpr int KARTS_MAX = 4;
    constexpr int KARTS_PADRAO = 3;

    constexpr int SEMENTE_MIN = 0;
    constexpr int SEMENTE_MAX = 999999;
    constexpr int SEMENTE_PADRAO = 15;

    constexpr int REPLAY_MIN_MS = 0;
    constexpr int REPLAY_MAX_MS = 100;
    constexpr int REPLAY_PADRAO_MS = 8;
}

#endif
