#include <cstdlib>
#include <iostream>
#include <string>

#include "apresentacao/menu.hpp"
#include "entrada/entrada.hpp"

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace {
    // Cores so quando a saida e um terminal (e o usuario nao pediu NO_COLOR).
    bool terminalComCor() {
        if (std::getenv("NO_COLOR") != nullptr) return false;
#if defined(__unix__) || defined(__APPLE__)
        return isatty(STDOUT_FILENO) != 0;
#else
        return false;
#endif
    }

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
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--demo") {
        demonstrarParseNumero();
        return 0;
    }
    executarMenu(terminalComCor());
    return 0;
}
