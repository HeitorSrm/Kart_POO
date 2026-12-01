#include "demonstracao.hpp"

#include "entrada.hpp"
#include "narrador.hpp"
#include "relatorio_html.hpp"
#include "simulacao.hpp"

#include <iostream>
#include <sstream>
#include <string>

namespace {
    // T e dado explicitamente: ele nao aparece nos argumentos que o compilador consegue deduzir.
    template <typename T>
    void testarParse(const std::string& texto) {
        T valor{};
        std::cout << "  \"" << texto << "\" -> ";
        if (parse_numero<T>(texto, valor)) {
            std::cout << "aceito (" << valor << ")\n";
        } else {
            std::cout << "recusado\n";
        }
    }

    void titulo(const std::string& texto) {
        std::cout << "\n######## " << texto << " ########\n";
    }
}

void executarDemonstracao(bool cores) {
    titulo("1. Template parse_numero<T> com int e double");
    std::cout << "T = int:\n";
    testarParse<int>("12");
    testarParse<int>("12abc");
    testarParse<int>("12.5");
    std::cout << "T = double:\n";
    testarParse<double>("12.5");
    testarParse<double>("NaN");
    testarParse<double>("");

    titulo("2. Corrida normal (3 karts fantasmas, configuracao padrao)");
    PainelTerminal painel(std::cout, cores);
    const ConfigCorrida config = configuracaoPadrao();
    painel.configuracao(config);
    painel.estimativas(config);
    const ResultadoCorrida resultado = simularCorrida(config);
    painel.reproduzir(resultado, 3);
    painel.classificacao(resultado);
    painel.equipes(resultado);
    gerarRelatorioEAvisar(resultado);

    titulo("3. Caso de borda: tanque pequeno demais para uma volta");
    ConfigCorrida invalida = configuracaoPadrao();
    invalida.karts[2].perfil.tanqueLitros = 2.0;
    for (const std::string& erro : validar(invalida)) std::cout << "  recusado: " << erro << "\n";
    try {
        simularCorrida(invalida);
    } catch (const std::invalid_argument& e) {
        std::cout << "  simularCorrida lancou invalid_argument: " << e.what() << "\n";
    }

    titulo("4. Caso de borda: entradas invalidas no menu (ler_valor<T>)");
    std::istringstream digitado("abc\n12abc\n99\n-4\n20\n");
    std::cout << "Digitado: abc, 12abc, 99, -4, 20\n";
    const int voltas = ler_valor("Numero de voltas", 2, 60, 12, digitado, std::cout);
    std::cout << "\n  aceito: " << voltas << " voltas\n";
}
