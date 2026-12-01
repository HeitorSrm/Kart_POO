#include "equipe.hpp"
#include "sorteio.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace {
    constexpr double TEMPO_FIXO_ABASTECER_S = 6.0;
    constexpr double SEGUNDOS_POR_LITRO = 3.0;
    constexpr double BASE_TROCADOR_S = 20.0;
    constexpr double BASE_MACAQUEIRO_S = 18.0;
    constexpr double PISO_S = 2.5;          // nenhuma funcao fica abaixo disso
    constexpr double PESO_GARGALO = 0.7;    // 70% gargalo + 30% media

    double tempoBase(Funcao funcao, double litros) {
        switch (funcao) {
            case Funcao::Abastecedor: return TEMPO_FIXO_ABASTECER_S + SEGUNDOS_POR_LITRO * litros;
            case Funcao::Trocador:    return BASE_TROCADOR_S;
            case Funcao::Macaqueiro:  return BASE_MACAQUEIRO_S;
        }
        return 0.0;
    }
}

const std::array<Funcao, 3>& todasFuncoes() {
    static const std::array<Funcao, 3> funcoes{Funcao::Abastecedor, Funcao::Trocador, Funcao::Macaqueiro};
    return funcoes;
}

std::string nomeDaFuncao(Funcao funcao) {
    switch (funcao) {
        case Funcao::Abastecedor: return "Abastecedor";
        case Funcao::Trocador:    return "Trocador de pneus";
        case Funcao::Macaqueiro:  return "Macaqueiro";
    }
    return "?";
}

std::string chaveDaFuncao(Funcao funcao) {
    switch (funcao) {
        case Funcao::Abastecedor: return "abastecedor";
        case Funcao::Trocador:    return "trocador";
        case Funcao::Macaqueiro:  return "macaqueiro";
    }
    return "?";
}

std::string nomeDaRaridade(Raridade raridade) {
    switch (raridade) {
        case Raridade::Comum:    return "Comum";
        case Raridade::Raro:     return "Raro";
        case Raridade::Epico:    return "Épico";
        case Raridade::Lendario: return "Lendário";
    }
    return "?";
}

int reducaoSegundos(Raridade raridade) {
    switch (raridade) {
        case Raridade::Comum:    return 0;
        case Raridade::Raro:     return 2;
        case Raridade::Epico:    return 5;
        case Raridade::Lendario: return 8;
    }
    return 0;
}

int chancaPercentual(Raridade raridade) {
    switch (raridade) {
        case Raridade::Comum:    return 60;
        case Raridade::Raro:     return 27;
        case Raridade::Epico:    return 10;
        case Raridade::Lendario: return 3;
    }
    return 0;
}

Equipe::Equipe(const std::array<std::string, 3>& nomesIniciais) {
    const auto& funcoes = todasFuncoes();
    for (std::size_t i = 0; i < funcoes.size(); ++i) {
        membros_[funcoes[i]] = MembroEquipe{nomesIniciais[i], funcoes[i], Raridade::Comum};
    }
}

const MembroEquipe& Equipe::membro(Funcao funcao) const {
    return membros_.at(funcao);
}

bool Equipe::substituirSeMelhor(const MembroEquipe& candidato) {
    MembroEquipe& atual = membros_.at(candidato.funcao);
    if (static_cast<int>(candidato.raridade) <= static_cast<int>(atual.raridade)) {
        return false;   // empate ou pior: a carta e descartada
    }
    atual = candidato;
    return true;
}

TemposDePit Equipe::calcularServico(double litros) const {
    if (litros < 0.0) throw std::invalid_argument("calcularServico: litros negativos");

    TemposDePit tempos{};
    for (const auto& [funcao, membro] : membros_) {
        tempos.porFuncao[funcao] =
            std::max(PISO_S, tempoBase(funcao, litros) - reducaoSegundos(membro.raridade));
    }

    // gargalo = a funcao mais lenta (max_element); media = accumulate / 3
    const auto lenta = std::max_element(
        tempos.porFuncao.begin(), tempos.porFuncao.end(),
        [](const auto& a, const auto& b) { return a.second < b.second; });
    const double soma = std::accumulate(
        tempos.porFuncao.begin(), tempos.porFuncao.end(), 0.0,
        [](double acumulado, const auto& par) { return acumulado + par.second; });
    const double media = soma / static_cast<double>(tempos.porFuncao.size());

    tempos.gargalo = lenta->first;
    tempos.servicoSegundos = PESO_GARGALO * lenta->second + (1.0 - PESO_GARGALO) * media;
    return tempos;
}

MembroEquipe sortearMembro(std::mt19937& gerador) {
    static const char* const NOMES[] = {"Rita", "Bia", "Caco", "Duda", "Fabi", "Gui", "Hugo", "Iara",
                                        "Jonas", "Kelly", "Leo", "Maya", "Nico", "Olga", "Pedro",
                                        "Quico", "Rafa", "Sara", "Teo", "Vivi"};
    static const char* const SOBRENOMES[] = {"Alves", "Souza", "Lima", "Costa", "Rocha", "Dias", "Nunes"};
    static const char* const APELIDOS[] = {"Raio", "Foguete", "Mestre", "Flash", "Ás", "Relâmpago"};

    SorteioPonderado<Raridade> raridades;      // tipo 1: enum de raridade
    for (Raridade r : {Raridade::Comum, Raridade::Raro, Raridade::Epico, Raridade::Lendario}) {
        raridades.adicionar(r, chancaPercentual(r));
    }
    SorteioPonderado<Funcao> vagas;            // tipo 2: enum de funcao (pesos iguais)
    for (Funcao f : todasFuncoes()) vagas.adicionar(f, 1.0);

    SorteioPonderado<std::string> nomes, sobrenomes, apelidos;   // tipo 3: texto
    for (const char* n : NOMES) nomes.adicionar(n, 1.0);
    for (const char* s : SOBRENOMES) sobrenomes.adicionar(s, 1.0);
    for (const char* a : APELIDOS) apelidos.adicionar(a, 1.0);

    MembroEquipe novo;
    novo.raridade = raridades.sortear(gerador);
    novo.funcao = vagas.sortear(gerador);
    novo.nome = nomes.sortear(gerador);
    if (novo.raridade >= Raridade::Epico) {
        novo.nome += " \"" + apelidos.sortear(gerador) + "\"";
    }
    novo.nome += " " + sobrenomes.sortear(gerador);
    return novo;
}
