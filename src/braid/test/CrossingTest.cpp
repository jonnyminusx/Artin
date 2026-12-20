#include <doctest/doctest.h>

#include "braid/Crossing.h"

#include <cstdint>

namespace braid
{

TEST_CASE("Construct Crossing and invert it")
{
    struct CrossingConstructionCase
    {
        Crossing crossing;
        uint8_t expectedIndex;
        int8_t expectedSign;
    };

    const auto testCase = GENERATE(
        CrossingConstructionCase{Crossing{0}, 0, 1},
        CrossingConstructionCase{Crossing{1}, 1, 1},
        CrossingConstructionCase{Crossing{2}, 2, 1},
        CrossingConstructionCase{Crossing{3}, 3, 1},
        CrossingConstructionCase{Crossing{4}, 4, 1},
        CrossingConstructionCase{Crossing{5}, 5, 1},
        CrossingConstructionCase{Crossing{6}, 6, 1},
        CrossingConstructionCase{Crossing{7}, 7, 1},
        CrossingConstructionCase{Crossing{8}, 8, 1},
        CrossingConstructionCase{Crossing{-1}, 1, -1},
        CrossingConstructionCase{Crossing{-2}, 2, -1},
        CrossingConstructionCase{Crossing{-3}, 3, -1},
        CrossingConstructionCase{Crossing{-4}, 4, -1},
        CrossingConstructionCase{Crossing{-5}, 5, -1},
        CrossingConstructionCase{Crossing{-6}, 6, -1},
        CrossingConstructionCase{Crossing{-7}, 7, -1},
        CrossingConstructionCase{Crossing{-8}, 8, -1}
    );

    Crossing testCrossing{testCase.crossing};

    CHECK(testCrossing.index() == testCase.expectedIndex);
    CHECK(testCrossing.sign() == testCase.expectedSign);

    testCrossing.invert();

    CHECK(testCrossing.index() == testCase.expectedIndex);
    CHECK(testCrossing.sign() == -testCase.expectedSign);
}

} // namespace braid
