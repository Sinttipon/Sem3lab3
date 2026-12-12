#pragma once
#include "../core/ArraySequence.hpp"
#include "../core/exceptions.hpp"
#include "Weight.hpp"
#include <cstddef>
#include <utility>

template <Weight W>
class GraphBuilder;

template <Weight W>
class Graph
{
private:
    ArraySequence<std::size_t> offsets;
    ArraySequence<std::size_t> targets;
    ArraySequence<W> weights;

    friend class GraphBuilder<W>;

    void CheckVertex(std::size_t vertex, const char *context) const
    {
        if (vertex >= VertexCount())
            throw IndexOutOfRange(vertex, VertexCount(), context);
    }

public:
    using WeightType = W;

    Graph() : offsets(1, 0) {}

    std::size_t VertexCount() const noexcept { return offsets.GetLength() - 1; }
    std::size_t IdBound() const noexcept { return VertexCount(); }
    std::size_t EdgeCount() const noexcept { return targets.GetLength(); }
    bool ContainsVertex(std::size_t vertex) const noexcept { return vertex < VertexCount(); }

    std::size_t EdgesBegin(std::size_t vertex) const noexcept { return offsets[vertex]; }
    std::size_t EdgesEnd(std::size_t vertex) const noexcept { return offsets[vertex + 1]; }
    std::size_t Target(std::size_t edge) const noexcept { return targets[edge]; }
    const W &EdgeWeight(std::size_t edge) const noexcept { return weights[edge]; }

    std::size_t OutDegree(std::size_t vertex) const
    {
        CheckVertex(vertex, "Graph::OutDegree");
        return offsets[vertex + 1] - offsets[vertex];
    }

    template <typename Visitor>
    void ForEachOutEdge(std::size_t vertex, Visitor &&visit) const
    {
        CheckVertex(vertex, "Graph::ForEachOutEdge");
        std::size_t end = offsets[vertex + 1];
        for (std::size_t edge = offsets[vertex]; edge < end; ++edge)
            visit(targets[edge], weights[edge]);
    }
};

template <Weight W>
class GraphBuilder
{
private:
    struct Edge
    {
        std::size_t from = 0;
        std::size_t to = 0;
        W weight = WeightTraits<W>::Zero();
    };

    std::size_t vertexCount = 0;
    ArraySequence<Edge> edges;

    void CheckVertex(std::size_t vertex, const char *context) const
    {
        if (vertex >= vertexCount)
            throw IndexOutOfRange(vertex, vertexCount, context);
    }

public:
    std::size_t AddVertex() { return vertexCount++; }

    void AddVertices(std::size_t count) { vertexCount += count; }

    void AddEdge(std::size_t from, std::size_t to, W weight)
    {
        CheckVertex(from, "GraphBuilder::AddEdge");
        CheckVertex(to, "GraphBuilder::AddEdge");
        if (weight < WeightTraits<W>::Zero())
            throw InvalidArgument("GraphBuilder::AddEdge: отрицательный вес ребра");
        edges.Append(Edge{from, to, std::move(weight)});
    }

    void AddTwoWayEdge(std::size_t a, std::size_t b, W weight)
    {
        AddEdge(a, b, weight);
        AddEdge(b, a, std::move(weight));
    }

    void ReserveEdges(std::size_t count) { edges.Reserve(count); }

    std::size_t VertexCount() const noexcept { return vertexCount; }
    std::size_t EdgeCount() const noexcept { return edges.GetLength(); }

    Graph<W> Build() const
    {
        Graph<W> graph;
        graph.offsets = ArraySequence<std::size_t>(vertexCount + 1, 0);
        std::size_t edgeCount = edges.GetLength();
        for (std::size_t i = 0; i < edgeCount; ++i)
            ++graph.offsets[edges[i].from + 1];
        for (std::size_t v = 0; v < vertexCount; ++v)
            graph.offsets[v + 1] += graph.offsets[v];
        graph.targets = ArraySequence<std::size_t>(edgeCount);
        graph.weights = ArraySequence<W>(edgeCount);
        ArraySequence<std::size_t> cursor(graph.offsets.begin(), vertexCount + 1);
        for (std::size_t i = 0; i < edgeCount; ++i)
        {
            std::size_t slot = cursor[edges[i].from]++;
            graph.targets[slot] = edges[i].to;
            graph.weights[slot] = edges[i].weight;
        }
        return graph;
    }
};
