#include "relatorio_html.hpp"

#include "cores.hpp"
#include "formato.hpp"
#include "modelo.hpp"

#include <fstream>
#include <sstream>

namespace {
    const char* const MARCADOR = "/*__DADOS__*/";

    // texto JSON seguro; "<" vira < para o texto nunca fechar o <script> por acidente
    std::string texto(const std::string& valor) {
        std::string saida = "\"";
        for (unsigned char c : valor) {
            switch (c) {
                case '"':  saida += "\\\""; break;
                case '\\': saida += "\\\\"; break;
                case '\n': saida += "\\n"; break;
                case '<':  saida += "\\u003c"; break;
                default:
                    if (c < 0x20) saida += ' ';
                    else saida += static_cast<char>(c);
            }
        }
        return saida + "\"";
    }

    std::string booleano(bool valor) { return valor ? "true" : "false"; }

    const char* corDaRaridade(Raridade r) {
        switch (r) {
            case Raridade::Comum:    return "#94a3b8";
            case Raridade::Raro:     return "#38bdf8";
            case Raridade::Epico:    return "#a855f7";
            case Raridade::Lendario: return "#fbbf24";
        }
        return "#94a3b8";
    }

    std::string membro(const MembroEquipe& m) {
        return "{\"nome\":" + texto(m.nome) + ",\"r\":" + std::to_string(static_cast<int>(m.raridade)) + "}";
    }

    std::string equipe(const std::vector<MembroEquipe>& lista) {
        std::string saida = "{";
        for (std::size_t i = 0; i < lista.size(); ++i) {
            if (i) saida += ",";
            saida += "\"" + chaveDaFuncao(lista[i].funcao) + "\":" + membro(lista[i]);
        }
        return saida + "}";
    }

    std::string kartEmJson(const ResultadoKart& r, int indice) {
        std::ostringstream j;
        j << "{\"id\":" << indice << ",\"nome\":" << texto(r.config.nome)
          << ",\"piloto\":" << texto(r.config.piloto)
          << ",\"cor\":" << texto(coresDisponiveis()[r.config.cor].hex)
          << ",\"potencia\":" << numero(r.config.perfil.potenciaCv, 1)
          << ",\"tanque\":" << numero(r.config.perfil.tanqueLitros, 1)
          << ",\"vMedia\":" << numero(r.velocidadeMedia, 1)
          << ",\"consumoVolta\":" << numero(r.consumoPorVolta, 2)
          << ",\"crewInicial\":" << equipe(r.equipeInicial) << ",\"laps\":[";
        for (std::size_t i = 0; i < r.voltas.size(); ++i) {
            const VoltaRegistro& v = r.voltas[i];
            j << (i ? "," : "") << "{\"n\":" << v.numero << ",\"inicio\":" << numero(v.inicio, 2)
              << ",\"fim\":" << numero(v.fim, 2) << ",\"dur\":" << numero(v.duracao, 2)
              << ",\"litros\":" << numero(v.litros, 2) << ",\"pneu\":" << numero(v.pressao, 1)
              << ",\"temp\":" << numero(v.temperatura, 1) << "}";
        }
        j << "],\"pits\":[";
        for (std::size_t i = 0; i < r.pits.size(); ++i) {
            const PitRegistro& p = r.pits[i];
            j << (i ? "," : "") << "{\"lap\":" << p.volta << ",\"inicio\":" << numero(p.inicio, 2)
              << ",\"fim\":" << numero(p.fim, 2) << ",\"entrada\":" << numero(p.entrada, 1)
              << ",\"servico\":" << numero(p.servico, 1) << ",\"saida\":" << numero(p.saida, 1)
              << ",\"total\":" << numero(p.total, 1) << ",\"litros\":" << numero(p.litros, 2)
              << ",\"motivo\":" << texto(p.motivo) << ",\"gargalo\":" << texto(chaveDaFuncao(p.gargalo))
              << ",\"tempos\":{";
            bool primeiro = true;
            for (const auto& [funcao, segundos] : p.tempos) {
                j << (primeiro ? "" : ",") << "\"" << chaveDaFuncao(funcao) << "\":" << numero(segundos, 1);
                primeiro = false;
            }
            j << "},\"apos\":{\"litros\":" << numero(p.litrosApos, 2)
              << ",\"pneu\":" << numero(modelo::PRESSAO_APOS_PIT_KPA, 1)
              << ",\"temp\":" << numero(modelo::TEMPERATURA_APOS_PIT_C, 1) << "}}";
        }
        j << "],\"draws\":[";
        for (std::size_t i = 0; i < r.sorteios.size(); ++i) {
            const SorteioRegistro& s = r.sorteios[i];
            j << (i ? "," : "") << "{\"lap\":" << s.volta << ",\"t\":" << numero(s.tempo, 2)
              << ",\"funcao\":" << texto(chaveDaFuncao(s.carta.funcao))
              << ",\"r\":" << static_cast<int>(s.carta.raridade) << ",\"nome\":" << texto(s.carta.nome)
              << ",\"mudou\":" << booleano(s.trocou) << ",\"antes\":" << membro(s.anterior) << "}";
        }
        j << "],\"total\":" << numero(r.tempoTotal, 2) << "}";
        return j.str();
    }
}

std::string resultadoEmJson(const ResultadoCorrida& resultado) {
    std::ostringstream j;
    j << "{\"corrida\":{\"voltas\":" << resultado.config.voltas
      << ",\"kmVolta\":" << numero(resultado.config.kmPorVolta, 2)
      << ",\"semente\":" << resultado.config.semente
      << ",\"limitePit\":" << numero(modelo::LIMITE_PIT_KMH, 1)
      << ",\"voltasPorSorteio\":" << modelo::VOLTAS_POR_SORTEIO << "},\"raridades\":[";
    int id = 0;
    for (Raridade r : {Raridade::Comum, Raridade::Raro, Raridade::Epico, Raridade::Lendario}) {
        j << (id ? "," : "") << "{\"id\":" << id << ",\"nome\":" << texto(nomeDaRaridade(r))
          << ",\"cor\":" << texto(corDaRaridade(r)) << ",\"bonus\":" << reducaoSegundos(r)
          << ",\"chance\":" << chancaPercentual(r) << "}";
        ++id;
    }
    j << "],\"funcoes\":[";
    bool primeira = true;
    for (Funcao f : todasFuncoes()) {
        j << (primeira ? "" : ",") << "{\"id\":" << texto(chaveDaFuncao(f))
          << ",\"nome\":" << texto(nomeDaFuncao(f)) << "}";
        primeira = false;
    }
    j << "],\"karts\":[";
    for (std::size_t i = 0; i < resultado.karts.size(); ++i) {
        j << (i ? "," : "") << kartEmJson(resultado.karts[i], static_cast<int>(i));
    }
    j << "]}";
    return j.str();
}

bool gerarRelatorioHtml(const ResultadoCorrida& resultado, const std::string& caminhoModelo,
                        const std::string& caminhoSaida, std::string& erro) {
    std::ifstream entrada(caminhoModelo, std::ios::binary);
    if (!entrada) {
        erro = "modelo nao encontrado: " + caminhoModelo + " (rode o programa na pasta do projeto)";
        return false;
    }
    std::ostringstream conteudo;
    conteudo << entrada.rdbuf();
    std::string html = conteudo.str();

    const std::size_t posicao = html.find(MARCADOR);
    if (posicao == std::string::npos) {
        erro = "o modelo nao tem o marcador " + std::string(MARCADOR);
        return false;
    }
    html.replace(posicao, std::string(MARCADOR).size(), resultadoEmJson(resultado));

    std::ofstream saida(caminhoSaida, std::ios::binary);
    if (!saida) {
        erro = "nao foi possivel criar: " + caminhoSaida;
        return false;
    }
    saida << html;
    saida.close();
    if (!saida) {
        erro = "falha ao gravar: " + caminhoSaida;
        return false;
    }
    return true;
}

void gerarRelatorioEAvisar(const ResultadoCorrida& resultado, std::ostream& saida) {
    const std::string modelo = "relatorio/modelo_relatorio.html";
    const std::string destino = "relatorio_corrida.html";
    std::string erro;
    if (gerarRelatorioHtml(resultado, modelo, destino, erro)) {
        saida << "\nRelatorio HTML gerado: " << destino << " (abra com duplo clique no navegador)\n";
    } else {
        saida << "\nNao foi possivel gerar o relatorio HTML: " << erro << "\n";
    }
}
