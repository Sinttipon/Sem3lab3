#include "algorithms/ShortestPath.hpp"
#include "core/ArraySequence.hpp"
#include "core/HashTable.hpp"
#include "graph/AdjacencyList.hpp"
#include "graph/DirectedGraph.hpp"
#include "graph/Graph.hpp"
#include "graph/VertexRegistry.hpp"
#include "queue/BinaryHeapPriorityQueue.hpp"
#include "queue/SortedArrayPriorityQueue.hpp"
#include "util/GridGenerator.hpp"
#include "util/Random.hpp"
#include <chrono>
#include <cmath>
#include <gtest/gtest.h>
#include <string>

TEST(ArraySequenceTest, AppendGrowsAndKeepsOrder)
{
    ArraySequence<int> sequence;
    for (int i = 0; i < 1000; ++i)
        sequence.Append(i);
    EXPECT_EQ(sequence.GetLength(), 1000u);
    EXPECT_EQ(sequence.GetFirst(), 0);
    EXPECT_EQ(sequence.GetLast(), 999);
    EXPECT_EQ(sequence.Get(500), 500);
    EXPECT_GE(sequence.GetCapacity(), 1000u);
}

TEST(ArraySequenceTest, InsertPrependRemove)
{
    ArraySequence<int> sequence{1, 2, 4};
    sequence.InsertAt(3, 2);
    sequence.Prepend(0);
    EXPECT_EQ(sequence.GetLength(), 5u);
    for (int i = 0; i < 5; ++i)
        EXPECT_EQ(sequence.Get(i), i);
    sequence.Remove(2);
    EXPECT_EQ(sequence.GetLength(), 4u);
    EXPECT_EQ(sequence.Get(2), 3);
    EXPECT_THROW(sequence.Remove(42), InvalidArgument);
}

TEST(ArraySequenceTest, BoundsAndEmpty)
{
    ArraySequence<int> sequence;
    EXPECT_TRUE(sequence.IsEmpty());
    EXPECT_THROW(sequence.GetFirst(), EmptyStructureException);
    EXPECT_THROW(sequence.GetLast(), EmptyStructureException);
    EXPECT_THROW(sequence.Get(0), IndexOutOfRange);
    EXPECT_THROW(sequence.InsertAt(1, 1), IndexOutOfRange);
}

TEST(ArraySequenceTest, Subsequence)
{
    ArraySequence<int> sequence{10, 20, 30, 40, 50};
    auto sub = sequence.GetSubsequence(1, 3);
    ASSERT_EQ(sub->GetLength(), 3u);
    EXPECT_EQ(sub->Get(0), 20);
    EXPECT_EQ(sub->Get(2), 40);
    EXPECT_THROW(sequence.GetSubsequence(3, 1), IndexOutOfRange);
    EXPECT_THROW(sequence.GetSubsequence(0, 5), IndexOutOfRange);
}

TEST(ArraySequenceTest, CopyIsDeep)
{
    ArraySequence<int> original{1, 2, 3};
    ArraySequence<int> copy = original;
    copy.Set(0, 100);
    EXPECT_EQ(original.Get(0), 1);
    EXPECT_EQ(copy.Get(0), 100);
}

TEST(HashTableTest, AddGetUpdate)
{
    HashTable<int, std::string> table;
    table.Add(1, "one");
    table.Add(2, "two");
    EXPECT_EQ(table.GetCount(), 2u);
    EXPECT_EQ(table.Get(1), "one");
    table.Add(1, "uno");
    EXPECT_EQ(table.GetCount(), 2u);
    EXPECT_EQ(table.Get(1), "uno");
    EXPECT_TRUE(table.ContainsKey(2));
    EXPECT_FALSE(table.ContainsKey(3));
    EXPECT_THROW(table.Get(3), KeyNotFoundException);
    std::string value;
    EXPECT_FALSE(table.TryGet(3, value));
    EXPECT_TRUE(table.TryGet(2, value));
    EXPECT_EQ(value, "two");
}

TEST(HashTableTest, GrowsAndShrinks)
{
    HashTable<int, int> table;
    std::size_t initial = table.GetCapacity();
    for (int i = 0; i < 10000; ++i)
        table.Add(i, i * i);
    EXPECT_EQ(table.GetCount(), 10000u);
    EXPECT_GE(table.GetCapacity(), 10000u);
    for (int i = 0; i < 10000; ++i)
        ASSERT_EQ(table.Get(i), i * i);
    for (int i = 0; i < 9990; ++i)
        table.Remove(i);
    EXPECT_EQ(table.GetCount(), 10u);
    EXPECT_LT(table.GetCapacity(), 10000u);
    for (int i = 9990; i < 10000; ++i)
        EXPECT_EQ(table.Get(i), i * i);
    EXPECT_THROW(table.Remove(0), KeyNotFoundException);
    table.Clear();
    EXPECT_EQ(table.GetCount(), 0u);
    EXPECT_EQ(table.GetCapacity(), initial);
}

TEST(HashTableTest, RandomOperationsKeepConsistency)
{
    HashTable<long long, long long> table;
    ArraySequence<long long> present;
    Random random(7);
    for (int step = 0; step < 20000; ++step)
    {
        long long key = static_cast<long long>(random.Below(2000));
        if (random.Below(3) == 0 && table.ContainsKey(key))
            table.Remove(key);
        else
            table.Add(key, key * 3);
    }
    for (long long key = 0; key < 2000; ++key)
    {
        long long value = 0;
        if (table.TryGet(key, value))
            EXPECT_EQ(value, key * 3);
    }
}

TEST(HashTableTest, StringKeys)
{
    HashTable<std::string, int> table;
    table.Add("Тверская", 1);
    table.Add("Арбат", 2);
    EXPECT_EQ(table.Get("Арбат"), 2);
    table.Remove("Тверская");
    EXPECT_FALSE(table.ContainsKey("Тверская"));
}

template <typename Queue>
void CheckQueueOrder()
{
    Queue queue;
    Random random(3);
    for (int i = 0; i < 500; ++i)
    {
        int priority = static_cast<int>(random.Below(100));
        queue.Enqueue(i, priority);
    }
    int previous = -1;
    while (!queue.IsEmpty())
    {
        auto entry = queue.DequeueEntry();
        EXPECT_LE(previous, entry.second);
        previous = entry.second;
    }
    EXPECT_THROW(queue.Dequeue(), EmptyStructureException);
    EXPECT_THROW(queue.PeekFirst(), EmptyStructureException);
}

TEST(PriorityQueueTest, SortedArrayOrder) { CheckQueueOrder<SortedArrayPriorityQueue<int, int>>(); }

TEST(PriorityQueueTest, BinaryHeapOrder) { CheckQueueOrder<BinaryHeapPriorityQueue<int, int>>(); }

TEST(PriorityQueueTest, SortedArrayPeekByRank)
{
    SortedArrayPriorityQueue<std::string, int> queue;
    queue.Enqueue("c", 30);
    queue.Enqueue("a", 10);
    queue.Enqueue("b", 20);
    EXPECT_EQ(queue.PeekFirst(), "a");
    EXPECT_EQ(queue.PeekLast(), "c");
    EXPECT_EQ(queue.Peek(1), "b");
    EXPECT_EQ(queue.PeekFirstPriority(), 10);
    EXPECT_THROW(queue.Peek(3), IndexOutOfRange);
}

TEST(PriorityQueueTest, EqualPrioritiesAreFifoInSortedArray)
{
    SortedArrayPriorityQueue<int, int> queue;
    queue.Enqueue(1, 5);
    queue.Enqueue(2, 5);
    queue.Enqueue(3, 5);
    EXPECT_EQ(queue.Dequeue(), 1);
    EXPECT_EQ(queue.Dequeue(), 2);
    EXPECT_EQ(queue.Dequeue(), 3);
}

template <typename Queue>
void CheckSequenceInterface()
{
    Queue queue;
    Sequence<Pair<int, int>> &sequence = queue;
    sequence.Append(Pair<int, int>(7, 3));
    sequence.Prepend(Pair<int, int>(8, 1));
    EXPECT_EQ(queue.GetLength(), 2u);
    EXPECT_EQ(queue.PeekFirst(), 8);
    EXPECT_THROW(sequence.InsertAt(Pair<int, int>(1, 1), 0), InvalidOperation);
    EXPECT_THROW(sequence.Remove(Pair<int, int>(7, 3)), InvalidOperation);
}

TEST(PriorityQueueTest, SortedArrayHidesSequenceMethods)
{
    CheckSequenceInterface<SortedArrayPriorityQueue<int, int>>();
}

TEST(PriorityQueueTest, BinaryHeapHidesSequenceMethods) { CheckSequenceInterface<BinaryHeapPriorityQueue<int, int>>(); }

TEST(GraphTest, BuildsCompressedRows)
{
    GraphBuilder<int> builder;
    for (int i = 0; i < 4; ++i)
        builder.AddVertex();
    builder.AddEdge(2, 0, 5);
    builder.AddEdge(0, 1, 1);
    builder.AddEdge(0, 2, 2);
    builder.AddEdge(1, 2, 3);
    Graph<int> graph = builder.Build();
    EXPECT_EQ(graph.VertexCount(), 4u);
    EXPECT_EQ(graph.EdgeCount(), 4u);
    EXPECT_EQ(graph.OutDegree(0), 2u);
    EXPECT_EQ(graph.OutDegree(3), 0u);
    int sum = 0;
    for (std::size_t e = graph.EdgesBegin(0); e < graph.EdgesEnd(0); ++e)
        sum += graph.EdgeWeight(e);
    EXPECT_EQ(sum, 3);
    EXPECT_EQ(graph.Target(graph.EdgesBegin(2)), 0u);
    EXPECT_THROW(graph.OutDegree(4), IndexOutOfRange);
}

TEST(GraphTest, RejectsInvalidInput)
{
    GraphBuilder<double> builder;
    builder.AddVertex();
    builder.AddVertex();
    EXPECT_THROW(builder.AddEdge(0, 2, 1.0), IndexOutOfRange);
    EXPECT_THROW(builder.AddEdge(0, 1, -1.0), InvalidArgument);
}

TEST(GraphTest, EmptyGraph)
{
    GraphBuilder<int> builder;
    Graph<int> graph = builder.Build();
    EXPECT_EQ(graph.VertexCount(), 0u);
    ArraySequence<std::size_t> targets;
    EXPECT_THROW(Dijkstra(graph, 0, targets), IndexOutOfRange);
}

TEST(VertexRegistryTest, MapsKeysToDenseIndices)
{
    VertexRegistry<long long> registry;
    EXPECT_EQ(registry.GetOrAdd(9000000001LL), 0u);
    EXPECT_EQ(registry.GetOrAdd(42), 1u);
    EXPECT_EQ(registry.GetOrAdd(9000000001LL), 0u);
    EXPECT_EQ(registry.KeyOf(1), 42);
    EXPECT_EQ(registry.GetCount(), 2u);
    EXPECT_THROW(registry.IndexOf(7), KeyNotFoundException);
}

Graph<int> SampleGraph()
{
    GraphBuilder<int> builder;
    for (int i = 0; i < 5; ++i)
        builder.AddVertex();
    builder.AddTwoWayEdge(0, 1, 4);
    builder.AddTwoWayEdge(0, 2, 1);
    builder.AddTwoWayEdge(2, 1, 2);
    builder.AddTwoWayEdge(1, 3, 5);
    return builder.Build();
}

TEST(ShortestPathTest, KnownDistancesAndPath)
{
    Graph<int> graph = SampleGraph();
    ArraySequence<std::size_t> targets{3};
    SearchResult<int> result = Dijkstra(graph, 0, targets);
    EXPECT_EQ(result.DistanceTo(1), 3);
    EXPECT_EQ(result.DistanceTo(3), 8);
    EXPECT_EQ(result.nearestTarget, 3u);
    ArraySequence<std::size_t> path = result.PathTo(3);
    ASSERT_EQ(path.GetLength(), 4u);
    EXPECT_EQ(path[0], 0u);
    EXPECT_EQ(path[1], 2u);
    EXPECT_EQ(path[2], 1u);
    EXPECT_EQ(path[3], 3u);
}

TEST(ShortestPathTest, UnreachableTarget)
{
    Graph<int> graph = SampleGraph();
    ArraySequence<std::size_t> targets{4};
    SearchResult<int> result = Dijkstra(graph, 0, targets);
    EXPECT_FALSE(result.HasNearest());
    EXPECT_FALSE(result.IsReachable(4));
    EXPECT_FALSE(result.IsArrivalKnown(0));
    EXPECT_EQ(result.PathTo(4).GetLength(), 0u);
}

TEST(ShortestPathTest, SourceIsTarget)
{
    Graph<int> graph = SampleGraph();
    ArraySequence<std::size_t> targets{3, 0};
    SearchResult<int> result = Dijkstra(graph, 0, targets, SearchMode::NearestOnly);
    EXPECT_EQ(result.nearestTarget, 0u);
    EXPECT_EQ(result.arrivals[1], 0);
    EXPECT_EQ(result.settledCount, 1u);
}

TEST(ShortestPathTest, NearestAmongSeveral)
{
    Graph<int> graph = SampleGraph();
    ArraySequence<std::size_t> targets{3, 1};
    SearchResult<int> result = Dijkstra(graph, 0, targets);
    EXPECT_EQ(result.nearestTarget, 1u);
    EXPECT_EQ(result.arrivals[0], 8);
    EXPECT_EQ(result.arrivals[1], 3);
}

TEST(ShortestPathTest, InvalidVertices)
{
    Graph<int> graph = SampleGraph();
    ArraySequence<std::size_t> targets{9};
    EXPECT_THROW(Dijkstra(graph, 0, targets), IndexOutOfRange);
    ArraySequence<std::size_t> ok{1};
    EXPECT_THROW(Dijkstra(graph, 9, ok), IndexOutOfRange);
}

TEST(ShortestPathTest, DurationWeights)
{
    using std::chrono::seconds;
    GraphBuilder<seconds> builder;
    builder.AddVertex();
    builder.AddVertex();
    builder.AddVertex();
    builder.AddEdge(0, 1, seconds(30));
    builder.AddEdge(1, 2, seconds(45));
    builder.AddEdge(0, 2, seconds(90));
    Graph<seconds> graph = builder.Build();
    ArraySequence<std::size_t> targets{2};
    SearchResult<seconds> result = Dijkstra(graph, 0, targets);
    EXPECT_EQ(result.arrivals[0], seconds(75));
    SearchResult<seconds> linear = DijkstraLinear(graph, 0, targets);
    EXPECT_EQ(linear.arrivals[0], seconds(75));
}

TEST(ShortestPathTest, ObserverSeesEverySettledVertex)
{
    Graph<int> graph = SampleGraph();
    ArraySequence<std::size_t> targets;
    RecordingObserver<int> observer;
    SearchResult<int> result = Dijkstra(graph, 0, targets, SearchMode::AllTargets, observer);
    std::size_t settles = 0;
    for (std::size_t i = 0; i < observer.Events().GetLength(); ++i)
        if (observer.Events()[i].kind == SearchEventKind::Settle)
            ++settles;
    EXPECT_EQ(settles, result.settledCount);
    EXPECT_EQ(result.settledCount, 4u);
}

TEST(ShortestPathTest, AllAlgorithmsAgreeOnRandomGrids)
{
    for (std::uint64_t seed = 1; seed <= 8; ++seed)
    {
        GridOptions options;
        options.rows = 25;
        options.columns = 30;
        options.oneWayShare = 0.3;
        options.signalShare = 0.3;
        options.seed = seed;
        GridMap map = GenerateGrid(options);
        Graph<double> graph = map.graph.ToCompressed();
        Random random(seed * 101);
        std::size_t source = random.Below(graph.VertexCount());
        ArraySequence<std::size_t> targets;
        for (int i = 0; i < 4; ++i)
            targets.Append(random.Below(graph.VertexCount()));
        double maxSpeed = GeoTimeHeuristic::MaxSpeedBound(graph, map.positions);

        SearchResult<double> classic = Dijkstra(map.graph, source, targets);
        SearchResult<double> heap = Dijkstra(graph, source, targets);
        SearchResult<double> sorted =
            Dijkstra<Graph<double>, SortedArrayPriorityQueue<std::size_t, double>>(graph, source, targets);
        SearchResult<double> linear = DijkstraLinear(graph, source, targets);
        SearchResult<double> astar = AStar(graph, map.positions, source, targets, maxSpeed);
        SearchResult<double> nearest = AStar(graph, map.positions, source, targets, maxSpeed, SearchMode::NearestOnly);

        for (std::size_t i = 0; i < targets.GetLength(); ++i)
        {
            EXPECT_NEAR(heap.arrivals[i], classic.arrivals[i], 1e-9);
            EXPECT_NEAR(heap.arrivals[i], sorted.arrivals[i], 1e-9);
            EXPECT_NEAR(heap.arrivals[i], linear.arrivals[i], 1e-9);
            EXPECT_NEAR(heap.arrivals[i], astar.arrivals[i], 1e-9);
        }
        ASSERT_TRUE(heap.HasNearest());
        EXPECT_NEAR(heap.DistanceTo(heap.nearestTarget), nearest.DistanceTo(nearest.nearestTarget), 1e-9);
        EXPECT_LE(nearest.settledCount, heap.settledCount);
    }
}

TEST(HeuristicTest, NeverOverestimates)
{
    GridOptions options;
    options.rows = 20;
    options.columns = 20;
    options.seed = 5;
    GridMap map = GenerateGrid(options);
    std::size_t target = GridVertex(options, 19, 19);
    ArraySequence<std::size_t> targets{target};
    GeoTimeHeuristic heuristic(map.positions, targets, GeoTimeHeuristic::MaxSpeedBound(map.graph, map.positions));
    for (std::size_t v = 0; v < map.graph.IdBound(); v += 7)
    {
        ArraySequence<std::size_t> one{target};
        SearchResult<double> exact = Dijkstra(map.graph, v, one);
        EXPECT_LE(heuristic(v), exact.arrivals[0] + 1e-9);
    }
}

TEST(HeuristicTest, RequiresPositionsForEveryVertex)
{
    DirectedGraph<double> graph;
    graph.AddVertex();
    graph.AddVertex();
    graph.AddEdge(0, 1, 10.0);
    ArraySequence<GeoPoint> positions{GeoPoint{55.0, 37.0}};
    ArraySequence<std::size_t> targets{1};
    EXPECT_THROW(GeoTimeHeuristic(positions, targets, 10.0), IndexOutOfRange);
    EXPECT_THROW(GeoTimeHeuristic::MaxSpeedBound(graph, positions), InvalidArgument);
    EXPECT_THROW(AStar(graph, positions, 0, targets, 10.0), InvalidArgument);
}

DirectedGraph<int> MakeDirected(std::size_t count)
{
    DirectedGraph<int> graph;
    for (std::size_t i = 0; i < count; ++i)
        graph.AddVertex();
    return graph;
}

TEST(DirectedGraphTest, AddAndQueryEdges)
{
    DirectedGraph<int> graph = MakeDirected(4);
    graph.AddEdge(0, 1, 3);
    graph.AddEdge(0, 2, 5);
    graph.AddEdge(2, 1, 1);
    EXPECT_EQ(graph.VertexCount(), 4u);
    EXPECT_EQ(graph.EdgeCount(), 3u);
    EXPECT_EQ(graph.OutDegree(0), 2u);
    EXPECT_EQ(graph.InDegree(1), 2u);
    EXPECT_EQ(graph.InDegree(3), 0u);
    EXPECT_TRUE(graph.ContainsEdge(2, 1));
    EXPECT_FALSE(graph.ContainsEdge(1, 2));
    EXPECT_EQ(graph.GetWeight(0, 2), 5);
    int incomingSum = 0;
    graph.ForEachInEdge(1, [&](std::size_t, int weight) { incomingSum += weight; });
    EXPECT_EQ(incomingSum, 4);
}

TEST(DirectedGraphTest, SetWeightUpdatesBothLists)
{
    DirectedGraph<int> graph = MakeDirected(2);
    graph.AddEdge(0, 1, 3);
    graph.SetWeight(0, 1, 9);
    EXPECT_EQ(graph.GetWeight(0, 1), 9);
    int seen = 0;
    graph.ForEachInEdge(1, [&](std::size_t, int weight) { seen = weight; });
    EXPECT_EQ(seen, 9);
    EXPECT_EQ(graph.EdgeCount(), 1u);
}

TEST(DirectedGraphTest, RemoveEdge)
{
    DirectedGraph<int> graph = MakeDirected(3);
    graph.AddEdge(0, 1, 1);
    graph.AddEdge(1, 0, 1);
    graph.RemoveEdge(0, 1);
    EXPECT_FALSE(graph.ContainsEdge(0, 1));
    EXPECT_TRUE(graph.ContainsEdge(1, 0));
    EXPECT_EQ(graph.InDegree(1), 0u);
    EXPECT_EQ(graph.EdgeCount(), 1u);
    EXPECT_THROW(graph.RemoveEdge(0, 1), KeyNotFoundException);
}

TEST(DirectedGraphTest, RemoveVertexInDenseGraphUpdatesOnlyNeighbours)
{
    const std::size_t count = 60;
    DirectedGraph<int> graph = MakeDirected(count);
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = 0; b < count; ++b)
            if (a != b)
                graph.AddEdge(a, b, static_cast<int>(a * count + b));
    graph.RemoveVertex(17);
    EXPECT_EQ(graph.VertexCount(), count - 1);
    EXPECT_EQ(graph.EdgeCount(), (count - 1) * (count - 2));
    EXPECT_FALSE(graph.ContainsVertex(17));
    for (std::size_t v = 0; v < count; ++v)
    {
        if (v == 17)
            continue;
        EXPECT_EQ(graph.OutDegree(v), count - 2);
        EXPECT_EQ(graph.InDegree(v), count - 2);
        EXPECT_FALSE(graph.ContainsEdge(v, 17));
        EXPECT_FALSE(graph.ContainsEdge(17, v));
    }
    EXPECT_EQ(graph.GetWeight(3, 40), static_cast<int>(3 * count + 40));
}

TEST(DirectedGraphTest, SelfLoop)
{
    DirectedGraph<int> graph = MakeDirected(2);
    graph.AddEdge(0, 0, 2);
    graph.AddEdge(0, 1, 3);
    graph.AddEdge(1, 0, 4);
    EXPECT_EQ(graph.EdgeCount(), 3u);
    EXPECT_EQ(graph.OutDegree(0), 2u);
    EXPECT_EQ(graph.InDegree(0), 2u);
    graph.RemoveVertex(0);
    EXPECT_EQ(graph.EdgeCount(), 0u);
    EXPECT_EQ(graph.InDegree(1), 0u);
    EXPECT_EQ(graph.OutDegree(1), 0u);
}

TEST(DirectedGraphTest, RejectsInvalidOperations)
{
    DirectedGraph<int> graph = MakeDirected(3);
    graph.AddEdge(0, 1, 1);
    EXPECT_THROW(graph.AddEdge(0, 1, 2), InvalidOperation);
    EXPECT_THROW(graph.AddEdge(0, 2, -1), InvalidArgument);
    EXPECT_THROW(graph.AddEdge(0, 3, 1), IndexOutOfRange);
    EXPECT_THROW(graph.SetWeight(1, 0, 1), KeyNotFoundException);
    EXPECT_THROW(graph.GetWeight(1, 2), KeyNotFoundException);
    graph.RemoveVertex(2);
    EXPECT_THROW(graph.RemoveVertex(2), InvalidArgument);
    EXPECT_THROW(graph.AddEdge(0, 2, 1), InvalidArgument);
    EXPECT_THROW(graph.OutDegree(2), InvalidArgument);
    EXPECT_FALSE(graph.ContainsEdge(0, 2));
    EXPECT_FALSE(graph.ContainsVertex(5));
    EXPECT_THROW(graph.ForEachOutEdge(5, [](std::size_t, int) {}), IndexOutOfRange);
}

TEST(DirectedGraphTest, RandomOperationsMatchMatrix)
{
    const std::size_t count = 30;
    DirectedGraph<int> graph = MakeDirected(count);
    DynamicArray<int> matrix(count * count, -1);
    DynamicArray<unsigned char> alive(count, 1);
    Random random(77);
    for (int step = 0; step < 20000; ++step)
    {
        std::size_t a = random.Below(count);
        std::size_t b = random.Below(count);
        std::size_t action = random.Below(10);
        if (!alive[a] || !alive[b])
            continue;
        if (action < 5 && matrix[a * count + b] < 0)
        {
            int weight = static_cast<int>(random.Below(100));
            graph.AddEdge(a, b, weight);
            matrix[a * count + b] = weight;
        }
        else if (action < 9 && matrix[a * count + b] >= 0)
        {
            graph.RemoveEdge(a, b);
            matrix[a * count + b] = -1;
        }
        else if (action == 9 && step % 997 == 0)
        {
            graph.RemoveVertex(a);
            alive[a] = 0;
            for (std::size_t v = 0; v < count; ++v)
            {
                matrix[a * count + v] = -1;
                matrix[v * count + a] = -1;
            }
        }
    }
    std::size_t edges = 0;
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = 0; b < count; ++b)
        {
            int expected = matrix[a * count + b];
            EXPECT_EQ(graph.ContainsEdge(a, b), expected >= 0);
            if (expected >= 0)
            {
                EXPECT_EQ(graph.GetWeight(a, b), expected);
                ++edges;
            }
        }
    EXPECT_EQ(graph.EdgeCount(), edges);
}

TEST(DirectedGraphTest, RemovedIdIsReused)
{
    DirectedGraph<int> graph = MakeDirected(4);
    graph.AddEdge(0, 2, 1);
    graph.AddEdge(2, 3, 1);
    graph.RemoveVertex(2);
    EXPECT_EQ(graph.FreeIdCount(), 1u);
    std::size_t reused = graph.AddVertex();
    EXPECT_EQ(reused, 2u);
    EXPECT_EQ(graph.IdBound(), 4u);
    EXPECT_EQ(graph.FreeIdCount(), 0u);
    EXPECT_TRUE(graph.ContainsVertex(2));
    EXPECT_EQ(graph.OutDegree(2), 0u);
    EXPECT_EQ(graph.InDegree(2), 0u);
    EXPECT_FALSE(graph.ContainsEdge(0, 2));
    EXPECT_EQ(graph.AddVertex(), 4u);
}

TEST(DirectedGraphTest, CompactRenumbersVertices)
{
    DirectedGraph<int> graph = MakeDirected(6);
    graph.AddEdge(0, 5, 7);
    graph.AddEdge(5, 3, 2);
    graph.AddEdge(3, 0, 4);
    graph.AddEdge(1, 3, 9);
    graph.RemoveVertex(1);
    graph.RemoveVertex(4);
    ArraySequence<std::size_t> newId = graph.Compact();
    EXPECT_EQ(graph.IdBound(), 4u);
    EXPECT_EQ(graph.VertexCount(), 4u);
    EXPECT_EQ(graph.EdgeCount(), 3u);
    EXPECT_EQ(graph.FreeIdCount(), 0u);
    EXPECT_EQ(newId[1], NoVertex);
    EXPECT_EQ(newId[4], NoVertex);
    EXPECT_EQ(newId[5], 3u);
    EXPECT_EQ(graph.GetWeight(newId[0], newId[5]), 7);
    EXPECT_EQ(graph.GetWeight(newId[5], newId[3]), 2);
    EXPECT_EQ(graph.GetWeight(newId[3], newId[0]), 4);
    EXPECT_EQ(graph.InDegree(newId[3]), 1u);
    ArraySequence<std::size_t> targets{newId[3]};
    EXPECT_EQ(Dijkstra(graph, newId[0], targets).arrivals[0], 9);
}

TEST(AdjacencyListTest, SwitchesBetweenArrayAndIndex)
{
    AdjacencyList<int> list;
    for (std::size_t i = 0; i < 8; ++i)
        list.Add(i * 10, static_cast<int>(i));
    EXPECT_FALSE(list.IsIndexed());
    list.Add(80, 8);
    EXPECT_TRUE(list.IsIndexed());
    for (std::size_t i = 0; i <= 8; ++i)
        EXPECT_EQ(list.WeightOf(i * 10), static_cast<int>(i));
    for (std::size_t i = 0; i < 6; ++i)
        list.Remove(i * 10);
    EXPECT_FALSE(list.IsIndexed());
    EXPECT_EQ(list.GetCount(), 3u);
    EXPECT_EQ(list.WeightOf(70), 7);
    EXPECT_THROW(list.Remove(0), KeyNotFoundException);
    AdjacencyList<int> copy = list;
    copy.SetWeight(70, 100);
    EXPECT_EQ(list.WeightOf(70), 7);
    EXPECT_EQ(copy.WeightOf(70), 100);
}

TEST(AdjacencyListTest, RandomOperationsMatchReference)
{
    const std::size_t range = 64;
    AdjacencyList<int> list;
    DynamicArray<int> reference(range, -1);
    Random random(2024);
    for (int step = 0; step < 50000; ++step)
    {
        std::size_t key = random.Below(range);
        if (reference[key] < 0)
        {
            int weight = static_cast<int>(random.Below(1000));
            list.Add(key, weight);
            reference[key] = weight;
        }
        else if (random.Below(3) == 0)
        {
            int weight = static_cast<int>(random.Below(1000));
            list.SetWeight(key, weight);
            reference[key] = weight;
        }
        else
        {
            list.Remove(key);
            reference[key] = -1;
        }
    }
    std::size_t expected = 0;
    for (std::size_t key = 0; key < range; ++key)
    {
        EXPECT_EQ(list.Contains(key), reference[key] >= 0);
        if (reference[key] >= 0)
        {
            EXPECT_EQ(list.WeightOf(key), reference[key]);
            ++expected;
        }
    }
    EXPECT_EQ(list.GetCount(), expected);
}

TEST(DirectedGraphTest, CompressedCopyKeepsIdsAndDistances)
{
    DirectedGraph<int> graph = MakeDirected(5);
    graph.AddTwoWayEdge(0, 1, 4);
    graph.AddTwoWayEdge(0, 2, 1);
    graph.AddTwoWayEdge(2, 1, 2);
    graph.AddTwoWayEdge(1, 3, 5);
    graph.AddEdge(3, 4, 1);
    graph.RemoveVertex(2);
    Graph<int> compressed = graph.ToCompressed();
    EXPECT_EQ(compressed.VertexCount(), 5u);
    EXPECT_EQ(compressed.EdgeCount(), graph.EdgeCount());
    EXPECT_EQ(compressed.OutDegree(2), 0u);
    ArraySequence<std::size_t> targets{3, 4};
    SearchResult<int> onClassic = Dijkstra(graph, 0, targets);
    SearchResult<int> onCompressed = Dijkstra(compressed, 0, targets);
    EXPECT_EQ(onClassic.arrivals[0], 9);
    EXPECT_EQ(onClassic.arrivals[1], 10);
    EXPECT_EQ(onCompressed.arrivals[0], 9);
    EXPECT_EQ(onCompressed.arrivals[1], 10);
}

TEST(DirectedGraphTest, ShortestPathAfterRemoval)
{
    DirectedGraph<int> graph = MakeDirected(4);
    graph.AddTwoWayEdge(0, 1, 4);
    graph.AddTwoWayEdge(0, 2, 1);
    graph.AddTwoWayEdge(2, 1, 2);
    graph.AddTwoWayEdge(1, 3, 5);
    ArraySequence<std::size_t> targets{3};
    EXPECT_EQ(Dijkstra(graph, 0, targets).arrivals[0], 8);
    graph.RemoveVertex(2);
    SearchResult<int> result = Dijkstra(graph, 0, targets);
    EXPECT_EQ(result.arrivals[0], 9);
    ArraySequence<std::size_t> path = result.PathTo(3);
    ASSERT_EQ(path.GetLength(), 3u);
    EXPECT_EQ(path[1], 1u);
    EXPECT_EQ(DijkstraLinear(graph, 0, targets).arrivals[0], 9);
    EXPECT_THROW(Dijkstra(graph, 2, targets), InvalidArgument);
    ArraySequence<std::size_t> removedTarget{2};
    EXPECT_THROW(Dijkstra(graph, 0, removedTarget), InvalidArgument);
}

TEST(GeoTest, HaversineKnownDistance)
{
    GeoPoint a{55.7558, 37.6173};
    GeoPoint b{59.9343, 30.3351};
    EXPECT_NEAR(HaversineMeters(a, b) / 1000.0, 634.0, 5.0);
    EXPECT_NEAR(HaversineMeters(a, a), 0.0, 1e-9);
}
