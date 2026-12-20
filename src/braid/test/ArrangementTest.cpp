#include <doctest/doctest.h>

#include "braid/Arrangement.h"
#include "braid/Constants.h"
#include "braid/Crossing.h"
#include "braid/Word.h"

#include <optional>
#include <string>
#include <vector>

namespace braid
{

TEST_CASE("Constructing bad Arrangements results in pure arrangement")
{
    struct ConstructorCase
    {
        Arrangement::Array array;
    };

    const auto testCase = GENERATE(
        ConstructorCase{Arrangement::Array{}},
        ConstructorCase{Arrangement::Array{1, 1, 1, 1, 1, 1, 1, 1}},
        ConstructorCase{Arrangement::Array{100, 100, 100, 100, 100, 100, 100, 100}},
        ConstructorCase{Arrangement::Array{1, 2, 3, 4, 5, 6, 7, 8}},
        ConstructorCase{Arrangement::Array{0, 1, 2, 3, 4, 5, 6, 6}}
    );

    CAPTURE(testCase.array);
    CHECK(Arrangement(testCase.array) == Arrangement{});
}

TEST_CASE("Applying Crossing to Arrangement")
{
    struct ApplyCrossingCase
    {
        Arrangement initialArrangement;
        Crossing crossing;
        Arrangement expectedArrangement;
    };

    const auto testCase = GENERATE(
        ApplyCrossingCase{Arrangement{}, Crossing{0}, Arrangement{}},
        ApplyCrossingCase{Arrangement{}, Crossing{1}, Arrangement{{1, 0, 2, 3, 4, 5, 6, 7}}},
        ApplyCrossingCase{Arrangement{}, Crossing{2}, Arrangement{{0, 2, 1, 3, 4, 5, 6, 7}}},
        ApplyCrossingCase{Arrangement{}, Crossing{3}, Arrangement{{0, 1, 3, 2, 4, 5, 6, 7}}},
        ApplyCrossingCase{Arrangement{}, Crossing{4}, Arrangement{{0, 1, 2, 4, 3, 5, 6, 7}}},
        ApplyCrossingCase{Arrangement{}, Crossing{5}, Arrangement{{0, 1, 2, 3, 5, 4, 6, 7}}},
        ApplyCrossingCase{Arrangement{}, Crossing{6}, Arrangement{{0, 1, 2, 3, 4, 6, 5, 7}}},
        ApplyCrossingCase{Arrangement{}, Crossing{7}, Arrangement{{0, 1, 2, 3, 4, 5, 7, 6}}},
        ApplyCrossingCase{Arrangement{}, Crossing{8}, Arrangement{}}
    );

    CAPTURE(testCase.initialArrangement);
    CAPTURE(testCase.crossing);

    Arrangement testArrangement{testCase.initialArrangement};
    const bool appliedSuccesfully{testArrangement.apply(testCase.crossing)};
    const bool expectedToApplySuccesfully{testCase.expectedArrangement != Arrangement{}};

    CHECK(appliedSuccesfully == expectedToApplySuccesfully);
    CHECK(testArrangement == testCase.expectedArrangement);
}

TEST_CASE("Applying Word to Arrangement")
{
    struct ApplyWordCase
    {
        Arrangement initialArrangement;
        std::vector<Crossing> crossings;
        Arrangement expectedArrangement;
    };

    const auto testCase = GENERATE(
        ApplyWordCase{Arrangement{}, {{0}}, Arrangement{}},
        ApplyWordCase{Arrangement{}, {{1}}, Arrangement{{1, 0, 2, 3, 4, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {{2}}, Arrangement{{0, 2, 1, 3, 4, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {{3}}, Arrangement{{0, 1, 3, 2, 4, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {{4}}, Arrangement{{0, 1, 2, 4, 3, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {{5}}, Arrangement{{0, 1, 2, 3, 5, 4, 6, 7}}},
        ApplyWordCase{Arrangement{}, {{6}}, Arrangement{{0, 1, 2, 3, 4, 6, 5, 7}}},
        ApplyWordCase{Arrangement{}, {{7}}, Arrangement{{0, 1, 2, 3, 4, 5, 7, 6}}},
        ApplyWordCase{Arrangement{}, {{8}}, Arrangement{}},
        ApplyWordCase{Arrangement{}, {1, 2, 1}, Arrangement{{2, 1, 0, 3, 4, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {2, 1, 2}, Arrangement{{2, 1, 0, 3, 4, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {4, 6}, Arrangement{{0, 1, 2, 4, 3, 6, 5, 7}}},
        ApplyWordCase{Arrangement{}, {6, 4}, Arrangement{{0, 1, 2, 4, 3, 6, 5, 7}}},
        ApplyWordCase{Arrangement{}, {-1, 1}, Arrangement{{0, 1, 2, 3, 4, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {1, -1}, Arrangement{{0, 1, 2, 3, 4, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {-2, 2}, Arrangement{{0, 1, 2, 3, 4, 5, 6, 7}}},
        ApplyWordCase{Arrangement{}, {2, -2}, Arrangement{{0, 1, 2, 3, 4, 5, 6, 7}}}
    );

    const Word wordToApply{testCase.crossings};

    CAPTURE(testCase.initialArrangement);
    CAPTURE(wordToApply.crossings());

    Arrangement testArrangement{testCase.initialArrangement};
    testArrangement.apply(wordToApply);

    CHECK(testArrangement == testCase.expectedArrangement);
}

TEST_CASE("Applying half twist and full twist to Arrangement")
{
    const Word halfTwist{Word::halfTwist(kMaxStrands).value_or(Word{})};
    const Word fullTwist{halfTwist + halfTwist};
    const Arrangement halfTwistArrangement{{7, 6, 5, 4, 3, 2, 1, 0}};
    const Arrangement pureArrangement{};

    Arrangement arrangement{};

    CHECK(arrangement.apply(halfTwist));
    CHECK(arrangement == halfTwistArrangement);

    CHECK(arrangement.apply(halfTwist));
    CHECK(arrangement == pureArrangement);

    CHECK(arrangement.apply(fullTwist));
    CHECK(arrangement == pureArrangement);
}

TEST_CASE("Calculating order of Arrangement")
{
    struct OrderCase
    {
        Arrangement arrangement;
        int order;
        std::string description;
    };

    const auto testCase = GENERATE(
        OrderCase{{}, 1, "Identity permutation"},
        OrderCase{{{7, 6, 5, 4, 3, 2, 1, 0}}, 2, "Half twist permutation"},
        OrderCase{{{1, 0, 2, 3, 4, 5, 6, 7}}, 2, "Single 2-cycle"},
        OrderCase{{{1, 2, 0, 3, 4, 5, 6, 7}}, 3, "Single 3-cycle"},
        OrderCase{{{1, 2, 3, 0, 4, 5, 6, 7}}, 4, "Single 4-cycle"},
        OrderCase{{{1, 2, 3, 4, 0, 5, 6, 7}}, 5, "Single 5-cycle"},
        OrderCase{{{1, 2, 3, 4, 5, 0, 6, 7}}, 6, "Single 6-cycle"},
        OrderCase{{{1, 2, 3, 4, 5, 6, 0, 7}}, 7, "Single 7-cycle"},
        OrderCase{{{1, 2, 3, 4, 5, 6, 7, 0}}, 8, "Single 8-cycle"},
        OrderCase{{{1, 0, 3, 2, 4, 5, 6, 7}}, 2, "Two disjoint 2-cycles"},
        OrderCase{{{1, 2, 0, 4, 3, 5, 6, 7}}, 6, "3-cycle + 2-cycle. order = lcm(3, 2) = 6"},
        OrderCase{{{1, 2, 3, 0, 5, 4, 6, 7}}, 4, "4-cycle + 2-cycle. order = lcm(4, 2) = 4"},
        OrderCase{{{1, 2, 3, 0, 5, 6, 4, 7}}, 12, "4-cycle + 3-cycle. order = lcm(4, 3) = 12"},
        OrderCase{{{1, 2, 0, 4, 5, 6, 7, 3}}, 15, "5-cycle + 3-cycle. order = lcm(5, 3) = 15"},
        OrderCase{{{1, 2, 0, 4, 5, 3, 6, 7}}, 3, "Two disjoint 3-cycles"}
    );

    CAPTURE(testCase.description);
    CAPTURE(testCase.arrangement);
    CHECK(testCase.arrangement.order() == testCase.order);
}

} // namespace braid
