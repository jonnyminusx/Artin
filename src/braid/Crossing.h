#pragma once

#include <cmath> // IWYU pragma: keep
#include <cstdint>
#include <cstdlib>
#include <ostream>

namespace braid
{

class Crossing
{
  public:
    Crossing() = default;

    Crossing(const int8_t crossing) : index_(std::abs(crossing)), isInverse_(crossing < 0)
    {
    }

    uint8_t index() const { return index_; }
    int8_t sign() const { return isInverse_ ? -1 : 1; }
    void invert() { isInverse_ = !isInverse_; }

    bool operator==(const Crossing&) const = default;

  private:
    uint8_t index_ = 1;
    bool isInverse_ = false;
};

inline std::ostream& operator<<(std::ostream& out, const Crossing& crossing)
{
    return out << static_cast<int>(crossing.index()) * crossing.sign();
}

} // namespace braid
