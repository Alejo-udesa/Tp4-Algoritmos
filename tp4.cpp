#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <queue>
#include <unordered_set>

#include "graphClass.h"
#include <algorithm>

using namespace std;

// Vértices: nombre de la ciudad, con su provincia como dato.
// Aristas: distancia aproximada en km. Cada ruta está en los dos sentidos.
using GrafoCiudades = Graph<string, int>;

// ================================================================
//                     CARGA DEL GRAFO (ya dada)
// ================================================================

static string strip(const string &s)
{
    const char *ws = " \t\r\n";
    size_t b = s.find_first_not_of(ws);
    if (b == string::npos)
        return "";
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

static vector<string> split(const string &l)
{
    vector<string> campos;
    stringstream ss(l);
    string campo;
    while (getline(ss, campo, ','))
        campos.push_back(strip(campo));
    return campos;
}

static bool cargarCiudades(GrafoCiudades &g, const string &path)
{
    ifstream file(path);
    if (!file)
    {
        cerr << "No se pudo abrir el archivo: " << path << "\n";
        return false;
    }
    string l;
    getline(file, l); // encabezado: ciudad,provincia,lat,lon
    while (getline(file, l))
    {
        l = strip(l);
        if (l.empty())
            continue;
        vector<string> c = split(l);
        g.add_vertex(c[0], c[1]);
    }
    return true;
}

static bool cargarRutas(GrafoCiudades &g, const string &path)
{
    ifstream file(path);
    if (!file)
    {
        cerr << "No se pudo abrir el archivo: " << path << "\n";
        return false;
    }
    string l;
    getline(file, l); // encabezado: ciudad1,ciudad2,distancia_km
    while (getline(file, l))
    {
        l = strip(l);
        if (l.empty())
            continue;
        vector<string> c = split(l);
        int distancia = stoi(c[2]);
        g.add_edge(c[0], c[1], distancia);
        g.add_edge(c[1], c[0], distancia);
    }
    return true;
}

// Posición de la ciudad en g.get_vertices() (-1 si no está).
int indiceDe(const GrafoCiudades &g, const string &ciudad)
{
    vector<string> ciudades = g.get_vertices();
    for (int i = 0; i < (int)ciudades.size(); i++)
    {
        if (ciudades[i] == ciudad)
            return i;
    }
    return -1;
}

// Devuelve la posición (en el vector) de la componente con más ciudades.
// Si hay empate se queda con la primera. El vector no puede estar vacío.
static size_t indiceMasGrande(const vector<vector<string>> &componentes){
    size_t mejor = 0;
    for (size_t i = 1; i < componentes.size(); i++){
        if (componentes[i].size() > componentes[mejor].size()){
            mejor = i;
        }
    }
    return mejor;
}

// ================================================================
//                  EJERCICIO 1: COMPONENTES CONEXAS
// ================================================================

vector<string> bfs(const GrafoCiudades &graph, const std::string &start, std::unordered_set<std::string> &black_list);
vector<int> dijkstra(const GrafoCiudades &g, string start);
vector<vector<string>> componentesConexas(const GrafoCiudades &g)
{
    vector<vector<string>> componentes;
    vector<string> ciudades = g.get_vertices();
    std::unordered_set<std::string> visitado;
    for (string c : ciudades)
    {
        if (visitado.find(c) == visitado.end()) {
            componentes.push_back(bfs(g, c, visitado));
        }
    }
    return componentes;
}


vector<string> bfs(const GrafoCiudades &graph, const std::string &start, std::unordered_set<std::string>& black_list)
{
    if (!graph.vertex_exists(start))
    {
        return {};
    }
    std::unordered_set<std::string> visitado;
    std::vector<std::string> order;
    std::queue<std::string> q;

    visitado.insert(start);
    q.push(start);

    while (!q.empty())
    {
        std::string current = q.front();
        q.pop();
        order.push_back(current);

        for (const std::string &neighbor : graph.get_neighbors(current))
        {
            if (visitado.find(neighbor) == visitado.end()) // posible poner visitado.contains(neighbour)
            {
                visitado.insert(neighbor);
                q.push(neighbor);
            }
        }
    }
    for (string v:visitado){
        black_list.insert(v);
    }
    return order;
}
// ================================================================
//        EJERCICIO 2: CAMINO MÍNIMO CON PESOS DE TODOS CON TODOS
// ================================================================

const int INFINITO = 1000000000;

static void imprimirDistancia(const GrafoCiudades &g,
                              const vector<vector<int>> &dist,
                              const string &a, const string &b)
{
    int i = indiceDe(g, a);
    int j = indiceDe(g, b);
    if (i == -1 || j == -1)
        cout << a << " - " << b << ": alguna de las ciudades no está en el grafo\n";
    else if (dist[i][j] == INFINITO)
        cout << a << " - " << b << ": no hay camino\n";
    else
        cout << a << " - " << b << ": " << dist[i][j] << " km\n";
}

// dist[i][j]: distancia mínima en km entre la ciudad i y la ciudad j, con
// las ciudades numeradas en el orden de g.get_vertices() (INFINITO si no hay
// camino).
vector<vector<int>> distanciasTodosConTodos(const GrafoCiudades &g)
{
    vector<vector<int>> dist;

    for (string v : g.get_vertices())
        dist.push_back(dijkstra(g, v));

    return dist;
}

vector<int> dijkstra(const GrafoCiudades &g, string start)
{
    // es sin cola de prioridad, con lista de visitados pero sin lista de padres, a diferencia de como vimos en clase, porque solo pide distancia.
    vector<string> vertices = g.get_vertices();
    unordered_map<string, int> dist;
    unordered_set<string> visitados;

    for (string v : vertices)
        dist[v] = INFINITO;

    dist[start] = 0;

    while (visitados.size() < vertices.size())
    {
        string u;
        int minimo = INFINITO;

        for (string v : vertices)
        {
            if (visitados.find(v) == visitados.end()
                && dist[v] < minimo)
            {
                minimo = dist[v];
                u = v;
            }
        }

        if (minimo == INFINITO)
            break;

        visitados.insert(u);

        for (string v : g.get_neighbors(u))
        {
            int peso = g.get_edge_data(u, v).value();

            if (dist[u] + peso < dist[v])
                dist[v] = dist[u] + peso;
        }
    }

    vector<int> resultado;

    for (string v : vertices)
        resultado.push_back(dist[v]);

    return resultado;
}
// ================================================================
//                     EJERCICIO 3: TRIÁNGULOS
// ================================================================



int contarTriangulos(const GrafoCiudades &g)
{
    int contador = 0;

    for (string u : g.get_vertices()){
        for (string v : g.get_neighbors(u)) {
            for (string w : g.get_neighbors(v)) {
                if (u!=v && v!=w && u!=w && g.edge_exists(w, u)) {
                    contador ++;
                }
            }
        }
    }

    return contador/6;
}

// ================================================================
//                EJERCICIO 4: DIÁMETRO CON PESOS
// ================================================================

class Diametro
{
public:
    int distancia;
    string ciudad1;
    string ciudad2;
};

Diametro diametro(const GrafoCiudades &g, const vector<vector<int>> &dist)
{
    vector<string> ciudades = g.get_vertices();
    Diametro mejor = {0, "", ""};

    for (size_t i = 0; i < ciudades.size(); i++){
        for (size_t j = i + 1; j < ciudades.size(); j++){
            if (dist[i][j] == INFINITO){
                continue;
            }

            if (dist[i][j] > mejor.distancia){
                mejor = {dist[i][j], ciudades[i], ciudades[j]};
            }
        }
    }
    return mejor;
}

// ================================================================
//          EJERCICIO 5: RANDOM WALKS Y LA CIUDAD MÁS CENTRAL
// ================================================================

// visitas[c]: cantidad de veces que los random walks pasaron por c.
using Visitas = unordered_map<string, int>;

Visitas randomWalks(const GrafoCiudades &g, int cantidad, int largo)
{
    mt19937 gen(42);
    vector<string> ciudades = g.get_vertices();

    Visitas visitas;
    for (const string &c : ciudades){
        visitas[c] = 0;
    }
    if (ciudades.empty()){
        return visitas;
    }

    
    unordered_map<string, vector<string>> vecinos;
    for (const string &c : ciudades){
        vecinos[c] = g.get_neighbors(c);
    }

    uniform_int_distribution<int> elegirCiudad(0, (int)ciudades.size() - 1);

    for (int w = 0; w < cantidad; w++){
        string actual = ciudades[elegirCiudad(gen)];
        visitas[actual]++;

        for (int paso = 0; paso < largo; paso++){
            const vector<string> &opciones = vecinos[actual];
            if (opciones.empty()){
                break;
            }
            uniform_int_distribution<int> elegirVecino(0, (int)opciones.size() - 1);
            actual = opciones[elegirVecino(gen)];
            visitas[actual]++;
        }
    }
    return visitas;
}


Visitas randomWalksPorDistancia(const GrafoCiudades &g, int cantidad, int largo)
{
    mt19937 gen(42);
    vector<string> ciudades = g.get_vertices();

    Visitas visitas;
    for (const string &c : ciudades){
        visitas[c] = 0;
    }
    if (ciudades.empty()){
        return visitas;
    }

    unordered_map<string, vector<string>> vecinos;
    unordered_map<string, vector<double>> pesos;
    unordered_map<string, double> pesoTotal;
    for (const string &c : ciudades){
        vecinos[c] = g.get_neighbors(c);
        pesos[c] = {};
        pesoTotal[c] = 0.0;
        for (const string &v : vecinos[c]){
            double peso = 1.0 / g.get_edge_data(c, v).value();
            pesos[c].push_back(peso);
            pesoTotal[c] += peso;
        }
    }

    uniform_int_distribution<int> elegirCiudad(0, (int)ciudades.size() - 1);

    for (int w = 0; w < cantidad; w++){
        string actual = ciudades[elegirCiudad(gen)];
        visitas[actual]++;

        for (int paso = 0; paso < largo; paso++){
            const vector<string> &opciones = vecinos[actual];
            if (opciones.empty()){
                break;
            }

            uniform_real_distribution<double> sorteo(0.0, pesoTotal[actual]);
            double r = sorteo(gen);
            double acumulado = 0.0;
            size_t elegido = opciones.size() - 1;
            for (size_t k = 0; k < opciones.size(); k++){
                acumulado += pesos[actual][k];
                if (r < acumulado){
                    elegido = k;
                    break;
                }
            }

            actual = opciones[elegido];
            visitas[actual]++;
        }
    }
    return visitas;
}


static bool mayorValor(const pair<string, int> &a, const pair<string, int> &b){
    if (a.second != b.second){
        return a.second > b.second;
    }
    return a.first < b.first;
}


static vector<pair<string, int>> ordenarDesc(const unordered_map<string, int> &valores){
    vector<pair<string, int>> lista;
    for (const auto &par : valores){
        lista.push_back(par);
    }
    sort(lista.begin(), lista.end(), mayorValor);
    return lista;
}


static void imprimirTop(const string &titulo, const unordered_map<string, int> &valores, int n){
    vector<pair<string, int>> lista = ordenarDesc(valores);
    cout << titulo << ":\n";
    for (int i = 0; i < n && i < (int)lista.size(); i++){
        cout << "  " << i + 1 << ". " << lista[i].first << ": " << lista[i].second << "\n";
    } 
}

// ================================================================
//                   EJERCICIO 6: ANÁLISIS LIBRE
// ================================================================

static bool mayorCloseness(const pair<string, double> &a, const pair<string, double> &b){
    if (a.second != b.second){
        return a.second > b.second;
    }
    return a.first < b.first;
}

void analisisLibre(const GrafoCiudades &g, const vector<vector<int>> &dist, const Visitas &visitas){
    vector<string> ciudades = g.get_vertices();
    vector<vector<string>> componentes = componentesConexas(g);
    unordered_set<string> principal;

    for (const string &c : componentes[indiceMasGrande(componentes)]){
        principal.insert(c);
    }

    vector<pair<string, double>> closeness;
    for (size_t i = 0; i < ciudades.size(); i++){
        if (principal.find(ciudades[i]) == principal.end()){
            continue;
        }

        long long suma = 0;
        int alcanzables = 0;

        for (size_t j = 0; j < ciudades.size(); j++){
            if (i == j || dist[i][j] == INFINITO){
                continue;
            }
            suma += dist[i][j];
            alcanzables++;
        }

        if (alcanzables > 0){
            closeness.push_back({ciudades[i], (double)alcanzables / (double)suma});
        }
    }

    sort(closeness.begin(), closeness.end(), mayorCloseness);

    cout << "Closeness centrality, top 10 (componente más grande):\n";
    for (int i = 0; i < 10 && i < (int)closeness.size(); i++){
        cout << "  " << i + 1 << ". " << closeness[i].first << ": promedio " << 1.0 / closeness[i].second << " km\n";
    }

    vector<pair<string, int>> topWalks = ordenarDesc(visitas);
    int coinciden = 0;
    for (int i = 0; i < 10 && i < (int)closeness.size(); i++){
        for (int k = 0; k < 10 && k < (int)topWalks.size(); k++){
            if (closeness[i].first == topWalks[k].first){
                coinciden++;
            }
        }
    }
    cout << "Coinciden con el top 10 de random walks: " << coinciden << " de 10\n";
}

// ================================================================
//                              MAIN
// ================================================================

int main(int argc, char *argv[])
{
    string pathCiudades = argc > 1 ? argv[1] : "ciudades_argentina.csv";
    string pathRutas = argc > 2 ? argv[2] : "grafo_ciudades.csv";

    GrafoCiudades g;
    if (!cargarCiudades(g, pathCiudades))
        return 1;
    if (!cargarRutas(g, pathRutas))
        return 1;
    cout << "Ciudades cargadas: " << g.get_vertices().size() << "\n\n";

    cout << "=== Ejercicio 1 ===\n";
    vector<vector<string>> componentes = componentesConexas(g);
    cout << "Componentes conexas: " << componentes.size() << "\n";
    size_t idxMax = indiceMasGrande(componentes);
    cout << "Tamaño de la más grande: " << componentes[idxMax].size() << "\n";
    cout << "Ciudades fuera de la más grande:\n";
    for (size_t i = 0; i < componentes.size(); i++){
        if (i == idxMax){
            continue;
        }
        for (const string &c : componentes[i]){
            cout << "  - " << c << " (" << g.get_vertex_data(c).value_or("?") << ")\n";
        }
    }

    cout << "\n=== Ejercicio 2 ===\n";
    vector<vector<int>> dist = distanciasTodosConTodos(g);
    imprimirDistancia(g, dist, "Buenos Aires", "La Quiaca");
    imprimirDistancia(g, dist, "Buenos Aires", "Ushuaia");

    cout << "\n=== Ejercicio 3 ===\n";
    cout << "Triángulos: " << contarTriangulos(g) << "\n";

    cout << "\n=== Ejercicio 4 ===\n";
    Diametro d = diametro(g, dist);
    cout << "Diámetro: " << d.distancia << " km, entre " << d.ciudad1 << " y "
         << d.ciudad2 << "\n";

    cout << "\n=== Ejercicio 5 ===\n";
    Visitas visitas = randomWalks(g, 10000, 100);
    Visitas visitasPorDistancia = randomWalksPorDistancia(g, 10000, 100);
    Visitas grados;
    for (const string &c : g.get_vertices()){
        grados[c] = (int)g.get_neighbors(c).size();
    }

    imprimirTop("Top 10 random walk uniforme", visitas, 10);
    imprimirTop("Top 10 random walk por distancia", visitasPorDistancia, 10);
    imprimirTop("Top 10 por grado", grados, 10);

    cout << "\n=== Ejercicio 6 ===\n";
    analisisLibre(g, dist, visitas);

    return 0;
}
