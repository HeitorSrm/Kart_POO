# Compila tudo que estiver em src/ (inclusive subpastas) e gera ./programa.
#   make        compila (so recompila o que mudou)
#   make run    compila e executa
#   make clean  apaga o que foi gerado

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -I src
ALVO     := programa

# todos os .cpp de src/  ->  um .o correspondente em build/
FONTES  := $(shell find src -name '*.cpp')
OBJETOS := $(FONTES:src/%.cpp=build/%.o)

$(ALVO): $(OBJETOS)
	$(CXX) $(CXXFLAGS) -o $@ $^

# -MMD grava, em build/, quais .hpp cada .cpp usa: mexeu num .hpp, recompila quem depende dele
build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

-include $(OBJETOS:.o=.d)

run: $(ALVO)
	./$(ALVO)

clean:
	rm -rf build $(ALVO)

.PHONY: run clean
