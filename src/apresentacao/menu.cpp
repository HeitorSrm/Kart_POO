#include "menu.hpp"

#include "cores.hpp"
#include "entrada/entrada.hpp"
#include "narrador.hpp"
#include "relatorio_html.hpp"
#include "nucleo/regulamento.hpp"
#include "nucleo/simulacao.hpp"

#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace {
    // Tudo o que o menu guarda entre uma corrida e outra.
    struct Sessao {
        ConfigCorrida config = configuracaoPadrao();
        std::optional<int> sementeFixa;   // vazio = sortear uma semente nova a cada corrida
        int replayMs = 8;                 // ms reais por segundo simulado
    };

    const std::string SORTEADA = "sorteada a cada corrida";

    int sortearSemente() {
        std::random_device origem;
        std::uniform_int_distribution<int> distribuicao(regulamento::SEMENTE_MIN, regulamento::SEMENTE_MAX);
        return distribuicao(origem);
    }

    // Enter = sortear; um numero = semente fixa (reproduz uma corrida anterior).
    std::optional<int> lerSemente() {
        while (true) {
            const std::string texto = ler_texto("Semente (numero fixo para reproduzir)", SORTEADA);
            if (texto == SORTEADA) return std::nullopt;
            int valor = 0;
            if (!parse_numero(texto, valor)) {
                std::cout << "  entrada invalida: digite so numeros inteiros.\n";
            } else if (!is_between(valor, regulamento::SEMENTE_MIN, regulamento::SEMENTE_MAX)) {
                std::cout << "  fora do regulamento: aceito de " << regulamento::SEMENTE_MIN << " a "
                          << regulamento::SEMENTE_MAX << ".\n";
            } else {
                return valor;
            }
        }
    }

    std::string textoDaSemente(const Sessao& sessao) {
        return sessao.sementeFixa ? std::to_string(*sessao.sementeFixa) : SORTEADA;
    }

    void configurarCorrida(Sessao& sessao) {
        using namespace regulamento;
        std::cout << "\n--- Configurar corrida (Enter mantem o valor atual) ---\n";
        ConfigCorrida& c = sessao.config;
        c.kmPorVolta = ler_valor("Km por volta", KM_VOLTA_MIN, KM_VOLTA_MAX, c.kmPorVolta);
        c.voltas = ler_valor("Numero de voltas", VOLTAS_MIN, VOLTAS_MAX, c.voltas);
        sessao.sementeFixa = lerSemente();
        sessao.replayMs = ler_valor("Replay (ms reais por segundo simulado, 0 = instantaneo)", REPLAY_MIN_MS,
                                    REPLAY_MAX_MS, sessao.replayMs);
    }

    void configurarKarts(Sessao& sessao) {
        using namespace regulamento;
        std::vector<ConfigKart>& karts = sessao.config.karts;
        std::cout << "\n--- Configurar karts (Enter mantem o valor atual) ---\n";
        const int quantidade = ler_valor("Numero de karts", KARTS_MIN, KARTS_MAX, static_cast<int>(karts.size()));
        while (static_cast<int>(karts.size()) < quantidade) {
            karts.push_back(kartPadrao(static_cast<int>(karts.size())));
        }
        karts.resize(static_cast<std::size_t>(quantidade));

        for (std::size_t i = 0; i < karts.size(); ++i) {
            ConfigKart& k = karts[i];
            std::cout << "\nKart " << (i + 1) << "\n";
            k.nome = ler_texto("  Nome", k.nome);
            k.piloto = ler_texto("  Piloto", k.piloto);

            std::cout << "  Cores:";
            for (std::size_t c = 0; c < coresDisponiveis().size(); ++c) {
                std::cout << " " << (c + 1) << "=" << coresDisponiveis()[c].nome;
            }
            std::cout << "\n";
            int atual = 1;
            for (std::size_t c = 0; c < coresDisponiveis().size(); ++c) {
                if (k.cor == coresDisponiveis()[c].nome) atual = static_cast<int>(c) + 1;
            }
            const int escolhida = ler_valor("  Cor", 1, static_cast<int>(coresDisponiveis().size()), atual);
            k.cor = coresDisponiveis()[static_cast<std::size_t>(escolhida - 1)].nome;

            k.perfil.potenciaCv = ler_valor("  Potencia (cv)", POTENCIA_MIN_CV, POTENCIA_MAX_CV, k.perfil.potenciaCv);
            k.perfil.tanqueLitros = ler_valor("  Tanque (L)", TANQUE_MIN_L, TANQUE_MAX_L, k.perfil.tanqueLitros);
            k.perfil.velocidadeMaxKmh = ler_valor("  Velocidade maxima (km/h)", VELOCIDADE_MIN_KMH,
                                                  VELOCIDADE_MAX_KMH, k.perfil.velocidadeMaxKmh);
        }
    }

    void correr(Sessao& sessao, const PainelTerminal& painel) {
        // caso de erro: perfil que nao comporta nem uma volta
        const std::vector<std::string> erros = validar(sessao.config);
        if (!erros.empty()) {
            std::cout << "\nConfiguracao recusada:\n";
            for (const std::string& erro : erros) std::cout << "  - " << erro << "\n";
            std::cout << "Ajuste em \"Configurar karts\" ou \"Configurar corrida\" e tente de novo.\n";
            return;
        }
        sessao.config.semente = sessao.sementeFixa ? *sessao.sementeFixa : sortearSemente();

        const ResultadoCorrida resultado = simularCorrida(sessao.config);
        painel.reproduzir(resultado, sessao.replayMs);
        painel.classificacao(resultado);
        painel.equipes(resultado);
        gerarRelatorioEAvisar(resultado);
    }
}

void executarMenu(bool cores) {
    Sessao sessao;
    const PainelTerminal painel(std::cout, cores);

    while (true) {
        painel.configuracao(sessao.config, textoDaSemente(sessao));
        std::cout << "\n=== COMETA: SIMULADOR DE CORRIDA E PIT STOP ===\n"
                  << " 1) Iniciar corrida\n"
                  << " 2) Configurar corrida\n"
                  << " 3) Configurar karts\n"
                  << " 4) Estimativa (voltas por pit, pits e tempo)\n"
                  << " 0) Sair\n";
        const int opcao = ler_valor("Escolha", 0, 4, 1);
        if (!std::cin) break;   // acabou a entrada: sai em vez de repetir o padrao

        if (opcao == 0) break;
        if (opcao == 1) correr(sessao, painel);
        if (opcao == 2) configurarCorrida(sessao);
        if (opcao == 3) configurarKarts(sessao);
        if (opcao == 4) painel.estimativas(sessao.config);
    }
    std::cout << "\nAte a proxima corrida!\n";
}
