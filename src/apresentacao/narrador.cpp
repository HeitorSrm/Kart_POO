#include "narrador.hpp"

#include "cores.hpp"
#include "util/formato.hpp"

#include <algorithm>
#include <chrono>
#include <thread>

namespace {
    const char* const NEGRITO = "\033[1m";
    const char* const VERMELHO = "\033[91m";
    const char* const CINZA = "\033[90m";
}

PainelTerminal::PainelTerminal(std::ostream& saida, bool cores) : saida_{saida}, cores_{cores} {}

std::string PainelTerminal::cor(const char* codigo) const { return cores_ ? codigo : ""; }
std::string PainelTerminal::reset() const { return cores_ ? "\033[0m" : ""; }

std::string PainelTerminal::corDoKart(const ConfigKart& kart) const {
    return cor(ansiDaCor(kart.cor).c_str());
}

std::string PainelTerminal::corDaRaridade(Raridade raridade) const {
    switch (raridade) {
        case Raridade::Comum:    return cor("\033[90m");
        case Raridade::Raro:     return cor("\033[96m");
        case Raridade::Epico:    return cor("\033[95m");
        case Raridade::Lendario: return cor("\033[93m");
    }
    return "";
}

void PainelTerminal::configuracao(const ConfigCorrida& config, const std::string& textoSemente) const {
    saida_ << "\n" << cor(NEGRITO) << "CONFIGURACAO ATUAL" << reset() << "\n";
    saida_ << "  " << config.voltas << " voltas de " << numero(config.kmPorVolta, 2) << " km"
           << "  |  semente: " << textoSemente << "\n";
    for (const ConfigKart& k : config.karts) {
        saida_ << "  " << corDoKart(k) << preencher(k.nome, 8) << reset()
               << preencher(k.piloto, 7) << " "
               << preencher(k.cor, 9)
               << numero(k.perfil.potenciaCv, 0) << " cv, tanque " << numero(k.perfil.tanqueLitros, 1)
               << " L, max " << k.perfil.velocidadeMaxKmh << " km/h\n";
    }
}

void PainelTerminal::estimativas(const ConfigCorrida& config) const {
    saida_ << "\n" << cor(NEGRITO) << "ESTIMATIVA (equipe Comum, sem sorteios)" << reset() << "\n";
    saida_ << "  " << preencher("kart", 8) << preencher("v.media", 10) << preencher("volta", 9)
           << preencher("L/volta", 9) << preencher("voltas/pit", 21) << preencher("pits", 6) << "tempo\n";
    for (std::size_t i = 0; i < config.karts.size(); ++i) {
        const ConfigKart& k = config.karts[i];
        const Estimativa e = estimar(config, static_cast<int>(i));
        saida_ << "  " << corDoKart(k) << preencher(k.nome, 8) << reset()
               << preencher(numero(e.velocidadeMedia, 1) + " km/h", 10)
               << preencher(numero(e.tempoDeVolta, 1) + " s", 9)
               << preencher(numero(e.consumoPorVolta, 2), 9)
               << preencher(std::to_string(e.voltasPorStint) + " (" + e.limitante + ")", 21)
               << preencher(std::to_string(e.pitsEstimados), 6)
               << minutosSegundos(e.tempoEstimado) << "\n";
    }
}

void PainelTerminal::reproduzir(const ResultadoCorrida& resultado, int msPorSegundo) const {
    saida_ << "\n" << cor(NEGRITO) << "=== CORRIDA (semente " << resultado.config.semente << ") ==="
           << reset() << "\n";
    double anterior = 0.0;
    for (const Evento& e : resultado.eventos) {
        if (msPorSegundo > 0) {
            const double espera = std::min(600.0, (e.tempo - anterior) * msPorSegundo);
            if (espera >= 1.0) {
                saida_.flush();
                std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(espera)));
            }
        }
        anterior = e.tempo;

        const ConfigKart& kart = resultado.config.karts[e.kart];
        std::string estilo, fim;
        if (e.tipo == TipoEvento::PitEntrada) { estilo = cor(VERMELHO); fim = reset(); }
        if (e.tipo == TipoEvento::PitSaida)   { estilo = cor(CINZA); fim = reset(); }
        if (e.tipo == TipoEvento::Chegada)    { estilo = cor(NEGRITO); fim = reset(); }
        if (e.tipo == TipoEvento::Sorteio) {
            // a cor da linha e a da raridade da carta (esta guardada no registro do kart)
            const auto& sorteios = resultado.karts[e.kart].sorteios;
            const auto achado = std::find_if(sorteios.begin(), sorteios.end(), [&](const SorteioRegistro& s) {
                return s.tempo == e.tempo;
            });
            if (achado != sorteios.end()) { estilo = corDaRaridade(achado->carta.raridade); fim = reset(); }
        }

        saida_ << cor(CINZA) << "[" << minutosSegundos(e.tempo) << "] " << reset()
               << corDoKart(kart) << preencher(kart.nome, 8) << reset() << "| "
               << estilo << e.texto << fim << "\n";
    }
    saida_.flush();
}

void PainelTerminal::classificacao(const ResultadoCorrida& resultado) const {
    saida_ << "\n" << cor(NEGRITO) << "CLASSIFICACAO FINAL" << reset() << "\n";
    saida_ << "  " << preencher("pos", 5) << preencher("kart", 8) << preencher("piloto", 8)
           << preencher("tempo", 10) << preencher("dif.", 9) << preencher("pits", 6) << "melhor volta\n";

    const double vencedor = resultado.karts[resultado.classificacao.front()].tempoTotal;
    int posicao = 1;
    for (int indice : resultado.classificacao) {
        const ResultadoKart& r = resultado.karts[indice];
        saida_ << "  " << preencher(std::to_string(posicao++) + "o", 5)
               << corDoKart(r.config) << preencher(r.config.nome, 8) << reset()
               << preencher(r.config.piloto, 8)
               << preencher(minutosSegundos(r.tempoTotal), 10)
               << preencher(r.tempoTotal == vencedor ? "-" : "+" + numero(r.tempoTotal - vencedor, 1) + " s", 9)
               << preencher(std::to_string(r.pits.size()), 6)
               << numero(r.melhorVolta, 1) << " s\n";
    }

    // melhor volta da corrida (min_element) e pits por motivo (count_if)
    const auto melhor = std::min_element(resultado.karts.begin(), resultado.karts.end(),
        [](const ResultadoKart& a, const ResultadoKart& b) { return a.melhorVolta < b.melhorVolta; });
    saida_ << "\n  Melhor volta da corrida: " << numero(melhor->melhorVolta, 1) << " s ("
           << melhor->config.nome << ")\n";

    for (const char* motivo : {"combustivel", "pressao", "temperatura"}) {
        int total = 0;
        for (const ResultadoKart& r : resultado.karts) {
            total += static_cast<int>(std::count_if(r.pits.begin(), r.pits.end(),
                [&](const PitRegistro& p) { return p.motivo == motivo; }));
        }
        saida_ << "  Pits por " << motivo << ": " << total << "\n";
    }
}

void PainelTerminal::equipes(const ResultadoCorrida& resultado) const {
    saida_ << "\n" << cor(NEGRITO) << "EQUIPES NO FIM DA CORRIDA" << reset() << "\n";
    for (int indice : resultado.classificacao) {
        const ResultadoKart& r = resultado.karts[indice];
        saida_ << "  " << corDoKart(r.config) << r.config.nome << reset() << "\n";
        for (std::size_t i = 0; i < r.equipeFinal.size(); ++i) {
            const MembroEquipe& agora = r.equipeFinal[i];
            const bool mudou = agora.nome != r.equipeInicial[i].nome;
            saida_ << "    " << preencher(nomeDaFuncao(agora.funcao), 19)
                   << corDaRaridade(agora.raridade) << preencher(nomeDaRaridade(agora.raridade), 9) << reset()
                   << agora.nome << (mudou ? "  (sorteado na corrida)" : "") << "\n";
        }
    }
}
