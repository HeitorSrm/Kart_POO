#include <iostream>
#include <string>

#include "entrada/entrada.hpp"
#include "nucleo/regulamento.hpp"
#include "nucleo/simulacao.hpp"
#include "util/formato.hpp"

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

// Pergunta o perfil do primeiro kart; os padroes vem do proprio kart padrao.
void perguntarPerfilDoPrimeiroKart(ConfigCorrida& config) {
    PerfilKart& perfil = config.karts[0].perfil;
    const PerfilKart padrao = perfil;
    std::cout << "Perfil do kart " << config.karts[0].nome << " (Enter = padrao):\n";
    perfil.potenciaCv = ler_valor("  Potencia (cv)", regulamento::POTENCIA_MIN_CV, regulamento::POTENCIA_MAX_CV,
                                  padrao.potenciaCv);
    perfil.tanqueLitros = ler_valor("  Tanque (L)", regulamento::TANQUE_MIN_L, regulamento::TANQUE_MAX_L,
                                    padrao.tanqueLitros);
    perfil.velocidadeMaxKmh = ler_valor("  Velocidade maxima (km/h)", regulamento::VELOCIDADE_MIN_KMH,
                                        regulamento::VELOCIDADE_MAX_KMH, padrao.velocidadeMaxKmh);
    config.semente = ler_valor("  Semente do sorteio", 0, 999999, config.semente);
    std::cout << "\n";
}

void mostrarClassificacao(const ResultadoCorrida& resultado, const std::vector<Estimativa>& estimativas) {
    std::cout << "=== CLASSIFICACAO (" << resultado.config.voltas << " voltas de " << resultado.config.kmPorVolta
              << " km, semente " << resultado.config.semente << ") ===\n";
    std::cout << preencher("Pos", 5) << preencher("Kart", 18) << preencher("Tempo", 10) << preencher("Pits", 6)
              << preencher("Estimado", 18) << "Melhor volta\n";
    int posicao = 1;
    for (int indice : resultado.classificacao) {
        const ResultadoKart& k = resultado.karts[static_cast<std::size_t>(indice)];
        const Estimativa& e = estimativas[static_cast<std::size_t>(indice)];
        std::cout << preencher(std::to_string(posicao++), 5)
                  << preencher(k.config.nome + " (" + k.config.piloto + ")", 18)
                  << preencher(minutosSegundos(k.tempoTotal), 10)
                  << preencher(std::to_string(k.pits.size()), 6)
                  << preencher(std::to_string(e.pitsEstimados) + " (" + e.limitante + ")", 18)
                  << numero(k.melhorVolta, 1) << " s\n";
    }
}

// --eventos: tudo o que aconteceu, na ordem do tempo (todos os karts juntos).
void mostrarEventos(const ResultadoCorrida& resultado) {
    std::cout << "\n=== EVENTOS DA CORRIDA ===\n";
    for (const Evento& e : resultado.eventos) {
        std::cout << "[" << minutosSegundos(e.tempo) << "] "
                  << resultado.config.karts[static_cast<std::size_t>(e.kart)].nome << ": " << e.texto << "\n";
    }
}

int main(int argc, char* argv[]) {
    bool mostrarTodosEventos = false;
    for (int i = 1; i < argc; ++i) {
        const std::string opcao = argv[i];
        if (opcao == "--demo") {
            demonstrarParseNumero();
            return 0;
        }
        if (opcao == "--eventos") mostrarTodosEventos = true;
    }

    ConfigCorrida config = configuracaoPadrao();
    perguntarPerfilDoPrimeiroKart(config);

    // caso de erro: perfil que nao comporta nem uma volta (ex.: 40 cv com tanque de 1 L)
    const std::vector<std::string> erros = validar(config);
    if (!erros.empty()) {
        std::cout << "Configuracao invalida:\n";
        for (const std::string& erro : erros) std::cout << "  - " << erro << "\n";
        return 1;
    }

    std::vector<Estimativa> estimativas;
    for (std::size_t i = 0; i < config.karts.size(); ++i) {
        estimativas.push_back(estimar(config, static_cast<int>(i)));
    }

    const ResultadoCorrida resultado = simularCorrida(config);
    mostrarClassificacao(resultado, estimativas);
    if (mostrarTodosEventos) mostrarEventos(resultado);
    return 0;
}
