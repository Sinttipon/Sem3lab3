#include "algorithms/ShortestPath.hpp"
#include "graph/DirectedGraph.hpp"
#include "graph/Graph.hpp"
#include "graph/VertexRegistry.hpp"
#include "queue/SortedArrayPriorityQueue.hpp"
#include "util/GridGenerator.hpp"
#include <chrono>
#include <iostream>
#include <string>

template <typename W>
void PrintResult(const char *title, const SearchResult<W> &result, const VertexRegistry<std::string> *names)
{
    std::cout << title << ": обработано вершин " << result.settledCount << '\n';
    for (std::size_t i = 0; i < result.targets.GetLength(); ++i)
    {
        std::size_t target = result.targets[i];
        std::cout << "  цель ";
        if (names)
            std::cout << names->KeyOf(target);
        else
            std::cout << target;
        if (!result.IsArrivalKnown(i))
            std::cout << (result.mode == SearchMode::NearestOnly ? ": не вычислялось\n" : ": недостижима\n");
        else
            std::cout << ": " << result.arrivals[i] << '\n';
    }
    if (!result.HasNearest())
    {
        std::cout << "  маршрут не найден\n";
        return;
    }
    std::cout << "  ближайшая: ";
    ArraySequence<std::size_t> path = result.PathTo(result.nearestTarget);
    if (path.GetLength() > 12)
    {
        std::cout << (names ? names->KeyOf(result.nearestTarget) : std::to_string(result.nearestTarget))
                  << ", вершин в маршруте " << path.GetLength() << '\n';
        return;
    }
    for (std::size_t i = 0; i < path.GetLength(); ++i)
    {
        if (i != 0)
            std::cout << " -> ";
        if (names)
            std::cout << names->KeyOf(path[i]);
        else
            std::cout << path[i];
    }
    std::cout << '\n';
}

void SmallExample()
{
    VertexRegistry<std::string> names;
    DirectedGraph<int> graph;
    auto vertex = [&](const std::string &name) {
        std::size_t index = names.GetOrAdd(name);
        if (index == graph.IdBound())
            graph.AddVertex();
        return index;
    };
    graph.AddTwoWayEdge(vertex("A"), vertex("B"), 4);
    graph.AddTwoWayEdge(vertex("A"), vertex("C"), 1);
    graph.AddTwoWayEdge(vertex("C"), vertex("B"), 2);
    graph.AddTwoWayEdge(vertex("B"), vertex("D"), 5);
    vertex("E");
    ArraySequence<std::size_t> targets{names.IndexOf("D"), names.IndexOf("E")};
    std::cout << "Граф: вершин " << graph.VertexCount() << ", рёбер " << graph.EdgeCount() << '\n';
    PrintResult("Пример A-B-C-D, Дейкстра", Dijkstra(graph, names.IndexOf("A"), targets), &names);
    graph.RemoveVertex(names.IndexOf("C"));
    std::cout << "\nУдалена вершина C: вершин " << graph.VertexCount() << ", рёбер " << graph.EdgeCount() << '\n';
    PrintResult("После удаления, Дейкстра", Dijkstra(graph, names.IndexOf("A"), targets), &names);
}

template <typename Function>
double MeasureMilliseconds(Function &&function)
{
    auto start = std::chrono::steady_clock::now();
    function();
    auto finish = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

void GridExample()
{
    GridOptions options;
    options.rows = 150;
    options.columns = 150;
    options.oneWayShare = 0.1;
    options.signalShare = 0.2;
    options.seed = 42;
    GridMap map = GenerateGrid(options);
    const DirectedGraph<double> &classic = map.graph;
    double buildMs = 0.0;
    Graph<double> graph;
    buildMs = MeasureMilliseconds([&] { graph = classic.ToCompressed(); });
    std::size_t source = GridVertex(options, 75, 75);
    ArraySequence<std::size_t> targets{GridVertex(options, 10, 20), GridVertex(options, 140, 130),
                                       GridVertex(options, 80, 5)};
    std::cout << "\nСетка " << options.rows << "x" << options.columns << ": вершин " << graph.VertexCount()
              << ", рёбер " << graph.EdgeCount() << ", упаковка в CSR " << buildMs << " мс\n";

    double maxSpeed = GeoTimeHeuristic::MaxSpeedBound(graph, map.positions);
    SearchResult<double> onClassic, heap, sorted, linear, astar;
    double classicMs = MeasureMilliseconds([&] { onClassic = Dijkstra(classic, source, targets); });
    double heapMs = MeasureMilliseconds([&] { heap = Dijkstra(graph, source, targets); });
    double sortedMs = MeasureMilliseconds(
        [&] { sorted = Dijkstra<Graph<double>, SortedArrayPriorityQueue<std::size_t, double>>(graph, source, targets); });
    double linearMs = MeasureMilliseconds([&] { linear = DijkstraLinear(graph, source, targets); });
    double astarMs = MeasureMilliseconds(
        [&] { astar = AStar(graph, map.positions, source, targets, maxSpeed, SearchMode::NearestOnly); });

    PrintResult("Дейкстра + куча на изменяемом графе, с", onClassic, nullptr);
    std::cout << "  время " << classicMs << " мс\n";

    PrintResult("Дейкстра + куча на CSR, с", heap, nullptr);
    std::cout << "  время " << heapMs << " мс\n";
    PrintResult("Дейкстра + отсортированный массив, с", sorted, nullptr);
    std::cout << "  время " << sortedMs << " мс\n";
    PrintResult("Дейкстра линейный, с", linear, nullptr);
    std::cout << "  время " << linearMs << " мс\n";
    PrintResult("A* до ближайшей, с", astar, nullptr);
    std::cout << "  время " << astarMs << " мс\n";
}

int main()
{
    try
    {
        SmallExample();
        GridExample();
    }
    catch (const IException &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
