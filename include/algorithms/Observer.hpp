#pragma once
#include "../core/ArraySequence.hpp"
#include <cstddef>

template <typename O, typename W>
concept SearchObserver = requires(O observer, std::size_t vertex, const W &weight) {
    observer.OnSettle(vertex, vertex, weight);
    observer.OnRelax(vertex, vertex, weight);
};

struct NullObserver
{
    template <typename W>
    void OnSettle(std::size_t, std::size_t, const W &) noexcept {}

    template <typename W>
    void OnRelax(std::size_t, std::size_t, const W &) noexcept {}
};

enum class SearchEventKind
{
    Settle,
    Relax
};

template <typename W>
struct SearchEvent
{
    SearchEventKind kind = SearchEventKind::Settle;
    std::size_t vertex = 0;
    std::size_t from = 0;
    W distance{};
};

template <typename W>
class RecordingObserver
{
private:
    ArraySequence<SearchEvent<W>> events;

public:
    void OnSettle(std::size_t vertex, std::size_t parent, const W &distance)
    {
        events.Append(SearchEvent<W>{SearchEventKind::Settle, vertex, parent, distance});
    }

    void OnRelax(std::size_t from, std::size_t to, const W &distance)
    {
        events.Append(SearchEvent<W>{SearchEventKind::Relax, to, from, distance});
    }

    const ArraySequence<SearchEvent<W>> &Events() const noexcept { return events; }
    void Clear() noexcept { events.Clear(); }
};
