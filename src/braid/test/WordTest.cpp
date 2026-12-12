#include <doctest/doctest.h>

#include "braid/Crossing.h"
#include "braid/Word.h"

#include <vector>

namespace braid
{

namespace
{

bool naiveWordEquality(const Word& word, const std::vector<Crossing>& expected)
{
    if (word.length() != expected.size())
    {
        return false;
    }

    const Word::ConstCrossings crossings{word.crossings()};
    const std::vector<Crossing> crossingsVector(crossings.begin(), crossings.end());

    return crossingsVector == expected;
}

} // namespace

TEST_CASE("Calculating writhe of a word")
{
    struct WritheCase
    {
        std::vector<Crossing> crossings;
        int expected_writhe;
    };

    const auto testCase = GENERATE(
        WritheCase{{1}, 1},
        WritheCase{{-1}, -1},
        WritheCase{{-1, 2}, 0},
        WritheCase{{1, -2}, 0},
        WritheCase{{{1}, {2}}, 2},
        WritheCase{{{-1}, {-2}}, -2}
    );

    const Word testWord{testCase.crossings};
    CAPTURE(testWord.crossings());
    CHECK(testWord.writhe() == testCase.expected_writhe);
}

TEST_CASE("Calculating if word is pure, i.e. every strand returns to its original position")
{
    struct PurityCase
    {
        std::vector<Crossing> crossings;
        bool isPure;
    };

    const auto testCase = GENERATE(
        PurityCase{{1}, false},
        PurityCase{{1, 1}, true},
        PurityCase{{1, -1}, true},
        PurityCase{{1, 2, 1}, false},
        PurityCase{{1, 1, 2, -2, 3}, false},
        PurityCase{{1, 1, 2, -2, 3, 3}, true}
    );

    const Word testWord{testCase.crossings};
    CAPTURE(testWord.crossings());
    CHECK(testWord.isPure() == testCase.isPure);
}

TEST_CASE("Calculating inverse of a word")
{
    struct InverseCase
    {
        std::vector<Crossing> crossings;
        std::vector<Crossing> expected;
    };

    const auto testCase = GENERATE(
        InverseCase{{1}, {-1}},
        InverseCase{{-1}, {1}},
        InverseCase{{1, 2}, {-2, -1}},
        InverseCase{{1, 2, -1}, {1, -2, -1}},
        InverseCase{{1, 2, 3, 4, 5}, {-5, -4, -3, -2, -1}},
        InverseCase{{1, -2, 3, -4, -3, 2, -1}, {1, -2, 3, 4, -3, 2, -1}}
    );

    Word testWord{testCase.crossings};
    testWord.invert();

    CAPTURE(testWord.crossings());
    CHECK(naiveWordEquality(testWord, testCase.expected));
}

TEST_CASE("Calculating free reduction of a word")
{
    struct FreeReductionCase
    {
        std::vector<Crossing> crossings;
        std::vector<Crossing> expected;
    };

    const auto testCase = GENERATE(
        FreeReductionCase{{}, {}},
        FreeReductionCase{{1}, {1}},
        FreeReductionCase{{1, -1}, {}},
        FreeReductionCase{{-1, 1}, {}},
        FreeReductionCase{{-1, -1}, {-1, -1}},
        FreeReductionCase{{1, 1}, {1, 1}},
        FreeReductionCase{{2, -1}, {2, -1}},
        FreeReductionCase{{-2, 1}, {-2, 1}},
        FreeReductionCase{{1, 2, 3, 4, 5, -5, -4, -3, -2, -1}, {}},
        FreeReductionCase{{1, 2, 3, 4, 5, -5, -4, -3, 2, -1}, {1, 2, 2, -1}}
    );

    Word testWord{testCase.crossings};
    testWord.freelyReduce();

    CAPTURE(testWord.crossings());
    CHECK(naiveWordEquality(testWord, testCase.expected));
}

} // namespace braid
