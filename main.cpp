#include "cores.hpp"
#include "demonstracao.hpp"
#include "entrada.hpp"
#include "narrador.hpp"
#include "regulamento.hpp"
#include "relatorio_html.hpp"
#include "simulacao.hpp"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace {
    bool terminalComCor() {
        if (std::getenv("NO_COLOR") != nullptr) return false;
#if defined(__unix__) || defined(__APPLE__)
        return isatty(STDOUT_FILENO) != 0;
#else
        return false;
#endif
    }

    void configurar(ConfigCorrida& config, int& replayMs) {
        using namespace regulamento;
        std::cout << "\n--- Configurar corrida (Enter mantem o valor atual) ---\n";
        config.kmPorVolta = ler_valor("Km por volta", KM_VOLTA_MIN, KM_VOLTA_MAX, config.kmPorVolta);
        config.voltas = ler_valor("Numero de voltas", VOLTAS_MIN, VOLTAS_MAX, config.voltas);
        config.semente = ler_valor("Semente do sorteio", SEMENTE_MIN, SEMENTE_MAX, config.semente);
        replayMs = ler_valor("Replay (ms reais por segundo simulado, 0 = instantaneo)",
                             REPLAY_MIN_MS, REPLAY_MAX_MS, replayMs);

        const int quantidade = ler_valor("Numero de karts", KARTS_MIN, KARTS_MAX,
                                         static_cast<int>(config.karts.size()));
        while (static_cast<int>(config.karts.size()) < quantidade) {
            config.karts.push_back(kartPadrao(static_cast<int>(config.karts.size())));
        }
        config.karts.resize(static_cast<std::size_t>(quantidade), kartPadrao(0));

        for (std::size_t i = 0; i < config.karts.size(); ++i) {
            ConfigKart& k = config.karts[i];
            std::cout << "\nKart " << (i + 1) << "\n";
            k.nome = ler_texto("  Nome", k.nome);
            k.piloto = ler_texto("  Piloto", k.piloto);
            std::cout << "  Cores:";
            for (std::size_t c = 0; c < coresDisponiveis().size(); ++c) {
                std::cout << " " << (c + 1) << "=" << coresDisponiveis()[c].nome;
            }
            std::cout << "\n";
            k.cor = ler_valor("  Cor", 1, static_cast<int>(coresDisponiveis().size()), k.cor + 1) - 1;
            k.perfil.potenciaCv = ler_valor("  Potencia (cv)", POTENCIA_MIN_CV, POTENCIA_MAX_CV, k.perfil.potenciaCv);
            k.perfil.tanqueLitros = ler_valor("  Tanque (L)", TANQUE_MIN_L, TANQUE_MAX_L, k.perfil.tanqueLitros);
            k.perfil.velocidadeMaxKmh = ler_valor("  Velocidade maxima (km/h)", VELOCIDADE_MIN_KMH,
                                                  VELOCIDADE_MAX_KMH, k.perfil.velocidadeMaxKmh);
        }
    }

    void correr(const ConfigCorrida& config, int replayMs, const PainelTerminal& painel) {
        const std::vector<std::string> erros = validar(config);
        if (!erros.empty()) {
            std::cout << "\nConfiguracao recusada:\n";
            for (const std::string& erro : erros) std::cout << "  - " << erro << "\n";
            std::cout << "Ajuste em \"Configurar corrida\" e tente de novo.\n";
            return;
        }
        const ResultadoCorrida resultado = simularCorrida(config);
        painel.reproduzir(resultado, replayMs);
        painel.classificacao(resultado);
        painel.equipes(resultado);
        gerarRelatorioEAvisar(resultado);
    }
}

int main(int argc, char** argv) {
    const bool cores = terminalComCor();
    if (argc > 1 && std::strcmp(argv[1], "--demo") == 0) {
        executarDemonstracao(cores);
        return 0;
    }

    ConfigCorrida config = configuracaoPadrao();
    int replayMs = regulamento::REPLAY_PADRAO_MS;
    PainelTerminal painel(std::cout, cores);

    while (true) {
        painel.configuracao(config);
        std::cout << "\n=== COMETA: SIMULADOR DE CORRIDA E PIT STOP ===\n"
                  << " 1) Iniciar corrida\n"
                  << " 2) Configurar corrida\n"
                  << " 3) Estimativa (voltas por pit, pits e tempo)\n"
                  << " 0) Sair\n";
        const int opcao = ler_valor("Escolha", 0, 3, 1);
        if (!std::cin) break;          // fim da entrada: sai em vez de repetir o padrao

        if (opcao == 0) break;
        if (opcao == 1) correr(config, replayMs, painel);
        if (opcao == 2) configurar(config, replayMs);
        if (opcao == 3) painel.estimativas(config);
    }
    std::cout << "\nAte a proxima corrida!\n";
    return 0;
}
