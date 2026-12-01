#ifndef SIMULACAO_HPP
#define SIMULACAO_HPP

#include "equipe.hpp"
#include "regulamento.hpp"

#include <map>
#include <string>
#include <vector>

// ---------- configuracao ----------
struct ConfigKart {
    std::string nome;
    std::string piloto;
    int cor;              // indice em coresDisponiveis()
    PerfilKart perfil;
};

struct ConfigCorrida {
    double kmPorVolta;
    int voltas;
    int semente;
    std::vector<ConfigKart> karts;
};

ConfigKart kartPadrao(int indice);   // 4 karts de exemplo, indices 0..3
ConfigCorrida configuracaoPadrao();

// Lista de problemas da configuracao (vazia = valida). Ex.: tanque pequeno
// demais para completar UMA volta com a potencia escolhida.
std::vector<std::string> validar(const ConfigCorrida& config);

// ---------- eventos da corrida ----------
// A simulacao so GERA eventos com tempo absoluto; quem mostra (terminal ou
// HTML) decide como e em que ritmo. Por isso o replay e "rapido" e a corrida
// de 10 min simulados pode passar em segundos.
enum class TipoEvento { Largada, Volta, Sorteio, PitEntrada, PitSaida, Chegada };

struct Evento {
    double tempo;         // segundos simulados desde a largada
    int kart;             // indice em ConfigCorrida::karts
    TipoEvento tipo;
    std::string texto;
};

// ---------- registros por kart ----------
struct VoltaRegistro {
    int numero;
    double inicio, fim, duracao;
    double litros, pressao, temperatura;   // leituras dos sensores no fim da volta
};

struct PitRegistro {
    int volta;
    double inicio, fim, entrada, servico, saida, total;
    double litros, litrosApos;
    std::string motivo;                    // "combustivel", "pressao" ou "temperatura"
    Funcao gargalo;
    std::map<Funcao, double> tempos;
};

struct SorteioRegistro {
    int volta;
    double tempo;
    MembroEquipe carta;
    MembroEquipe anterior;                 // quem ocupava a vaga
    bool trocou;
};

struct ResultadoKart {
    ConfigKart config;
    double velocidadeMedia, consumoPorVolta;
    std::vector<MembroEquipe> equipeInicial;
    std::vector<MembroEquipe> equipeFinal;
    std::vector<VoltaRegistro> voltas;
    std::vector<PitRegistro> pits;
    std::vector<SorteioRegistro> sorteios;
    double tempoTotal;
    double melhorVolta;
};

struct ResultadoCorrida {
    ConfigCorrida config;
    std::vector<ResultadoKart> karts;
    std::vector<Evento> eventos;           // ordenados por tempo
    std::vector<int> classificacao;        // indices dos karts, do 1o ao ultimo
};

// Simula todos os karts de forma independente (fantasmas: sem interacao).
// Cada kart usa a semente (semente*100 + indice), entao o resultado e
// reproduzivel. Lanca std::invalid_argument se a configuracao for invalida.
ResultadoCorrida simularCorrida(const ConfigCorrida& config);

// ---------- estimativa (item do menu) ----------
struct Estimativa {
    double velocidadeMedia, tempoDeVolta, consumoPorVolta;
    int voltasPorStint;                    // limite do que acaba primeiro: tanque, pneu ou motor
    std::string limitante;
    int pitsEstimados;
    double tempoEstimado;                  // com equipe Comum e sem sorteios
};

Estimativa estimar(const ConfigCorrida& config, int indiceKart);

#endif
