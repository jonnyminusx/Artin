#pragma once

#include "Constants.h"

#include <array>
#include <cstdint>
#include <ostream>

namespace braid
{

class Crossing;
class Word;

class Arrangement
{
  public:
    using Array = std::array<uint8_t, kMaxStrands>;

    Arrangement(Array arrangement) noexcept;
    Arrangement() noexcept;

    bool apply(const Crossing& crossing) noexcept;
    bool apply(const Word& word) noexcept;

    bool isValid() const noexcept;
    int order() const noexcept;

    bool operator==(const Arrangement& rhs) const noexcept;

    friend std::ostream& operator<<(std::ostream& os, const Arrangement& arrangement);

  private:
    Array arrangement_{};
};

} // namespace braid
