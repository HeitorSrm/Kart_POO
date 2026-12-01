# Cometa: simulador de corrida e pit stop (Projeto Cometa Livre, ECOP13A)

O Kart dos laboratórios anteriores virou um **simulador de corrida em C++17**: o usuário configura a corrida num menu de terminal, vários karts "fantasmas" correm lado a lado, o **pit é disparado automaticamente pelos sensores do `Kart`** e cada kart tem uma **equipe de pit sorteada em cartas** (Comum, Raro, Épico, Lendário). No fim, o programa mostra a classificação no terminal e grava um **relatório HTML** com o pódio.

## 1. Direção do projeto e o que melhorou

**Pergunta do guia: "o que eu melhorei no meu Cometa? Por que minha solução é melhor que a anterior?"**

| Antes (LAB11) | Agora | Por que é melhor |
|---|---|---|
| Limites escritos dentro do `Kart` (120 km/h, 10 L, 5 L iniciais) | `PerfilKart` (potência, tanque, velocidade máxima) + faixas válidas em `regulamento.hpp` | O kart deixa de ter números mágicos; cada kart tem o seu perfil e a validação fica num só lugar |
| `registrarVolta` imprimia no terminal | `Kart` não imprime nada; quem mostra é o `PainelTerminal` | Regra do kart separada da apresentação: o mesmo resultado alimenta o terminal e o HTML |
| Cada LAB era uma demonstração solta na `main` (~325 linhas) | Módulos com uma responsabilidade cada e `main` de menu | Código fácil de explicar, testar e estender |
| Módulos de outros assuntos (solar, power bank, bateria, eBoost, catálogo, recarga, telemetria por CSV) | Removidos (cerca de 860 linhas a menos) | O que sobra serve ao simulador; os sensores passaram a ser atualizados pela própria corrida |
| `numero_finito` só para `double` e só no arquivo de telemetria | `parse_numero<T>` genérico, usado por `ler_valor<T>` | Uma função valida qualquer entrada numérica do menu, para `int` e `double` |

**Organização (arquivos):**

| Arquivo | Responsabilidade |
|---|---|
| `kart.*`, `sensor.*` | O kart e seus sensores (pressão, temperatura, luminosidade). O pit usa `pressaoSegura()` e `temperaturaSegura()` |
| `regulamento.hpp` | `PerfilKart` e as faixas válidas de cada parâmetro |
| `modelo.hpp` | Fórmulas e constantes (velocidade, consumo, desgaste, pit lane) num só lugar |
| `entrada.hpp` | `parse_numero<T>`, `is_between<T>`, `ler_valor<T>`, `ler_texto` |
| `sorteio.hpp`, `equipe.*` | `SorteioPonderado<T>` e a equipe de pit com cartas |
| `simulacao.*` | Corre cada kart e **gera eventos** com tempo absoluto; valida a configuração e estima a corrida |
| `narrador.*` | `PainelTerminal`: replay progressivo, classificação, equipes (só lê o resultado) |
| `relatorio_html.*`, `relatorio/modelo_relatorio.html` | Gera o relatório HTML a partir do mesmo resultado |
| `demonstracao.*`, `main.cpp` | Roteiro `--demo` e menu |

**Ideias criativas:**
- **Pit automático por sensores**: o pit dispara quando falta combustível, quando a pressão do pneu sai da faixa ou quando o motor passa do limite.
- **Equipe em cartas**: 3 funções (Abastecedor, Trocador de pneus, Macaqueiro), raridades com chance 60/27/10/3 % que tiram 0/2/5/8 s. A cada 2 voltas sai uma carta nova, que só substitui o ocupante se for mais rara. O serviço custa `0,7 × (função mais lenta) + 0,3 × (média das três)`, e o abastecimento é proporcional aos litros.
- **Karts fantasmas**: vários karts com perfis diferentes correm sem interagir, e o replay mostra todos na mesma linha do tempo. Há um ponto ótimo de potência: mais potência acelera, mas consome com o quadrado e força mais pits.
- **Replay progressivo**: a simulação gera os eventos primeiro; o terminal os reproduz acelerado. O mesmo resultado vira o relatório HTML.

## 2. Onde usei templates e STL, e por quê

**Templates (abstração aplicada a mais de um tipo)**

| Template | Tipos com que é usado | Por que |
|---|---|---|
| `parse_numero<T>` | `int`, `double` | Uma só rotina recusa `12abc`, `NaN`, vazio (e `12.5` para `int`), sem copiar código por tipo. `if constexpr` só checa "finito" para ponto flutuante |
| `ler_valor<T>` e `is_between<T>` | `int`, `double` (e `std::string` no `is_between`) | Todo o menu usa a mesma pergunta validada. `T` é deduzido dos argumentos |
| `SorteioPonderado<T>` (classe) | `Raridade`, `Funcao`, `std::string` | O mesmo sorteio com pesos serve para a raridade, para a vaga da carta e para o nome do membro |

**STL (contêiner + algoritmo resolvendo uma necessidade real)**

| Necessidade | Contêiner e algoritmo |
|---|---|
| Juntar os eventos de vários karts numa só linha do tempo | `vector<Evento>` + `std::stable_sort` por tempo (mantém a ordem entre eventos do mesmo instante) |
| Classificar os karts | `vector<int>` + `std::iota` + `std::stable_sort` |
| Achar o gargalo do pit e a média das funções | `map<Funcao, double>` + `std::max_element` + `std::accumulate` |
| Equipe com uma vaga por função | `map<Funcao, MembroEquipe>` |
| Melhor volta da corrida; pits por motivo | `std::min_element`, `std::count_if` |
| Achar a carta sorteada no replay | `std::find_if` |
| Sorteios reproduzíveis por semente | `std::mt19937` + `std::discrete_distribution` |

**Erros tratados:** entrada inválida no menu (reperguntado, sem laço infinito no fim da entrada), configuração impossível (`validar` recusa e `simularCorrida` lança `invalid_argument`), modelo do HTML ausente (avisa e segue).

## 3. Como compilar, rodar e verificar

```bash
g++ -std=c++17 -Wall -Wextra -o programa *.cpp    # compila sem nenhum aviso
./programa --demo                                 # roteiro completo, sem digitar nada
./programa                                        # menu interativo
```

Rode **na pasta do projeto**: o relatório HTML usa `relatorio/modelo_relatorio.html`.

**O que o `--demo` mostra, em ordem:**
1. `parse_numero<T>` com `int` e `double`: `"12"` aceito, `"12abc"` e `"12.5"` (como `int`) recusados, `"NaN"` e `""` (como `double`) recusados.
2. Corrida normal com 3 karts (Cometa 30 cv, Brisa 20 cv, Trovão 40 cv, semente 15): estimativa, replay com pits, cartas e chegadas, classificação, equipes finais e a geração do `relatorio_corrida.html`. Com `g++`/libstdc++ o resultado é fixo: **Cometa 11:14.9 (3 pits), Trovão 11:28.8 (5 pits), Brisa 12:17.8 (2 pits)**.
3. **Caso de borda**: tanque de 2 L com 40 cv. A configuração é recusada (`precisa de 2.52 L`) e `simularCorrida` lança `invalid_argument`.
4. **Caso de borda**: entradas `abc`, `12abc`, `99`, `-4` no campo de voltas são recusadas uma a uma até chegar `20`.

**Menu:** 1 inicia a corrida (e grava `relatorio_corrida.html`), 2 configura (km por volta, voltas, semente, velocidade do replay, número de karts e, por kart, nome, piloto, cor, potência, tanque e velocidade máxima; Enter mantém o valor atual), 3 mostra a estimativa de voltas por pit, pits e tempo, 0 sai.

**Relatório HTML:** abra `relatorio_corrida.html` com duplo clique. Não precisa de servidor, internet ou instalação. Tem replay com controle de velocidade, pista, classificação ao vivo, sorteios, gráfico contra o vencedor e o pódio com o kart na cor escolhida e as 3 cartas da equipe. O botão "Ir ao pódio" pula para o final.

**Como conferi:** compila com `-Wall -Wextra -Wpedantic` sem avisos; roda com `-fsanitize=address,undefined` sem erros; a estimativa do menu 3 fica próxima do tempo simulado (Cometa: 11:14.8 estimado contra 11:14.9 simulado).

## 4. Fontes externas e uso de IA

- **Material da disciplina**: o guia do projeto (LABS 12 a 14), o código de template da Aula 14 e os laboratórios anteriores (LAB07 a LAB11), que são a base do `Kart` e dos `Sensor`.
- **IA**: usei o **Claude (Anthropic)** para discutir a ideia do projeto, calibrar o modelo de potência e consumo num protótipo em Python, escrever o código C++ a partir dessa arquitetura, revisar e montar o relatório HTML. Conferi o resultado compilando, rodando o `--demo` e os casos de borda.
- **Referências**: cppreference.com (`std::discrete_distribution`, `std::stable_sort`, `std::max_element`, `std::accumulate`, `if constexpr`).
- Os nomes das cartas, as cores e as constantes do modelo são inventados para o jogo e não vêm de nenhuma fonte externa.

## Fluxo de trabalho no Git

Uma branch por mudança (`chore/...`, `refactor/...`, `feat/...`), sempre integrada na `develop` por pull request, e da `develop` para a `main` quando fechar uma etapa. A tag `lab11-final` guarda o projeto como estava antes desta evolução.
