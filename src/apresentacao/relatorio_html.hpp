#ifndef RELATORIO_HTML_HPP
#define RELATORIO_HTML_HPP

#include "nucleo/simulacao.hpp"

#include <iostream>
#include <string>

// Dados da corrida em JSON (o bloco `const D = {...}` do relatorio).
std::string resultadoEmJson(const ResultadoCorrida& resultado);

// Le o modelo de HTML/CSS/JS, troca o marcador /*__DADOS__*/ pelo JSON e grava
// o arquivo final. O HTML nao precisa de servidor, internet nem bibliotecas:
// abre com duplo clique. Em caso de falha devolve false e explica em `erro`.
bool gerarRelatorioHtml(const ResultadoCorrida& resultado, const std::string& caminhoModelo,
                        const std::string& caminhoSaida, std::string& erro);

// Gera o relatorio nos caminhos padrao e conta o resultado em `saida`
// (um relatorio que falha nao derruba o programa: so avisa).
void gerarRelatorioEAvisar(const ResultadoCorrida& resultado, std::ostream& saida = std::cout);

#endif
