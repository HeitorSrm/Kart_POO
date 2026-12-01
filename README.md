# Cometa: simulador de corrida e pit stop (Projeto Cometa Livre, ECOP13A)

O Kart dos laboratórios anteriores virou um **simulador de corrida em C++17**. No terminal, o usuário configura a corrida num menu, vários karts "fantasmas" correm na mesma linha do tempo, o **pit é disparado automaticamente pelos sensores do `Kart`** e cada kart tem uma **equipe de pit sorteada em cartas** (Comum, Raro, Épico, Lendário). A corrida é mostrada aos poucos, com cores, e termina com a classificação e as equipes finais. O mesmo resultado também vira um **relatório HTML** (`relatorio_corrida.html`) com a corrida animada.

## Capturas

**Replay no terminal** (semente 15): cada kart com a sua cor, pit em vermelho, cartas coloridas pela raridade, classificação e equipes no fim.

![Replay da corrida no terminal](docs/img/terminal-corrida.png)

**Relatório HTML** da mesma corrida: pista animada, classificação ao vivo, equipes de pit com as cartas, sorteios e gráfico contra o vencedor.

![Relatório HTML da corrida](docs/img/relatorio-html.png)

## 1. Direção do projeto e o que melhorou

**Pergunta do guia: "o que eu melhorei no meu Cometa? Por que minha solução é melhor que a anterior?"**

| Antes (LAB11, tag `lab11-final`) | Agora | Por que é melhor |
|---|---|---|
| Limites escritos dentro do `Kart` (120 km/h, 10 L de tanque, 5 L iniciais) | `PerfilKart` (potência, tanque, velocidade máxima) e faixas válidas em `regulamento.hpp` | O kart deixa de ter números mágicos; cada kart tem o seu perfil e a validação fica num só lugar |
| `Kart` imprimia no terminal (ex.: "Volta ... inválida!") e os destrutores dos sensores também | `Kart` e `Sensor` não imprimem nada; quem mostra é o `PainelTerminal` | Regra separada da apresentação |
| `main.cpp` de 325 linhas, uma demonstração de cada LAB | `main.cpp` de 55 linhas (`--demo` e chamada do menu) | A `main` deixou de ser um depósito de testes |
| 21 arquivos misturados na raiz, compilados à mão | `src/` em pastas por responsabilidade e `Makefile` | Fácil de achar, explicar e compilar |
| Módulos de outros assuntos (bateria, energia, power bank, solar, recarga, catálogo de sensores, telemetria por CSV) | Removidos | O que sobra serve ao simulador |

**Organização (pastas de `src/`):**

| Pasta / arquivo | Responsabilidade |
|---|---|
| `nucleo/kart.*`, `nucleo/sensor.*` | O kart e seus sensores (pressão, temperatura, luminosidade). O pit usa `pressaoSegura()` e `temperaturaSegura()` |
| `nucleo/regulamento.hpp` | Faixas que o programa aceita para cada parâmetro |
| `nucleo/modelo.hpp` | Fórmulas e constantes do jogo (velocidade, consumo, desgaste, pit lane) num só lugar |
| `nucleo/sorteio.hpp`, `nucleo/equipe.*` | `SorteioPonderado<T>` e a equipe de pit com cartas |
| `nucleo/simulacao.*` | Corre cada kart e **gera eventos** com tempo absoluto; valida a configuração e estima a corrida |
| `entrada/entrada.hpp` | `parse_numero<T>`, `is_between<T>`, `ler_valor<T>`, `ler_texto` |
| `apresentacao/menu.*` | Menu principal e configuração |
| `apresentacao/narrador.*`, `apresentacao/cores.hpp` | `PainelTerminal`: replay progressivo, classificação e equipes (só lê o resultado) |
| `apresentacao/relatorio_html.*`, `relatorio/modelo_relatorio.html` | Grava o resultado em JSON dentro do modelo HTML e gera o relatório (só lê o resultado) |
| `util/formato.hpp` | Formatadores de texto (`numero`, `minutosSegundos`, `preencher`) |
| `main.cpp` | `--demo` ou o menu |

**Ideias criativas:**
- **Pit automático por sensores**: o pit dispara no fim da volta quando o combustível não cobre a próxima volta mais uma reserva de 0,15 L, quando a pressão do pneu cai abaixo de 70 kPa ou quando o motor passa de 105 °C.
- **Equipe em cartas**: 3 funções (Abastecedor, Trocador de pneus, Macaqueiro) e raridades com chance de 60/27/10/3 % que tiram 0/2/5/8 s do serviço. A cada 2 voltas sai uma carta, que só substitui o ocupante se for mais rara. O serviço custa `0,7 × (função mais lenta) + 0,3 × (média das três)`, e o abastecimento é proporcional aos litros.
- **Karts fantasmas**: karts com perfis diferentes correm sem interagir e o replay os mostra juntos. Há um ponto ótimo de potência: mais potência acelera, mas o consumo cresce com o quadrado dela e força mais pits.
- **Replay progressivo**: a simulação gera os eventos primeiro e o terminal os reproduz acelerado, com cores.
- **Relatório HTML**: arquivo único que abre com duplo clique, com pista animada, classificação ao vivo, equipes de pit, sorteios, gráfico contra o vencedor e pódio.
- **Semente**: Enter sorteia uma semente nova a cada corrida; digitar um número reproduz exatamente a corrida.

## 2. Onde usei templates e STL, e por quê

**Templates (abstração aplicada a mais de um tipo)**

| Template | Tipos com que é usado | Por que |
|---|---|---|
| `parse_numero<T>` | `int`, `double` | Uma só rotina recusa `12abc`, `NaN` e vazio (e `12.5` para `int`), sem copiar código por tipo. `if constexpr` só checa "finito" para ponto flutuante |
| `ler_valor<T>` e `is_between<T>` | `int`, `double` | Todo o menu usa a mesma pergunta validada, e `T` é deduzido dos argumentos. `is_between` só exige `<=`, então serviria também para `std::string` |
| `SorteioPonderado<T>` (classe) | `Raridade`, `Funcao`, `std::string` | O mesmo sorteio com pesos serve para a raridade, para a vaga da carta e para o nome do membro |

**STL (contêiner + algoritmo resolvendo uma necessidade real)**

| Necessidade | Contêiner e algoritmo |
|---|---|
| Juntar os eventos de vários karts numa só linha do tempo | `vector<Evento>` + `std::stable_sort` por tempo (mantém a ordem entre eventos do mesmo instante) |
| Classificar os karts | `vector<int>` + `std::iota` + `std::stable_sort` |
| Gargalo do pit e média das funções | `map<Funcao, double>` + `std::max_element` + `std::accumulate` |
| Equipe com uma vaga por função | `map<Funcao, MembroEquipe>` |
| Melhor volta da corrida e pits por motivo | `std::min_element`, `std::count_if` |
| Achar a carta sorteada durante o replay | `std::find_if` |
| Sorteios reproduzíveis por semente | `std::mt19937` + `std::discrete_distribution` |
| Semente fixa ou sorteada | `std::optional<int>` + `std::random_device` |

**Erros tratados:** entrada inválida no menu (a pergunta é repetida e, no fim da entrada, usa o padrão em vez de ficar em laço), configuração impossível (`validar` recusa a corrida e `simularCorrida` lança `invalid_argument`), `Kart` com valores não positivos (`invalid_argument`).

## 3. Como compilar, rodar e verificar

```bash
make                  # compila (0 avisos com -Wall -Wextra)
make run              # compila e executa o menu
./programa            # menu interativo (Enter = valor padrão)
./programa --demo     # mostra parse_numero<T> aceitando e recusando
make clean            # apaga build/ e o programa
```

Sem `make`: `g++ -std=c++17 -Wall -Wextra -I src -o programa $(find src -name '*.cpp')`.

**Caso normal (com semente fixa):**
1. `./programa`, escolha `2` (Configurar corrida), Enter em km e voltas, digite `15` na semente e `0` no replay (tudo de uma vez), depois `1` (Iniciar corrida).
2. Resultado esperado com `g++`/libstdc++: **Cometa 11:14.9 (3 pits), Trovão 11:28.8 (5 pits), Brisa 12:17.8 (2 pits)**.
3. Com Enter na semente, cada corrida usa uma semente nova (mostrada no cabeçalho). Digitá-la depois reproduz a mesma corrida.

**Casos de erro e de borda:**
- Menu `3` (Configurar karts): deixe o kart 3 (Trovão, 40 cv) com tanque de `1` L e inicie a corrida. Ela é recusada: "tanque de 1.0 L nao comporta nem uma volta (precisa de 2.52 L com 40 cv)".
- Em qualquer pergunta, `abc` ou um valor fora da faixa (ex.: `5` cv) são recusados e a pergunta se repete.
- Semente `abc`, `0` ou `1000000`: recusadas ("entrada invalida" ou "fora do regulamento").
- `./programa --demo`: `"12"` aceito; `"12abc"` e `"12.5"` (como `int`) recusados; `"12.5"` aceito e `"NaN"` e `""` recusados (como `double`).

**Menu:** `1` inicia a corrida, `2` configura a corrida (km por volta, voltas, semente, velocidade do replay), `3` configura os karts (quantidade de 1 a 4 e, por kart, nome, piloto, cor, potência, tanque e velocidade máxima), `4` mostra a estimativa de voltas por pit, pits e tempo, `0` sai.

**Relatório HTML:** ao fim de cada corrida o menu grava `relatorio_corrida.html` na pasta atual (rode o programa na pasta do projeto, onde está `relatorio/modelo_relatorio.html`). Abra o arquivo com duplo clique: não precisa de servidor nem de internet. Tem controle de velocidade e o botão "Ir ao pódio". Se o modelo não for encontrado, o programa avisa e continua.

**Como conferi:** compila sem avisos; a estimativa do menu `4` fica próxima do tempo simulado (Cometa: 11:14.8 estimado contra 11:14.9 simulado); a mesma semente produz saída idêntica; o replay padrão leva cerca de 6 s.

## 4. Fontes externas e uso de IA

- **Material da disciplina**: o guia do projeto (LAB12 a LAB14), o código de template da Aula 14 (`clamp_value<T>` e `is_between<T>`) e os laboratórios anteriores (LAB07 a LAB11), que são a base do `Kart` e dos `Sensor`.
- **IA**: usei o **Claude (Anthropic)** como assistente. Discutimos a ideia do projeto e a arquitetura, e o código foi escrito com a ajuda dele em etapas pequenas (cada uma num pull request), que eu li, testei e validei antes de aceitar. O modelo de potência e consumo foi calibrado num protótipo.
- **Referências**: cppreference.com (`std::discrete_distribution`, `std::stable_sort`, `std::max_element`, `std::accumulate`, `if constexpr`, `std::optional`).
- Os nomes das cartas, as cores e as constantes do modelo são inventados para o jogo e não vêm de fonte externa.

## Fluxo de trabalho no Git

Uma branch por mudança (`chore/...`, `refactor/...`, `feat/...`), sempre integrada na `develop` por pull request, e da `develop` para a `main` quando fechar uma etapa. A tag `lab11-final` guarda o projeto como estava antes desta evolução.
