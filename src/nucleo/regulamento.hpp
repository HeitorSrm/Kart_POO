#ifndef REGULAMENTO_HPP
#define REGULAMENTO_HPP

// Faixas que o programa ACEITA quando o usuario escolhe o perfil de um kart.
// O Kart so exige valores positivos; o regulamento e a regra mais estrita.
// Os valores padrao nao ficam aqui: quem pergunta (o menu) passa o seu.
//
// As constantes sao escritas com ".0" para serem double: ler_valor<T> deduz o T
// pelos argumentos, e misturar int com double nao compila.
namespace regulamento {
    constexpr double POTENCIA_MIN_CV = 10.0;
    constexpr double POTENCIA_MAX_CV = 40.0;

    constexpr double TANQUE_MIN_L = 1.0;
    constexpr double TANQUE_MAX_L = 20.0;

    constexpr int VELOCIDADE_MIN_KMH = 20;
    constexpr int VELOCIDADE_MAX_KMH = 120;
}

#endif
