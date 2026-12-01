#include "simulacao.hpp"

#include "cores.hpp"
#include "kart.hpp"
#include "modelo.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>

namespace {
    const std::array<std::array<std::string, 3>, 4> EQUIPES_INICIAIS{{
        {"Zeca", "Nando", "Tito"},
        {"Juca", "Paco", "Dedé"},
        {"Beto", "Lalá", "Moa"},
        {"Nena", "Vado", "Cléo"},
    }};

    std::string numero(double valor, int casas) {
        std::ostringstream saida;
        saida << std::fixed << std::setprecision(casas) << valor;
        return saida.str();
    }

    std::string minutosSegundos(double segundos) {
        const int minutos = static_cast<int>(segundos) / 60;
        const double resto = segundos - minutos * 60;
        std::ostringstream saida;
        saida << minutos << ':' << std::setfill('0') << std::setw(4) << std::fixed
              << std::setprecision(1) << resto;
        return saida.str();
    }

    std::vector<MembroEquipe> fotografia(const Equipe& equipe) {
        std::vector<MembroEquipe> lista;
        for (Funcao f : todasFuncoes()) lista.push_back(equipe.membro(f));
        return lista;
    }

    std::string motivoDoPit(const Kart& kart, double consumo) {
        if (kart.getCombustivelLitros() < consumo + modelo::RESERVA_L) return "combustivel";
        if (!kart.pressaoSegura()) return "pressao";
        if (!kart.temperaturaSegura()) return "temperatura";
        return "";
    }

    ResultadoKart simularKart(const ConfigCorrida& config, int indice, std::vector<Evento>& eventos) {
        const ConfigKart& ck = config.karts[indice];
        const PerfilKart& perfil = ck.perfil;
        std::mt19937 gerador(static_cast<unsigned>(config.semente) * 100u + static_cast<unsigned>(indice));
        std::uniform_real_distribution<double> variacao(-0.012, 0.012);

        Kart kart(ck.nome, ck.piloto, "CH-00" + std::to_string(indice + 1),
                  coresDisponiveis()[ck.cor].nome, perfil);
        kart.atualizarPressao(modelo::PRESSAO_APOS_PIT_KPA);
        kart.atualizarTemperatura(modelo::TEMPERATURA_APOS_PIT_C);

        Equipe equipe(EQUIPES_INICIAIS[indice % EQUIPES_INICIAIS.size()]);

        ResultadoKart r;
        r.config = ck;
        r.velocidadeMedia = modelo::velocidadeMedia(perfil);
        r.consumoPorVolta = modelo::consumoPorVolta(perfil, config.kmPorVolta);
        r.equipeInicial = fotografia(equipe);

        const double tBase = modelo::tempoDeVolta(perfil, config.kmPorVolta);
        const double consumo = r.consumoPorVolta;

        eventos.push_back({0.0, indice, TipoEvento::Largada,
                           "Largada: " + ck.piloto + ", " + numero(perfil.potenciaCv, 0) + " cv, tanque " +
                               numero(perfil.tanqueLitros, 1) + " L"});

        double inicio = 0.0;
        int desdeOPit = 0;
        for (int n = 1; n <= config.voltas; ++n) {
            const double duracao = tBase * (1.0 + variacao(gerador));
            const double fim = inicio + duracao;

            if (!kart.consumir(consumo)) {
                throw std::logic_error("combustivel insuficiente na volta " + std::to_string(n));
            }
            kart.registrarVolta(duracao);
            ++desdeOPit;
            kart.atualizarPressao(modelo::pressaoPneu(perfil, desdeOPit));
            kart.atualizarTemperatura(modelo::temperaturaMotor(perfil, desdeOPit));

            r.voltas.push_back({n, inicio, fim, duracao, kart.getCombustivelLitros(),
                                kart.pressaoPneu(), kart.temperaturaMotor()});
            eventos.push_back({fim, indice, TipoEvento::Volta,
                               "Volta " + std::to_string(n) + "/" + std::to_string(config.voltas) + "  " +
                                   numero(duracao, 1) + " s   " + numero(kart.getCombustivelLitros(), 2) +
                                   " L   pneu " + numero(kart.pressaoPneu(), 1) + " kPa   motor " +
                                   numero(kart.temperaturaMotor(), 0) + " C"});

            // a cada VOLTAS_POR_SORTEIO voltas, a equipe recebe uma carta nova
            if (n < config.voltas && n % modelo::VOLTAS_POR_SORTEIO == 0) {
                const MembroEquipe carta = sortearMembro(gerador);
                const MembroEquipe anterior = equipe.membro(carta.funcao);
                const bool trocou = equipe.substituirSeMelhor(carta);
                r.sorteios.push_back({n, fim, carta, anterior, trocou});
                eventos.push_back({fim, indice, TipoEvento::Sorteio,
                                   "CARTA " + nomeDaRaridade(carta.raridade) + ": " + carta.nome + " (" +
                                       nomeDaFuncao(carta.funcao) + ") " +
                                       (trocou ? "entra no lugar de " + anterior.nome
                                               : "descartada, " + anterior.nome + " continua")});
            }

            inicio = fim;

            // pit automatico: disparado pelos sensores do Kart (e pelo combustivel)
            if (n < config.voltas) {
                const std::string motivo = motivoDoPit(kart, consumo);
                if (!motivo.empty()) {
                    const double faltante = (config.voltas - n) * consumo + modelo::RESERVA_L;
                    const double litros = std::max(0.0, std::min(perfil.tanqueLitros - kart.getCombustivelLitros(), faltante));
                    const TemposDePit tempos = equipe.calcularServico(litros);

                    PitRegistro pit{};
                    pit.volta = n;
                    pit.inicio = fim;
                    pit.entrada = modelo::tempoEntradaPit();
                    pit.servico = tempos.servicoSegundos;
                    pit.saida = modelo::tempoSaidaPit();
                    pit.total = pit.entrada + pit.servico + pit.saida;
                    pit.fim = fim + pit.total;
                    pit.litros = litros;
                    pit.motivo = motivo;
                    pit.gargalo = tempos.gargalo;
                    pit.tempos = tempos.porFuncao;

                    if (litros > 0.0) kart.abastecer(litros);
                    pit.litrosApos = kart.getCombustivelLitros();
                    kart.atualizarPressao(modelo::PRESSAO_APOS_PIT_KPA);
                    kart.atualizarTemperatura(modelo::TEMPERATURA_APOS_PIT_C);
                    desdeOPit = 0;

                    eventos.push_back({fim, indice, TipoEvento::PitEntrada,
                                       "PIT por " + motivo + ": +" + numero(litros, 2) + " L, servico " +
                                           numero(pit.servico, 1) + " s (gargalo: " + nomeDaFuncao(pit.gargalo) +
                                           "), total " + numero(pit.total, 1) + " s"});
                    eventos.push_back({pit.fim, indice, TipoEvento::PitSaida, "Saiu do pit, de volta a pista"});
                    r.pits.push_back(pit);
                    inicio = pit.fim;
                }
            }
        }

        r.tempoTotal = r.voltas.back().fim;
        r.melhorVolta = kart.getMelhorVolta();
        r.equipeFinal = fotografia(equipe);
        eventos.push_back({r.tempoTotal, indice, TipoEvento::Chegada,
                           "CHEGADA em " + minutosSegundos(r.tempoTotal) + "  (" +
                               std::to_string(r.pits.size()) + " pit" + (r.pits.size() == 1 ? "" : "s") + ")"});
        return r;
    }
}

ConfigCorrida configuracaoPadrao() {
    using namespace regulamento;
    ConfigCorrida c{KM_VOLTA_PADRAO, VOLTAS_PADRAO, SEMENTE_PADRAO, {}};
    c.karts.push_back({"Cometa", "Mario", 0, {30.0, TANQUE_PADRAO_L, VELOCIDADE_PADRAO_KMH}});
    c.karts.push_back({"Brisa", "Lia", 1, {20.0, TANQUE_PADRAO_L, VELOCIDADE_PADRAO_KMH}});
    c.karts.push_back({"Trovao", "Caio", 2, {40.0, TANQUE_PADRAO_L, VELOCIDADE_PADRAO_KMH}});
    return c;
}

std::vector<std::string> validar(const ConfigCorrida& config) {
    std::vector<std::string> erros;
    if (config.karts.empty()) erros.push_back("nenhum kart configurado");
    for (const ConfigKart& k : config.karts) {
        const double precisa = modelo::consumoPorVolta(k.perfil, config.kmPorVolta) + modelo::RESERVA_L;
        if (k.perfil.tanqueLitros < precisa) {
            erros.push_back(k.nome + ": tanque de " + numero(k.perfil.tanqueLitros, 1) +
                            " L nao comporta nem uma volta (precisa de " + numero(precisa, 2) +
                            " L com " + numero(k.perfil.potenciaCv, 0) + " cv)");
        }
    }
    return erros;
}

ResultadoCorrida simularCorrida(const ConfigCorrida& config) {
    const std::vector<std::string> erros = validar(config);
    if (!erros.empty()) throw std::invalid_argument(erros.front());

    ResultadoCorrida resultado;
    resultado.config = config;
    for (std::size_t i = 0; i < config.karts.size(); ++i) {
        resultado.karts.push_back(simularKart(config, static_cast<int>(i), resultado.eventos));
    }

    // todos os karts correm "ao mesmo tempo": junta os eventos e ordena pelo tempo
    // (stable_sort mantem a ordem original entre eventos do mesmo instante)
    std::stable_sort(resultado.eventos.begin(), resultado.eventos.end(),
                     [](const Evento& a, const Evento& b) { return a.tempo < b.tempo; });

    // classificacao: todos dao o mesmo numero de voltas, entao vence o menor tempo total
    resultado.classificacao.resize(resultado.karts.size());
    std::iota(resultado.classificacao.begin(), resultado.classificacao.end(), 0);
    std::stable_sort(resultado.classificacao.begin(), resultado.classificacao.end(),
                     [&](int a, int b) { return resultado.karts[a].tempoTotal < resultado.karts[b].tempoTotal; });
    return resultado;
}

Estimativa estimar(const ConfigCorrida& config, int indiceKart) {
    const PerfilKart& perfil = config.karts.at(indiceKart).perfil;
    Estimativa e{};
    e.velocidadeMedia = modelo::velocidadeMedia(perfil);
    e.tempoDeVolta = modelo::tempoDeVolta(perfil, config.kmPorVolta);
    e.consumoPorVolta = modelo::consumoPorVolta(perfil, config.kmPorVolta);

    // quantas voltas correm ate o pit disparar. Combustivel: a reserva manda. Pneu e motor: o pit
    // so dispara DEPOIS da volta em que a leitura sai da faixa, entao conta-se essa volta tambem.
    const int porTanque = static_cast<int>(std::floor((perfil.tanqueLitros - modelo::RESERVA_L) / e.consumoPorVolta));
    int porPneu = 1, porMotor = 1;
    while (modelo::pressaoPneu(perfil, porPneu) >= 70.0) ++porPneu;
    while (modelo::temperaturaMotor(perfil, porMotor) <= 105.0) ++porMotor;
    e.voltasPorStint = std::max(1, std::min({porTanque, porPneu, porMotor}));
    e.limitante = (e.voltasPorStint == porTanque) ? "combustivel"
                  : (e.voltasPorStint == porPneu) ? "pressao" : "temperatura";

    e.pitsEstimados = std::max(0, (config.voltas + e.voltasPorStint - 1) / e.voltasPorStint - 1);
    const double litrosPorPit = std::min(perfil.tanqueLitros, e.voltasPorStint * e.consumoPorVolta);
    const Equipe comum({"-", "-", "-"});
    const double umPit = modelo::tempoEntradaPit() + comum.calcularServico(litrosPorPit).servicoSegundos +
                         modelo::tempoSaidaPit();
    e.tempoEstimado = config.voltas * e.tempoDeVolta + e.pitsEstimados * umPit;
    return e;
}
