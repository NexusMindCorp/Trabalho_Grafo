#include "leitor_metis.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>

using namespace std;

namespace {
bool lerLinhaDoGrafo(istream& arquivo, string& linha) {
    while (getline(arquivo, linha)) {
        const size_t inicio = linha.find_first_not_of(" \t\r");
        if (inicio == string::npos || linha[inicio] != '%') {
            return true;
        }
    }
    return false;
}

size_t lerNumero(const string& texto) {
    if (texto.empty() || texto.find_first_not_of("0123456789") != string::npos) {
        throw runtime_error("Numero invalido na instancia: " + texto);
    }

    istringstream entrada(texto);
    size_t numero = 0;
    if (!(entrada >> numero)) {
        throw runtime_error("Numero invalido na instancia: " + texto);
    }
    return numero;
}

void conferirConectividade(const Grafo& grafo) {
    vector<bool> visitados(grafo.quantidadeDeVertices(), false);
    vector<size_t> verticesAlcancados{0};
    visitados[0] = true;
    for (size_t posicao = 0; posicao < verticesAlcancados.size(); ++posicao) {
        for (size_t vizinho : grafo.vizinhosDoVertice(verticesAlcancados[posicao])) {
            if (!visitados[vizinho]) {
                visitados[vizinho] = true;
                verticesAlcancados.push_back(vizinho);
            }
        }
    }
    if (verticesAlcancados.size() != grafo.quantidadeDeVertices()) {
        throw runtime_error("Grafo desconexo: existem vertices fora do componente do vertice 1");
    }
}

Grafo lerMetis(istream& arquivo, const string& caminho, const string& primeiraLinha) {
    string linha;
    istringstream cabecalho(primeiraLinha);
    string vertices, arestas, formato, campoExtra;
    if (!(cabecalho >> vertices >> arestas)) {
        throw runtime_error("Cabecalho METIS incompleto");
    }
    if ((cabecalho >> formato) && (lerNumero(formato) != 0 || (cabecalho >> campoExtra))) {
        throw runtime_error("Apenas o formato METIS sem pesos e aceito");
    }

    const size_t quantidadeDeVertices = lerNumero(vertices);
    const size_t quantidadeDeArestas = lerNumero(arestas);
    if (quantidadeDeVertices == 0) {
        throw runtime_error("O grafo deve ter pelo menos um vertice");
    }

    vector<unordered_set<size_t>> vizinhosDeclarados;
    vector<Aresta> arestasLidas;
    for (size_t indice = 0; indice < quantidadeDeVertices; ++indice) {
        if (!lerLinhaDoGrafo(arquivo, linha)) {
            throw runtime_error("Lista de adjacencia ausente para o vertice " + to_string(indice + 1));
        }
        vizinhosDeclarados.emplace_back();
        auto& vizinhosDoVertice = vizinhosDeclarados.back();
        istringstream vizinhos(linha);
        string identificador;
        while (vizinhos >> identificador) {
            const size_t vizinho = lerNumero(identificador);
            if (vizinho == 0 || vizinho > quantidadeDeVertices || vizinho - 1 == indice) {
                throw runtime_error("Vizinho invalido para o vertice " + to_string(indice + 1));
            }
            const size_t indiceDoVizinho = vizinho - 1;
            const bool inserido = vizinhosDoVertice.insert(indiceDoVizinho).second;
            if (!inserido) {
                throw runtime_error("Vizinho " + to_string(vizinho) + " repetido na lista do vertice "
                    + to_string(indice + 1));
            }
            if (indice < indiceDoVizinho) {
                arestasLidas.push_back({indice, indiceDoVizinho});
            }
        }
    }

    if (lerLinhaDoGrafo(arquivo, linha)) {
        throw runtime_error("Linha excedente apos as listas de adjacencia");
    }
    if (arquivo.bad() || !arquivo.eof()) {
        throw runtime_error("Falha durante a leitura do arquivo: " + caminho);
    }

    for (size_t indice = 0; indice < vizinhosDeclarados.size(); ++indice) {
        for (size_t vizinho : vizinhosDeclarados[indice]) {
            if (vizinhosDeclarados[vizinho].count(indice) == 0) {
                throw runtime_error("Aresta sem reciprocidade: o vertice " + to_string(indice + 1)
                    + " lista " + to_string(vizinho + 1) + ", mas o inverso falta");
            }
        }
    }

    if (arestasLidas.size() != quantidadeDeArestas) {
        throw runtime_error("Quantidade de arestas diferente do cabecalho METIS");
    }

    Grafo grafo(quantidadeDeVertices);
    for (Aresta aresta : arestasLidas) {
        grafo.adicionarAresta(aresta);
    }
    conferirConectividade(grafo);
    return grafo;
}

size_t lerContagemOriginal(const string& linha, const string& campo) {
    istringstream entrada(linha);
    string rotulo, valor, extra;
    if (!(entrada >> rotulo >> valor) || rotulo != campo || (entrada >> extra)) {
        throw runtime_error("Cabecalho invalido na instancia original: esperado " + campo);
    }
    return lerNumero(valor);
}

Grafo lerOriginal(istream& arquivo, const string& caminho, const string& primeiraLinha) {
    const size_t vertices = lerContagemOriginal(primeiraLinha, "V:");
    string linha;
    if (vertices == 0 || !getline(arquivo, linha)) {
        throw runtime_error("Cabecalho invalido na instancia original");
    }
    const size_t arestas = lerContagemOriginal(linha, "E:");
    if (arestas < vertices - 1) {
        throw runtime_error("Grafo desconexo: quantidade insuficiente de arestas");
    }

    if (!getline(arquivo, linha)) {
        throw runtime_error("Cabecalho das arestas ausente na instancia original");
    }
    istringstream colunas(linha);
    string id, origem, destino, extra;
    if (!(colunas >> id >> origem >> destino) || id != "Edge_Id"
        || origem != "Vi" || destino != "Vj" || (colunas >> extra)) {
        throw runtime_error("Cabecalho das arestas invalido na instancia original");
    }

    vector<pair<size_t, size_t>> arestasLidas;
    unordered_set<size_t> identificadores;
    while (getline(arquivo, linha)) {
        istringstream entrada(linha);
        if (!(entrada >> id)) {
            continue;
        }
        if (arestasLidas.size() == arestas || !(entrada >> origem >> destino)
            || (entrada >> extra) || id.front() != 'e') {
            throw runtime_error("Linha de aresta invalida na instancia original");
        }
        const size_t identificador = lerNumero(id.substr(1));
        const size_t primeiro = lerNumero(origem);
        const size_t segundo = lerNumero(destino);
        if (identificador == 0 || primeiro == 0 || primeiro > vertices
            || segundo == 0 || segundo > vertices || primeiro == segundo) {
            throw runtime_error("Aresta invalida na instancia original");
        }
        if (!identificadores.insert(identificador).second) {
            throw runtime_error("Identificador de aresta repetido na instancia original");
        }
        arestasLidas.emplace_back(min(primeiro, segundo) - 1, max(primeiro, segundo) - 1);
    }
    if (arquivo.bad() || !arquivo.eof()) {
        throw runtime_error("Falha durante a leitura do arquivo: " + caminho);
    }
    if (arestasLidas.size() != arestas) {
        throw runtime_error("Quantidade de arestas diferente do cabecalho da instancia original");
    }

    sort(arestasLidas.begin(), arestasLidas.end());
    if (adjacent_find(arestasLidas.begin(), arestasLidas.end()) != arestasLidas.end()) {
        throw runtime_error("Aresta repetida na instancia original");
    }
    Grafo grafo(vertices);
    for (const auto& [primeiro, segundo] : arestasLidas) {
        grafo.adicionarAresta({primeiro, segundo});
    }
    conferirConectividade(grafo);
    return grafo;
}

Grafo lerArquivo(const string& caminho, bool detectarFormato) {
    ifstream arquivo(caminho);
    if (!arquivo) {
        throw runtime_error("Nao foi possivel abrir o arquivo: " + caminho);
    }

    string linha;
    if (!lerLinhaDoGrafo(arquivo, linha)) {
        throw runtime_error("Cabecalho da instancia ausente");
    }
    istringstream cabecalho(linha);
    string campo;
    if (detectarFormato && (cabecalho >> campo) && campo == "V:") {
        return lerOriginal(arquivo, caminho, linha);
    }
    return lerMetis(arquivo, caminho, linha);
}
}

Grafo lerGrafoMetis(const string& caminho) {
    return lerArquivo(caminho, false);
}

Grafo lerGrafo(const string& caminho) {
    return lerArquivo(caminho, true);
}
