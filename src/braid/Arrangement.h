#pragma once

#include "Constants.h"

#include <array>
#include <cstdint>

namespace braid
{

class Crossing;
class Word;

class Arrangement
{
  public:
    Arrangement();

    void apply(const Crossing& crossing);
    void apply(const Word& word);

    int order() const;

    bool operator==(const Arrangement& rhs) const;

  private:
    using ArrangementArray = std::array<uint8_t, kMaxStrands>;
    ArrangementArray arrangement_;
};

} // namespace braid
