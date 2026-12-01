#include <iostream>
#include <random>
#include <string>

#include "entrada/entrada.hpp"
#include "nucleo/equipe.hpp"
#include "nucleo/kart.hpp"
#include "nucleo/regulamento.hpp"

// Mostra a equipe de pit: quem ocupa cada vaga e o tempo de cada funcao.
void mostrarEquipe(const Equipe& equipe, double litros) {
    for (Funcao funcao : todasFuncoes()) {
        const MembroEquipe& m = equipe.membro(funcao);
        std::cout << "  " << nomeDaFuncao(funcao) << ": " << m.nome << " (" << nomeDaRaridade(m.raridade)
                  << ")\n";
    }
    const TemposDePit tempos = equipe.calcularServico(litros);
    std::cout << "  Pit com " << litros << " L: " << tempos.servicoSegundos << " s (gargalo: "
              << nomeDaFuncao(tempos.gargalo) << ")\n";
}

// --demo: mostra como parse_numero<T> aceita ou recusa o texto digitado.
template <typename T>
void testarParse(const std::string& texto) {
    T valor{};
    std::cout << "  \"" << texto << "\" -> ";
    if (parse_numero(texto, valor)) {
        std::cout << "aceito (" << valor << ")\n";
    } else {
        std::cout << "recusado\n";
    }
}

void demonstrarParseNumero() {
    std::cout << "\n--- parse_numero<T> ---\n";
    std::cout << "T = int:\n";
    testarParse<int>("12");
    testarParse<int>("12abc");
    testarParse<int>("12.5");
    std::cout << "T = double:\n";
    testarParse<double>("12.5");
    testarParse<double>("NaN");
    testarParse<double>("");
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--demo") {
        demonstrarParseNumero();
        return 0;
    }

    // O usuario escolhe o perfil do kart; Enter mantem o padrao.
    PerfilKart perfil{};
    perfil.potenciaCv = ler_valor("Potencia (cv)", regulamento::POTENCIA_MIN_CV, regulamento::POTENCIA_MAX_CV, 30.0);
    perfil.tanqueLitros = ler_valor("Tanque (L)", regulamento::TANQUE_MIN_L, regulamento::TANQUE_MAX_L, 10.0);
    perfil.velocidadeMaxKmh = ler_valor("Velocidade maxima (km/h)", regulamento::VELOCIDADE_MIN_KMH,
                                        regulamento::VELOCIDADE_MAX_KMH, 120);

    Kart kart("Cometa", "Mario", "CH-001", "Vermelho", perfil);
    std::cout << "Kart criado com perfil: " << perfil.potenciaCv << " cv, tanque " << perfil.tanqueLitros
              << " L, max " << perfil.velocidadeMaxKmh << " km/h\n\n";

    // --- Equipe de pit (bloco temporario: o menu final substitui isto) ---
    Equipe equipe({"Ana", "Beto", "Cris"});
    const double litros = perfil.tanqueLitros / 2.0;
    std::cout << "Equipe inicial (todos Comuns):\n";
    mostrarEquipe(equipe, litros);

    std::mt19937 gerador(15);
    std::cout << "\nSorteando 6 cartas de novos membros:\n";
    for (int i = 1; i <= 6; ++i) {
        const MembroEquipe carta = sortearMembro(gerador);
        const bool trocou = equipe.substituirSeMelhor(carta);
        std::cout << "  " << i << ". " << carta.nome << " - " << nomeDaFuncao(carta.funcao) << " ("
                  << nomeDaRaridade(carta.raridade) << "): " << (trocou ? "entrou na equipe" : "descartado")
                  << "\n";
    }

    std::cout << "\nEquipe depois das cartas:\n";
    mostrarEquipe(equipe, litros);
    return 0;
}
