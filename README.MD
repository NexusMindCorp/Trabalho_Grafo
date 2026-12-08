# Árvore geradora com máximo de folhas

Trabalho 2 da disciplina DCC059 — Teoria dos Grafos, da Universidade Federal de Juiz de Fora. O programa recebe um grafo simples, conexo, não direcionado e sem pesos e constrói uma árvore geradora com o maior número de folhas que a heurística consegue encontrar. Uma folha é um vértice de grau 1 na árvore.

O projeto implementa três heurísticas em C++17. Todas expandem a árvore parcial ligando um vértice aos seus vizinhos que ainda estão fora dela.

- **Guloso:** escolhe a expansão com o maior número de vizinhos novos.
- **Guloso randomizado:** sorteia a expansão em uma lista restrita de candidatos, cujo tamanho depende de `alfa`, e guarda a melhor árvore das iterações.
- **Guloso randomizado reativo:** sorteia o valor de `alfa` e atualiza suas probabilidades ao fim de cada bloco de acordo com os resultados obtidos.

Um verificador independente confere se a solução é uma árvore geradora do grafo de entrada e recalcula o número de folhas antes que a solução seja impressa ou registrada em CSV.

## Compilar e executar

Na raiz do projeto, use Linux ou WSL com GNU Make e `g++` com suporte a C++17. O programa lê as listas de arestas originais do Mendeley (`.txt`) e arquivos METIS sem pesos (`.graph`).

```bash
make
make test

./build/maximo_folhas --guloso tests/instancias/desempate.graph
./build/maximo_folhas --randomizado 0.15 30 42 tests/instancias/desempate.graph
./build/maximo_folhas --reativo 0.05,0.10,0.15,0.30,0.50 300 30 42 tests/instancias/desempate.graph
```

Nos dois últimos exemplos, `42` é a semente. O randomizado recebe `alfa` e o número de iterações. O reativo recebe a lista de alfas, o número de iterações e o tamanho do bloco. Se a semente for omitida, o programa gera uma a partir da data e hora e informa o valor usado. Veja também as [instruções completas de execução](INSTRUCOES.txt).

## Relatório e experimentos

O [relatório final em PDF](relatorio/relatorio.pdf) descreve os algoritmos, o verificador e os resultados em 30 instâncias da literatura. A comparação usa a coluna *Max* da Tabela S1 de Hosseinmardi et al. como referência publicada. O reativo superou essa referência em 14 instâncias na comparação pela melhor solução das dez execuções e empatou nas outras 16.

- [Fontes LaTeX e bibliografia](relatorio/)
- [Registro das 1.500 execuções](experimentos/resultados/execucoes_finais.csv)
- [Resultados consolidados por instância e configuração](experimentos/resultados/consolidado_final.csv)
- [Instâncias originais e convertidas para METIS](experimentos/instancias/)

Para repetir o protocolo experimental e consolidar os dados sem sobrescrever os CSVs da entrega, execute os comandos abaixo após a compilação. Use um caminho novo para o CSV bruto a cada repetição.

```bash
make experimento CSV_EXPERIMENTO=build/reproducao.csv
make consolidar-experimento CSV_EXPERIMENTO=build/reproducao.csv CSV_CONSOLIDADO=build/reproducao_consolidada.csv
```

## Equipe

- Caio César Ferreira Louback — matrícula 202335032
- Gabriel Lineker Francisco — matrícula 202476025
- Gianlucca Ávila Pache de Paiva — matrícula 202476026
