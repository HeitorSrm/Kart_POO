#ifndef EQUIPE_HPP
#define EQUIPE_HPP

#include <array>
#include <map>
#include <random>
#include <string>

// A equipe de pit tem tres vagas. Cada vaga e ocupada por um membro "carta"
// com uma raridade; quanto mais rara, mais segundos ele tira do servico.
enum class Funcao { Abastecedor, Trocador, Macaqueiro };
enum class Raridade { Comum, Raro, Epico, Lendario };

const std::array<Funcao, 3>& todasFuncoes();
std::string nomeDaFuncao(Funcao funcao);       // "Trocador de pneus"
std::string chaveDaFuncao(Funcao funcao);      // "trocador" (usada no relatorio)
std::string nomeDaRaridade(Raridade raridade);
int reducaoSegundos(Raridade raridade);        // 0, 2, 5, 8
int chancaPercentual(Raridade raridade);       // 60, 27, 10, 3

struct MembroEquipe {
    std::string nome;
    Funcao funcao;
    Raridade raridade;
};

// Resultado de UM pit stop: tempo de cada funcao, tempo do servico e o gargalo.
struct TemposDePit {
    std::map<Funcao, double> porFuncao;
    double servicoSegundos;
    Funcao gargalo;
};

class Equipe {
public:
    // Comeca com tres membros Comuns, um por vaga.
    explicit Equipe(const std::array<std::string, 3>& nomesIniciais);

    const MembroEquipe& membro(Funcao funcao) const;

    // Troca o ocupante da vaga so se o candidato for mais raro. true = trocou.
    bool substituirSeMelhor(const MembroEquipe& candidato);

    // As tres funcoes trabalham em paralelo; o servico custa
    //   0.7 * (funcao mais lenta) + 0.3 * (media das tres).
    // O abastecedor leva um tempo fixo + tempo proporcional aos litros.
    TemposDePit calcularServico(double litros) const;

private:
    std::map<Funcao, MembroEquipe> membros_;
};

// Sorteia uma carta: raridade (60/27/10/3), vaga e nome.
MembroEquipe sortearMembro(std::mt19937& gerador);

#endif
