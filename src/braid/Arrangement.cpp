#include "Arrangement.h"

#include "Constants.h"
#include "Crossing.h"
#include "Word.h"

#include <cassert>
#include <cstddef>
#include <numeric>
#include <utility>

namespace braid
{

Arrangement::Arrangement()
{
    for (int strand = 0; strand < kMaxStrands; ++strand)
    {
        arrangement_[strand] = strand;
    }
}

void Arrangement::apply(const Crossing& crossing)
{
    assert(crossing.index() > 0);

    std::swap(arrangement_[crossing.index()], arrangement_[crossing.index() - 1]);
}

void Arrangement::apply(const Word& word)
{
    for (const Crossing& crossing : word.crossings())
    {
        apply(crossing);
    }
}

int Arrangement::order() const
{
    int order{1};
    ArrangementArray seen{};
    for (std::size_t i = 0; i < arrangement_.size(); ++i)
    {
        if (seen[i])
        {
            continue;
        }

        seen[i] = 1;

        int cycleOrder{1};
        uint8_t j{arrangement_[i]};
        while (!seen[j])
        {
            seen[j] = 1;
            ++cycleOrder;
            j = arrangement_[j];
        }

        order = std::lcm(order, cycleOrder);
    }

    return order;
}

bool Arrangement::operator==(const Arrangement& rhs) const
{
    return arrangement_ == rhs.arrangement_;
}

} // namespace braid
