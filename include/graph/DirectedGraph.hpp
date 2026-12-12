#pragma once
#include "../core/ArraySequence.hpp"
#include "../core/DynamicArray.hpp"
#include "../core/exceptions.hpp"
#include "AdjacencyList.hpp"
#include "Graph.hpp"
#include "VertexId.hpp"
#include "Weight.hpp"
#include <cstddef>
#include <string>
#include <utility>

template <Weight W>
class DirectedGraph
{
private:
    struct VertexSlot
    {
        AdjacencyList<W> outgoing;
        AdjacencyList<W> incoming;
        bool alive = false;
    };

    DynamicArray<VertexSlot> slots;
    DynamicArray<std::size_t> freeIds;
    std::size_t vertexCount = 0;
    std::size_t edgeCount = 0;

    void CheckVertex(std::size_t vertex, const char *context) const
    {
        if (vertex >= slots.GetSize())
            throw IndexOutOfRange(vertex, slots.GetSize(), context);
        if (!slots[vertex].alive)
            throw InvalidArgument(std::string(context) + ": вершина " + std::to_string(vertex) + " удалена");
    }

    void CheckIndex(std::size_t vertex, const char *context) const
    {
        if (vertex >= slots.GetSize())
            throw IndexOutOfRange(vertex, slots.GetSize(), context);
    }

    static void CheckWeight(const W &weight, const char *context)
    {
        if (weight < WeightTraits<W>::Zero())
            throw InvalidArgument(std::string(context) + ": отрицательный вес ребра");
    }

public:
    using WeightType = W;

    std::size_t AddVertex()
    {
        std::size_t vertex;
        if (freeIds.GetSize() != 0)
        {
            vertex = freeIds[freeIds.GetSize() - 1];
            freeIds.PopBack();
        }
        else
        {
            vertex = slots.GetSize();
            slots.PushBack(VertexSlot{});
        }
        slots[vertex].alive = true;
        ++vertexCount;
        return vertex;
    }

    void ReserveVertices(std::size_t count) { slots.Reserve(count); }

    void RemoveVertex(std::size_t vertex)
    {
        CheckVertex(vertex, "DirectedGraph::RemoveVertex");
        VertexSlot &slot = slots[vertex];
        bool hasLoop = slot.outgoing.Contains(vertex);
        for (std::size_t i = 0; i < slot.incoming.GetCount(); ++i)
        {
            std::size_t neighbour = slot.incoming.NeighbourAt(i);
            if (neighbour != vertex)
                slots[neighbour].outgoing.Remove(vertex);
        }
        for (std::size_t i = 0; i < slot.outgoing.GetCount(); ++i)
        {
            std::size_t neighbour = slot.outgoing.NeighbourAt(i);
            if (neighbour != vertex)
                slots[neighbour].incoming.Remove(vertex);
        }
        edgeCount -= slot.outgoing.GetCount() + slot.incoming.GetCount() - (hasLoop ? 1 : 0);
        slot.outgoing.Clear();
        slot.incoming.Clear();
        slot.alive = false;
        freeIds.PushBack(vertex);
        --vertexCount;
    }

    void AddEdge(std::size_t from, std::size_t to, const W &weight)
    {
        CheckVertex(from, "DirectedGraph::AddEdge");
        CheckVertex(to, "DirectedGraph::AddEdge");
        CheckWeight(weight, "DirectedGraph::AddEdge");
        if (slots[from].outgoing.Contains(to))
            throw InvalidOperation("DirectedGraph::AddEdge: ребро уже существует");
        slots[from].outgoing.Add(to, weight);
        slots[to].incoming.Add(from, weight);
        ++edgeCount;
    }

    void AddTwoWayEdge(std::size_t a, std::size_t b, const W &weight)
    {
        AddEdge(a, b, weight);
        AddEdge(b, a, weight);
    }

    void SetWeight(std::size_t from, std::size_t to, const W &weight)
    {
        CheckVertex(from, "DirectedGraph::SetWeight");
        CheckVertex(to, "DirectedGraph::SetWeight");
        CheckWeight(weight, "DirectedGraph::SetWeight");
        slots[from].outgoing.SetWeight(to, weight);
        slots[to].incoming.SetWeight(from, weight);
    }

    void RemoveEdge(std::size_t from, std::size_t to)
    {
        CheckVertex(from, "DirectedGraph::RemoveEdge");
        CheckVertex(to, "DirectedGraph::RemoveEdge");
        slots[from].outgoing.Remove(to);
        slots[to].incoming.Remove(from);
        --edgeCount;
    }

    ArraySequence<std::size_t> Compact()
    {
        std::size_t bound = slots.GetSize();
        ArraySequence<std::size_t> newId(bound, NoVertex);
        std::size_t next = 0;
        for (std::size_t v = 0; v < bound; ++v)
            if (slots[v].alive)
                newId[v] = next++;
        DynamicArray<VertexSlot> packed;
        packed.Reserve(next);
        for (std::size_t v = 0; v < bound; ++v)
        {
            if (!slots[v].alive)
                continue;
            slots[v].outgoing.Renumber(newId);
            slots[v].incoming.Renumber(newId);
            packed.PushBack(std::move(slots[v]));
        }
        slots.Swap(packed);
        DynamicArray<std::size_t> noFree;
        freeIds.Swap(noFree);
        return newId;
    }

    bool ContainsVertex(std::size_t vertex) const noexcept
    {
        return vertex < slots.GetSize() && slots[vertex].alive;
    }

    bool ContainsEdge(std::size_t from, std::size_t to) const
    {
        return ContainsVertex(from) && ContainsVertex(to) && slots[from].outgoing.Contains(to);
    }

    W GetWeight(std::size_t from, std::size_t to) const
    {
        CheckVertex(from, "DirectedGraph::GetWeight");
        CheckVertex(to, "DirectedGraph::GetWeight");
        return slots[from].outgoing.WeightOf(to);
    }

    std::size_t OutDegree(std::size_t vertex) const
    {
        CheckVertex(vertex, "DirectedGraph::OutDegree");
        return slots[vertex].outgoing.GetCount();
    }

    std::size_t InDegree(std::size_t vertex) const
    {
        CheckVertex(vertex, "DirectedGraph::InDegree");
        return slots[vertex].incoming.GetCount();
    }

    std::size_t VertexCount() const noexcept { return vertexCount; }
    std::size_t EdgeCount() const noexcept { return edgeCount; }
    std::size_t IdBound() const noexcept { return slots.GetSize(); }
    std::size_t FreeIdCount() const noexcept { return freeIds.GetSize(); }

    template <typename Visitor>
    void ForEachOutEdge(std::size_t vertex, Visitor &&visit) const
    {
        CheckIndex(vertex, "DirectedGraph::ForEachOutEdge");
        const AdjacencyList<W> &edges = slots[vertex].outgoing;
        for (std::size_t i = 0; i < edges.GetCount(); ++i)
            visit(edges.NeighbourAt(i), edges.WeightAt(i));
    }

    template <typename Visitor>
    void ForEachInEdge(std::size_t vertex, Visitor &&visit) const
    {
        CheckIndex(vertex, "DirectedGraph::ForEachInEdge");
        const AdjacencyList<W> &edges = slots[vertex].incoming;
        for (std::size_t i = 0; i < edges.GetCount(); ++i)
            visit(edges.NeighbourAt(i), edges.WeightAt(i));
    }

    Graph<W> ToCompressed() const
    {
        GraphBuilder<W> builder;
        builder.AddVertices(slots.GetSize());
        builder.ReserveEdges(edgeCount);
        for (std::size_t v = 0; v < slots.GetSize(); ++v)
            ForEachOutEdge(v, [&](std::size_t target, const W &weight) { builder.AddEdge(v, target, weight); });
        return builder.Build();
    }
};
