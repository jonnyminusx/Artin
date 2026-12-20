#pragma once

#include "Constants.h"
#include "Crossing.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>

namespace braid
{

class Arrangement;

class Word
{
  public:
    using Crossings = std::span<Crossing>;
    using ConstCrossings = std::span<const Crossing>;

    explicit Word() = default;
    explicit Word(ConstCrossings crossings) noexcept;

    Crossings crossings() noexcept;
    ConstCrossings crossings() const noexcept;
    std::size_t length() const noexcept;

    void invert() noexcept;
    void reverse() noexcept;
    void freelyReduce() noexcept;
    void removeHandles() noexcept;
    bool append(const Crossing& crossing) noexcept;
    bool append(const ConstCrossings& crossings) noexcept;
    bool append(const Word& word) noexcept;

    int writhe() const noexcept;
    bool isPure() const noexcept;
    bool isIdentity() const noexcept;
    Word inverse() const noexcept;
    Arrangement permutation() const noexcept;

    Word operator+(const Word& rhs) const noexcept;

    static std::optional<Word> halfTwist(std::size_t nStrands) noexcept;

  private:
    using CrossingsArray = std::array<Crossing, kMaxLength>;

    CrossingsArray crossings_{};
    std::size_t length_{0};
};

} // namespace braid