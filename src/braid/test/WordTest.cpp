#include <doctest/doctest.h>

#include "braid/Arrangement.h"
#include "braid/Constants.h"
#include "braid/Crossing.h"
#include "braid/Word.h"

#include <cstddef>
#include <optional>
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

std::vector<Crossing> halfTwist(const std::size_t nStrands)
{
    Word word{Word::halfTwist(nStrands).value_or(Word{})};
    return std::vector<Crossing>(word.crossings().begin(), word.crossings().end());
}

std::vector<Crossing> fullTwist(const std::size_t nStrands)
{
    Word word{Word::halfTwist(nStrands).value_or(Word{})};
    word.append(word);
    return std::vector<Crossing>(word.crossings().begin(), word.crossings().end());
}

Arrangement createHalfTwistArrangement(const std::size_t nStrands)
{
    Arrangement::Array array{};

    for (std::size_t strandId = 0; strandId < kMaxStrands; ++strandId)
    {
        array[strandId] = strandId < nStrands ? nStrands - strandId - 1
                                              : strandId;
    }

    return Arrangement(array);
}

} // namespace

TEST_CASE("Constructing maximum length word")
{
    std::vector<Crossing> crossings(kMaxLength, Crossing(1));

    CHECK(Word(crossings).length() == kMaxLength);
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

TEST_CASE("Appending a crossing to a word")
{
    struct AppendCase
    {
        std::vector<Crossing> crossings;
        Crossing additionalCrossing;
        std::vector<Crossing> expectedCrossings;
    };

    const auto testCase = GENERATE(
        AppendCase{{}, {1}, {1}},
        AppendCase{{1}, {-1}, {1, -1}},
        AppendCase{{1, 2, 3, 4}, {5}, {1, 2, 3, 4, 5}}
    );

    Word testWord{testCase.crossings};
    testWord.append(testCase.additionalCrossing);

    CAPTURE(testWord.crossings());
    CAPTURE(testCase.additionalCrossing);
    CHECK(naiveWordEquality(testWord, testCase.expectedCrossings));
}

TEST_CASE("Appending over the word length limit")
{
    Word word;
    Crossing crossing(1);

    // Append until we reach the maximum word length.
    // Verify length at each step.
    std::size_t expectedLength{0};
    for (std::size_t i = 0; i < kMaxLength; ++i)
    {
        CHECK(word.append(crossing) == true);
        CHECK(word.length() == ++expectedLength);
    }

    // Append one more to observe that nothing is added.
    CHECK(word.append(crossing) == false);
    CHECK(word.length() == expectedLength);
}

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

TEST_CASE("Checking permutation and writhe of braid relations")
{
    const Word s1s2s1{std::vector<Crossing>{1, 2, 1}};
    const Word s2s1s2{std::vector<Crossing>{2, 1, 2}};
    const Word s1s3{std::vector<Crossing>{1, 3}};
    const Word s3s1{std::vector<Crossing>{3, 1}};

    CHECK(s1s2s1.writhe() == s2s1s2.writhe());
    CHECK(s1s2s1.permutation() == s2s1s2.permutation());

    CHECK(s1s3.writhe() == s3s1.writhe());
    CHECK(s1s3.permutation() == s3s1.permutation());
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

TEST_CASE("Calculating permutation")
{
    struct PermutationCase
    {
        std::vector<Crossing> crossings;
        Arrangement expectedPermutation;
    };

    const auto testCase = GENERATE(
        PermutationCase{{}, {{0, 1, 2, 3, 4, 5, 6, 7}}},
        PermutationCase{{1}, {{1, 0, 2, 3, 4, 5, 6, 7}}},
        PermutationCase{{2}, {{0, 2, 1, 3, 4, 5, 6, 7}}},
        PermutationCase{{3}, {{0, 1, 3, 2, 4, 5, 6, 7}}},
        PermutationCase{{4}, {{0, 1, 2, 4, 3, 5, 6, 7}}},
        PermutationCase{{5}, {{0, 1, 2, 3, 5, 4, 6, 7}}},
        PermutationCase{{6}, {{0, 1, 2, 3, 4, 6, 5, 7}}},
        PermutationCase{{7}, {{0, 1, 2, 3, 4, 5, 7, 6}}},
        PermutationCase{{1, -1}, {{0, 1, 2, 3, 4, 5, 6, 7}}},
        PermutationCase{{1, 3, -1, -3}, {{0, 1, 2, 3, 4, 5, 6, 7}}},
        PermutationCase{{3, 4, 3}, {{0, 1, 4, 3, 2, 5, 6, 7}}}
    );

    const Word testWord{testCase.crossings};
    CAPTURE(testWord.crossings());
    CHECK(testWord.permutation() == testCase.expectedPermutation);
}

TEST_CASE("Checking half twist permutation reverses then full twist returns to identity")
{
    for (std::size_t n = 1; n <= kMaxStrands; ++n)
    {
        CAPTURE(n);

        const Arrangement pureArrangement;
        const Arrangement halfTwistArrangement{createHalfTwistArrangement(n)};

        const auto halfTwistWordOpt{Word::halfTwist(n)};
        const Word halfTwistWord{halfTwistWordOpt.value_or(Word{})};
        CHECK(halfTwistWordOpt.has_value());

        Word testWord{halfTwistWord};

        CHECK(testWord.length() == (n * (n - 1)) / 2);
        CHECK(testWord.permutation() == halfTwistArrangement);

        // Half twist squared --> full twist.
        testWord.append(halfTwistWord.crossings());

        CHECK(testWord.permutation() == pureArrangement);
        CHECK(testWord.writhe() == n * (n - 1));
    }
}

TEST_CASE("Generating half twist")
{
    struct HalfTwistCase
    {
        std::size_t nStrands;
        std::optional<std::vector<Crossing>> expectedWord;
    };

    const auto testCase = GENERATE(
        HalfTwistCase{kMaxStrands + 1, std::nullopt},
        HalfTwistCase{0, std::nullopt},
        HalfTwistCase{1, {{}}},
        HalfTwistCase{2, {{1}}},
        HalfTwistCase{3, {{1, 2, 1}}},
        HalfTwistCase{4, {{1, 2, 1, 3, 2, 1}}},
        HalfTwistCase{5, {{1, 2, 1, 3, 2, 1, 4, 3, 2, 1}}},
        HalfTwistCase{6, {{1, 2, 1, 3, 2, 1, 4, 3, 2, 1, 5, 4, 3, 2, 1}}},
        HalfTwistCase{7, {{1, 2, 1, 3, 2, 1, 4, 3, 2, 1, 5, 4, 3, 2, 1, 6, 5, 4, 3, 2, 1}}},
        HalfTwistCase{8, {{1, 2, 1, 3, 2, 1, 4, 3, 2, 1, 5, 4, 3, 2, 1, 6, 5, 4, 3, 2, 1, 7, 6, 5, 4, 3, 2, 1}}}
    );

    const auto halfTwist{Word::halfTwist(testCase.nStrands)};
    CHECK(halfTwist.has_value() == testCase.expectedWord.has_value());

    if (testCase.expectedWord.has_value() && halfTwist.has_value())
    {
        CHECK(naiveWordEquality(halfTwist.value(), testCase.expectedWord.value()));
    }
}

TEST_CASE("Appending the inverse and freely reducing to the identity")
{
    struct InvertAppendCase
    {
        std::vector<Crossing> crossings;
    };

    const auto testCase = GENERATE(
        InvertAppendCase{{}},
        InvertAppendCase{{1}},
        InvertAppendCase{{1, 2, 1}},
        InvertAppendCase{{2, 1, 2}},
        InvertAppendCase{{1, 3}},
        InvertAppendCase{{3, 1}},
        InvertAppendCase{halfTwist(8)},
        InvertAppendCase{fullTwist(8)}
    );

    Word testWord{testCase.crossings};
    const Word inverseTestWord{testWord.inverse()};
    CAPTURE(testWord.crossings());

    testWord.append(inverseTestWord.crossings());
    testWord.freelyReduce();

    CHECK(testWord.length() == 0);
    CHECK(testWord.isPure());
}

} // namespace braid
