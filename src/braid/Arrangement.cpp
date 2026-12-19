#include "Arrangement.h"

#include "Constants.h"
#include "Crossing.h"
#include "Word.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <numeric>
#include <utility>

namespace braid
{

namespace
{

void initialise(Arrangement::Array& arrangement) noexcept
{
    for (std::size_t strand = 0; strand < kMaxStrands; ++strand)
    {
        arrangement[strand] = strand;
    }
}

} // namespace

Arrangement::Arrangement() noexcept
{
    initialise(arrangement_);
}

Arrangement::Arrangement(Array arrangement) noexcept
    : arrangement_(std::move(arrangement))
{
    if (!isValid())
    {
        assert(!"Attempted to initialise an invalid arrangement. Reverting to pure permutation!");
        initialise(arrangement_);
    }
}

bool Arrangement::apply(const Crossing& crossing) noexcept
{
    if (crossing.index() >= kMaxStrands || crossing.index() == 0)
    {
        assert(!"Attempted to apply a crossing acting on strands beyond the upper limit!");
        return false;
    }

    std::swap(arrangement_[crossing.index()], arrangement_[crossing.index() - 1]);
    return true;
}

bool Arrangement::apply(const Word& word) noexcept
{
    for (const Crossing& crossing : word.crossings())
    {
        if (!apply(crossing))
        {
            return false;
        }
    }

    return true;
}

bool Arrangement::isValid() const noexcept
{
    // Check that every index appears exactly once.
    std::array<bool, kMaxStrands> seen{};
    for (const uint8_t strandId : arrangement_)
    {
        if (strandId >= kMaxStrands)
        {
            return false;
        }

        seen[strandId] = true;
    }

    return std::all_of(seen.begin(), seen.end(), [](bool value) { return value; });
}

int Arrangement::order() const noexcept
{
    int order{1};
    Array seen{};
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

bool Arrangement::operator==(const Arrangement& rhs) const noexcept
{
    return arrangement_ == rhs.arrangement_;
}

std::ostream& operator<<(std::ostream& os, const Arrangement& arrangement)
{
    os << '[';
    for (std::size_t strand = 0; strand < arrangement.arrangement_.size(); ++strand)
    {
        os << (strand > 0 ? ", " : "") << static_cast<unsigned int>(arrangement.arrangement_[strand]);
    }

    return os << ']';
}

} // namespace braid
