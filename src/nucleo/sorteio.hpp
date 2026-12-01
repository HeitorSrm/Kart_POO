#ifndef SORTEIO_HPP
#define SORTEIO_HPP

#include <cstddef>
#include <random>
#include <stdexcept>
#include <vector>

// Sorteio com pesos para QUALQUER tipo T copiavel.
// No projeto e usado com tres tipos diferentes:
//   SorteioPonderado<Raridade>    (60/27/10/3 %)
//   SorteioPonderado<Funcao>      (qual vaga da equipe recebe a carta)
//   SorteioPonderado<std::string> (nome do membro sorteado)
// O gerador e passado de fora: quem manda na semente e a simulacao.
template <typename T>
class SorteioPonderado {
public:
    void adicionar(const T& item, double peso) {
        if (!(peso > 0.0)) {
            throw std::invalid_argument("SorteioPonderado: peso deve ser positivo");
        }
        itens_.push_back(item);
        pesos_.push_back(peso);
    }

    const T& sortear(std::mt19937& gerador) const {
        if (itens_.empty()) {
            throw std::logic_error("SorteioPonderado: nada para sortear");
        }
        std::discrete_distribution<std::size_t> distribuicao(pesos_.begin(), pesos_.end());
        return itens_[distribuicao(gerador)];
    }

    std::size_t tamanho() const { return itens_.size(); }

private:
    std::vector<T> itens_;
    std::vector<double> pesos_;
};

#endif
