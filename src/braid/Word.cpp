#include "Word.h"

#include "Arrangement.h"
#include "Constants.h"
#include "Crossing.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace braid
{

Word::Word(const ConstCrossings crossings) noexcept
{
    assert(crossings.size() <= kMaxLength && "Construction exceeded maximum length of crossings array. Silently truncating.");

    const std::size_t effectiveLength{std::min(kMaxLength, crossings.size())};
    std::copy_n(crossings.begin(), effectiveLength, crossings_.begin());
    length_ = effectiveLength;
}

Word::Crossings Word::crossings() noexcept
{
    return {crossings_.data(), length_};
}

Word::ConstCrossings Word::crossings() const noexcept
{
    return {crossings_.data(), length_};
}

std::size_t Word::length() const noexcept
{
    return length_;
}

int Word::writhe() const noexcept
{
    int w{0};
    for (const Crossing& crossing : crossings())
    {
        w += crossing.sign();
    }
    return w;
}

bool Word::isPure() const noexcept
{
    return permutation() == Arrangement{};
}

bool Word::isIdentity() const noexcept
{
    Word copy{*this};
    copy.removeHandles();
    return copy.length() == 0;
}

void Word::invert() noexcept
{
    Word inverted(*this);
    inverted.reverse();

    for (Crossing& crossing : inverted.crossings())
    {
        crossing.invert();
    }

    std::swap(*this, inverted);
}

void Word::reverse() noexcept
{
    std::reverse(crossings_.begin(), crossings_.begin() + length_);
}

void Word::freelyReduce() noexcept
{
    for (std::size_t i = 1; i < length_; ++i)
    {
        // Find the first two elements of the for s_i^d * s_i^-d where d is 1 or -1.
        // These can be freely cancelled.
        const Crossing previous{crossings_[i - 1]};
        const Crossing current{crossings_[i]};
        if (previous.index() == current.index() &&
            previous.sign() != current.sign())
        {
            std::copy(crossings_.begin() + i + 1, crossings_.begin() + length_, crossings_.begin() + i - 1);
            length_ -= 2;
            i = (i > 1) ? i - 2 : 0;
        }
    }
}

void Word::removeHandles() noexcept
{
    // TODO
}

bool Word::append(const Crossing& crossing) noexcept
{
    if (length_ + 1 > kMaxLength)
    {
        return false;
    }

    crossings_[length_++] = crossing;
    return true;
}

bool Word::append(const ConstCrossings& crossings) noexcept
{
    bool success{true};
    for (const auto& crossing : crossings)
    {
        if (!append(crossing))
        {
            success = false;
        }
    }

    return success;
}

bool Word::append(const Word& word) noexcept
{
    return append(word.crossings());
}

Arrangement Word::permutation() const noexcept
{
    Arrangement arrangement;
    arrangement.apply(*this);
    return arrangement;
}

Word Word::inverse() const noexcept
{
    Word inverseWord(*this);
    inverseWord.invert();
    return inverseWord;
}

Word Word::operator+(const Word& rhs) const noexcept
{
    Word result{*this};
    result.append(rhs);
    return result;
}

std::optional<Word> Word::halfTwist(const std::size_t nStrands) noexcept
{
    if (nStrands < 1 || nStrands > kMaxStrands)
    {
        return std::nullopt;
    }

    Word halfTwist;
    for (std::size_t i = 1; i < nStrands; ++i)
    {
        for (std::size_t j = i; j > 0; --j)
        {
            halfTwist.append({static_cast<int8_t>(j)});
        }
    }

    return halfTwist;
}

} // namespace braid
