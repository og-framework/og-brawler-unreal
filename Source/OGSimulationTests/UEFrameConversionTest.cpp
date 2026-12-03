// SPDX-License-Identifier: MPL-2.0
#if WITH_LOW_LEVEL_TESTS

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <random>
#include <string>
#include <type_traits>
#include <vector>

#include "CoreMinimal.h"
#include "catch_amalgamated.hpp"
#include "OGSimulation/SimulationFrame.h"
#define OGSIMULATIONUNREAL_API
#include "OGSimulationUnreal/UEFrameConversion.h"
#include "OGSimulationUnreal/UEFrameConversion.cpp"
#include "OGSimulationUnreal/UEWorldAnchorConfig.h"
#include "glm/ext/matrix_transform.hpp"
#include "glm/geometric.hpp"
#include "glm/gtc/quaternion.hpp"

namespace ueFrameConversionTest
{
    struct UeCentimetresSimFrame
    {
        static constexpr glm::vec3 kForward = glm::vec3(1.f, 0.f, 0.f);
        static constexpr glm::vec3 kRight = glm::vec3(0.f, 1.f, 0.f);
        static constexpr glm::vec3 kUp = glm::vec3(0.f, 0.f, 1.f);
        static constexpr float kUeCentimetresPerUnit = 1.f;
    };

    using UeCentimetres = BasicUeFrame<UeCentimetresSimFrame>;
    using YMetres = BasicUeFrame<simFrame>;

    static_assert(std::is_same_v<YMetres, ueFrame>, "UEFrameConversion: the YMetres cases test the shipped ueFrame");
    static_assert(!UeCentimetres::kReflects, "UEFrameConversion: UE's own frame does not reflect");
    static_assert(YMetres::kReflects, "UEFrameConversion: og's right-handed Y-up frame reflects UE's left-handed Z-up frame");

    bool sameBits(float a, float b)
    {
        return std::bit_cast<uint32_t>(a) == std::bit_cast<uint32_t>(b);
    }

    bool sameBits(double a, double b)
    {
        return std::bit_cast<uint64_t>(a) == std::bit_cast<uint64_t>(b);
    }

    bool sameBits(const glm::vec3& a, const glm::vec3& b)
    {
        return sameBits(a.x, b.x) && sameBits(a.y, b.y) && sameBits(a.z, b.z);
    }

    bool sameBits(const glm::dvec3& a, const glm::dvec3& b)
    {
        return sameBits(a.x, b.x) && sameBits(a.y, b.y) && sameBits(a.z, b.z);
    }

    bool sameBits(const glm::quat& a, const glm::quat& b)
    {
        return sameBits(a.w, b.w) && sameBits(a.x, b.x) && sameBits(a.y, b.y) && sameBits(a.z, b.z);
    }

    bool sameBits(const FVector& a, const FVector& b)
    {
        return sameBits(a.X, b.X) && sameBits(a.Y, b.Y) && sameBits(a.Z, b.Z);
    }

    bool sameBits(const FQuat& a, const FQuat& b)
    {
        return sameBits(a.X, b.X) && sameBits(a.Y, b.Y) && sameBits(a.Z, b.Z) && sameBits(a.W, b.W);
    }

    bool sameBits(const glm::mat4& a, const glm::mat4& b)
    {
        for (glm::length_t column = 0; column < 4; ++column)
        {
            for (glm::length_t row = 0; row < 4; ++row)
            {
                if (!sameBits(a[column][row], b[column][row]))
                    return false;
            }
        }
        return true;
    }

    std::vector<float> edgeFloats()
    {
        return { 0.f, -0.f, 1.f, -1.f, 0.5f, 42.f, -96.f, 980.f, -980.f, 1.0e-4f, 3.19e-42f, -3.19e-42f, 1234.5678f,
            -98765.4321f, 0.01f, 0.42f, std::numeric_limits<float>::min(), std::numeric_limits<float>::max(),
            -std::numeric_limits<float>::max(), std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() };
    }

    std::vector<glm::vec3> seededVectors(uint32_t seed, size_t count, float range)
    {
        std::mt19937 generator(seed);
        std::uniform_real_distribution<float> distribution(-range, range);
        std::vector<glm::vec3> vectors;
        for (size_t i = 0; i < count; ++i)
            vectors.emplace_back(distribution(generator), distribution(generator), distribution(generator));
        return vectors;
    }

    std::vector<glm::vec3> edgeAndSeededVectors(uint32_t seed, size_t count, float range)
    {
        std::vector<glm::vec3> vectors;
        const std::vector<float> edges = edgeFloats();
        for (size_t i = 0; i + 2 < edges.size(); ++i)
            vectors.emplace_back(edges[i], edges[i + 1], edges[i + 2]);
        for (const glm::vec3& v : seededVectors(seed, count, range))
            vectors.push_back(v);
        return vectors;
    }

    FQuat roundedToFloats(const FQuat& q)
    {
        return FQuat(static_cast<float>(q.X), static_cast<float>(q.Y), static_cast<float>(q.Z), static_cast<float>(q.W));
    }

    std::vector<FQuat> seededRotations(uint32_t seed, size_t count)
    {
        std::mt19937 generator(seed);
        std::uniform_real_distribution<double> distribution(-1.0, 1.0);
        std::vector<FQuat> rotations = { FQuat::Identity, roundedToFloats(FQuat(FVector(0.0, 0.0, 1.0), 0.5)),
            roundedToFloats(FQuat(FVector(0.0, 1.0, 0.0), -1.25)), roundedToFloats(FQuat(FVector(1.0, 0.0, 0.0), 2.0)) };
        while (rotations.size() < count)
        {
            FQuat q(distribution(generator), distribution(generator), distribution(generator), distribution(generator));
            if (q.SizeSquared() < 1.0e-3)
                continue;
            q.Normalize();
            rotations.push_back(roundedToFloats(q));
        }
        return rotations;
    }

    FVector fromFloats(const glm::vec3& v)
    {
        return FVector(v.x, v.y, v.z);
    }

    glm::vec3 reference(const FVector& v)
    {
        glm::vec3 out;
        out.x = v.X;
        out.y = v.Y;
        out.z = v.Z;
        return out;
    }

    glm::mat4 referenceMatrix(const FTransform& transform)
    {
        const FVector translation = transform.GetTranslation();
        const FQuat rotation = transform.GetRotation();
        const FVector scale = transform.GetScale3D();
        glm::mat4 matrix = glm::translate(glm::mat4(1.0f), glm::vec3(translation.X, translation.Y, translation.Z));
        matrix *= glm::mat4_cast(glm::quat(rotation.W, rotation.X, rotation.Y, rotation.Z));
        return glm::scale(matrix, glm::vec3(scale.X, scale.Y, scale.Z));
    }

    template <class F>
    void checkRoundTrips()
    {
        for (const glm::vec3& og : edgeAndSeededVectors(7u, 2000u, 5000.f))
        {
            const FVector ue = F::vectorToUe(og);
            CHECK(sameBits(F::vectorToSim(ue), og));
            CHECK(sameBits(F::vectorToUe(F::vectorToSim(ue)), ue));
            CHECK(sameBits(F::directionToSim(F::directionToUe(og)), og));
            CHECK(sameBits(F::axialToSim(F::axialToUe(og)), og));
            CHECK(sameBits(F::torqueToSim(F::torqueToUe(og)), og));
            CHECK(sameBits(F::inertiaToSim(F::inertiaToUe(og)), og));
            CHECK(sameBits(F::halfExtentsToSim(F::halfExtentsToUe(og)), og));
            CHECK(sameBits(F::scaleToSim(F::scaleToUe(og)), og));
            CHECK(sameBits(F::lengthToSim(F::lengthToUe(og.x)), og.x));
            const glm::dvec3 simD = F::vectorToSimD(ue);
            CHECK(sameBits(glm::vec3(static_cast<float>(simD.x), static_cast<float>(simD.y), static_cast<float>(simD.z)), og));
        }
        for (const FQuat& ue : seededRotations(11u, 500u))
        {
            const glm::quat og = F::rotationToSim(ue);
            CHECK(sameBits(F::rotationToSim(F::rotationToUe(og)), og));
            CHECK(sameBits(F::rotationToUe(og), ue));
        }
    }

    template <class F>
    void checkQuaternionRule()
    {
        const std::vector<glm::vec3> directions = seededVectors(13u, 200u, 1.f);
        for (const FQuat& ue : seededRotations(17u, 200u))
        {
            const glm::quat og = F::rotationToSim(ue);
            for (const glm::vec3& direction : directions)
            {
                const FVector v = fromFloats(direction);
                const glm::vec3 rotatedThenMapped = F::directionToSim(ue.RotateVector(v));
                const glm::vec3 mappedThenRotated = og * F::directionToSim(v);
                CHECK(glm::length(rotatedThenMapped - mappedThenRotated) <= 1.0e-6f);
            }
        }
    }

    template <class F>
    void checkTransformRule()
    {
        const std::vector<glm::vec3> points = seededVectors(19u, 100u, 3000.f);
        const std::vector<FQuat> rotations = seededRotations(23u, 50u);
        for (size_t r = 0; r < rotations.size(); ++r)
        {
            const FVector translation = fromFloats(points[r]);
            const FTransform ue(rotations[r], translation);
            const glm::mat4 og = F::transformToSim(ue);
            for (const glm::vec3& point : points)
            {
                const FVector local = fromFloats(point);
                const glm::vec3 expected = F::vectorToSim(ue.TransformPosition(local));
                const glm::vec3 actual = glm::vec3(og * glm::vec4(F::vectorToSim(local), 1.f));
                CHECK(glm::length(expected - actual) <= 1.0e-6f * (1.f + glm::length(expected)) * 8.f);
            }
            const FTransform back = F::transformToUe(og);
            CHECK(back.GetTranslation().Equals(ue.GetTranslation(), 1.0e-3 * (1.0 + ue.GetTranslation().Size())));
            CHECK(back.GetRotation().Equals(ue.GetRotation(), 1.0e-5));
            CHECK(back.GetScale3D().Equals(FVector::OneVector, 1.0e-5));
        }
    }

    template <class F>
    void checkWindingRule()
    {
        const double s = 1.0 / F::kUeCentimetresPerUnit;
        const std::vector<glm::vec3> corners = seededVectors(29u, 300u, 400.f);
        for (bool mirrored : { false, true })
        {
            for (size_t i = 0; i + 2 < corners.size(); i += 3)
            {
                const FVector ue[3] = { fromFloats(corners[i]), fromFloats(corners[i + 1]), fromFloats(corners[i + 2]) };
                const FVector ueNormal = FVector::CrossProduct(ue[1] - ue[0], ue[2] - ue[0]);
                if (ueNormal.Size() < 1.0)
                    continue;
                const bool swap = F::reversesWinding(mirrored);
                const glm::dvec3 og[3] = { F::vectorToSimD(ue[0]), F::vectorToSimD(swap ? ue[2] : ue[1]),
                    F::vectorToSimD(swap ? ue[1] : ue[2]) };
                const glm::dvec3 ogNormal = glm::cross(og[1] - og[0], og[2] - og[0]);
                const glm::vec3 direction = F::directionToSim(ueNormal);
                const glm::dvec3 expected = glm::dvec3(direction) * (mirrored ? -1.0 : 1.0) * s * s;
                CHECK(glm::length(ogNormal - expected) <= 1.0e-6 * glm::length(expected));
            }
        }
    }
TEST_CASE("UEFrameConversion.UeCentimetresIsAComponentCopy", "[SimulationFrame][UEFrameConversion]")
{
    for (const glm::vec3& og : edgeAndSeededVectors(31u, 2000u, 5000.f))
    {
        const FVector ue = fromFloats(og);
        CHECK(sameBits(UeCentimetres::vectorToSim(ue), reference(ue)));
        CHECK(sameBits(UeCentimetres::directionToSim(ue), reference(ue)));
        CHECK(sameBits(UeCentimetres::axialToSim(ue), reference(ue)));
        CHECK(sameBits(UeCentimetres::torqueToSim(ue), reference(ue)));
        CHECK(sameBits(UeCentimetres::inertiaToSim(ue), reference(ue)));
        CHECK(sameBits(UeCentimetres::halfExtentsToSim(ue), reference(ue)));
        CHECK(sameBits(UeCentimetres::vectorToSimD(ue), glm::dvec3(ue.X, ue.Y, ue.Z)));
        CHECK(sameBits(UeCentimetres::vectorToUe(og), ue));
        CHECK(sameBits(UeCentimetres::directionToUe(og), ue));
        CHECK(sameBits(UeCentimetres::axialToUe(og), ue));
        CHECK(sameBits(UeCentimetres::torqueToUe(og), ue));
        CHECK(sameBits(UeCentimetres::inertiaToUe(og), ue));
        CHECK(sameBits(UeCentimetres::halfExtentsToUe(og), ue));
        CHECK(sameBits(UeCentimetres::lengthToSim(ue.X), og.x));
        CHECK(sameBits(UeCentimetres::lengthToUe(og.x), ue.X));
        CHECK(sameBits(ueNative::toGlm(ue), reference(ue)));
        CHECK(sameBits(ueNative::toFVector(og), ue));
    }
    for (const FQuat& ue : seededRotations(37u, 500u))
    {
        const glm::quat copy(static_cast<float>(ue.W), static_cast<float>(ue.X), static_cast<float>(ue.Y), static_cast<float>(ue.Z));
        CHECK(sameBits(UeCentimetres::rotationToSim(ue), copy));
        CHECK(sameBits(UeCentimetres::rotationToUe(copy), FQuat(copy.x, copy.y, copy.z, copy.w)));
        CHECK(sameBits(ueNative::toGlmQuat(ue), copy));
        const FTransform transform(ue, FVector(12.5, -340.25, 96.0));
        CHECK(UeCentimetres::transformToSim(transform) == referenceMatrix(transform));
        CHECK(sameBits(UeCentimetres::transformToSim(transform), ueNative::toGLMMat4(transform)));
        const FTransform back = UeCentimetres::transformToUe(UeCentimetres::transformToSim(transform));
        CHECK(sameBits(back.GetTranslation(), ueNative::toFTransform(UeCentimetres::transformToSim(transform)).GetTranslation()));
        CHECK(sameBits(back.GetRotation(), ueNative::toFTransform(UeCentimetres::transformToSim(transform)).GetRotation()));
    }
    CHECK(UeCentimetres::reversesWinding(true));
    CHECK(!UeCentimetres::reversesWinding(false));
}

TEST_CASE("UEFrameConversion.YMetresMapsTheDesignTable", "[SimulationFrame][UEFrameConversion]")
{
    const FVector ue(100.0, 200.0, 300.0);
    CHECK(sameBits(YMetres::vectorToSim(ue), glm::vec3(2.f, 3.f, -1.f)));
    CHECK(sameBits(YMetres::directionToSim(ue), glm::vec3(200.f, 300.f, -100.f)));
    CHECK(sameBits(YMetres::axialToSim(ue), glm::vec3(-200.f, -300.f, 100.f)));
    CHECK(sameBits(YMetres::torqueToSim(FVector(1.0e4, 2.0e4, 3.0e4)), glm::vec3(-2.f, -3.f, 1.f)));
    CHECK(sameBits(YMetres::inertiaToSim(FVector(1.0e4, 2.0e4, 3.0e4)), glm::vec3(2.f, 3.f, 1.f)));
    CHECK(sameBits(YMetres::halfExtentsToSim(ue), glm::vec3(2.f, 3.f, 1.f)));
    CHECK(sameBits(YMetres::vectorToUe(glm::vec3(2.f, 3.f, -1.f)), ue));
    CHECK(sameBits(YMetres::lengthToSim(42.0), 0.42f));
    CHECK(sameBits(YMetres::lengthToUe(0.5f), 50.0));
    const glm::quat og = YMetres::rotationToSim(FQuat(0.1, 0.2, 0.3, 0.9));
    CHECK(sameBits(og, glm::quat(0.9f, -0.2f, -0.3f, 0.1f)));
    CHECK(sameBits(YMetres::rotationToUe(og), FQuat(double(0.1f), double(0.2f), double(0.3f), double(0.9f))));
    CHECK(YMetres::reversesWinding(false));
    CHECK(!YMetres::reversesWinding(true));
}

TEST_CASE("UEFrameConversion.RoundTripsAreBitExactAtBothInstantiations", "[SimulationFrame][UEFrameConversion]")
{
    checkRoundTrips<UeCentimetres>();
    checkRoundTrips<YMetres>();
}

TEST_CASE("UEFrameConversion.QuaternionRuleHoldsAtBothInstantiations", "[SimulationFrame][UEFrameConversion]")
{
    checkQuaternionRule<UeCentimetres>();
    checkQuaternionRule<YMetres>();
}

TEST_CASE("UEFrameConversion.TransformRuleHoldsAtBothInstantiations", "[SimulationFrame][UEFrameConversion]")
{
    checkTransformRule<UeCentimetres>();
    checkTransformRule<YMetres>();
}

TEST_CASE("UEFrameConversion.WindingRuleKeepsTheOutwardNormalAtBothInstantiations", "[SimulationFrame][UEFrameConversion]")
{
    checkWindingRule<UeCentimetres>();
    checkWindingRule<YMetres>();
}

namespace anchorTest
{
    constexpr size_t kRandomPositions = 1000000u;

    double ulpOf(float value)
    {
        const float magnitude = std::fabs(value);
        return static_cast<double>(std::nextafter(magnitude, std::numeric_limits<float>::infinity()))
            - static_cast<double>(magnitude);
    }

    std::vector<double> zeroAndEdgeCentimetres()
    {
        return { 0.0, -0.0, 1.0, -1.0, 0.5, 100.0, -100.0, 1.0e-300, -1.0e-300, 4.9e-324, 123456.789, -1.0e6, 1.0e6, 0.01,
            std::numeric_limits<double>::max(), -std::numeric_limits<double>::max() };
    }

    std::vector<float> zeroAndEdgeMetres()
    {
        return { 0.f, -0.f, 1.5f, -2.25f, 1.0e-4f, -3.19e-42f, 9999.f, -10000.f };
    }
}

TEST_CASE("UEFrameConversion.Anchor.TheZeroAnchorIntoTheSimIsVectorToSimBitForBit", "[SimulationFrame][UEFrameConversion]")
{
    const WorldAnchor zero;
    size_t compared = 0u;
    const auto compare = [&zero, &compared](const FVector& v)
    {
        INFO("ue " << v.X << ", " << v.Y << ", " << v.Z);
        REQUIRE(sameBits(YMetres::positionToSim(v, zero), YMetres::vectorToSim(v)));
        REQUIRE(sameBits(YMetres::positionToSimD(v, zero), YMetres::vectorToSimD(v)));
        REQUIRE(sameBits(UeCentimetres::positionToSim(v, zero), UeCentimetres::vectorToSim(v)));
        ++compared;
    };

    const std::vector<double> edges = anchorTest::zeroAndEdgeCentimetres();
    for (const double x : edges)
        for (const double y : edges)
            for (const double z : edges)
                compare(FVector(x, y, z));

    std::mt19937_64 generator(0x31a0e51u);
    std::uniform_real_distribution<double> centimetres(-1.0e6, 1.0e6);
    for (size_t i = 0; i < anchorTest::kRandomPositions; ++i)
        compare(FVector(centimetres(generator), centimetres(generator), centimetres(generator)));
    CHECK(compared == edges.size() * edges.size() * edges.size() + anchorTest::kRandomPositions);
}

TEST_CASE("UEFrameConversion.Anchor.TheZeroAnchorOutOfTheSimIsVectorToUeBitForBitWithEveryZeroSign", "[SimulationFrame][UEFrameConversion]")
{
    const WorldAnchor zero;
    size_t compared = 0u;
    size_t negativeZeros = 0u;
    const auto compare = [&zero, &compared, &negativeZeros](const glm::vec3& p)
    {
        INFO("sim " << p.x << ", " << p.y << ", " << p.z);
        const FVector anchored = YMetres::positionToUe(p, zero);
        REQUIRE(sameBits(anchored, YMetres::vectorToUe(p)));
        REQUIRE(sameBits(UeCentimetres::positionToUe(p, zero), UeCentimetres::vectorToUe(p)));
        for (const double component : { anchored.X, anchored.Y, anchored.Z })
            negativeZeros += component == 0.0 && std::signbit(component) ? 1u : 0u;
        ++compared;
    };

    const std::vector<float> edges = anchorTest::zeroAndEdgeMetres();
    for (const float x : edges)
        for (const float y : edges)
            for (const float z : edges)
                compare(glm::vec3(x, y, z));
    CHECK(negativeZeros == 3u * edges.size() * edges.size());

    std::mt19937 generator(0x31a0e52u);
    std::uniform_real_distribution<float> metres(-10000.f, 10000.f);
    for (size_t i = 0; i < anchorTest::kRandomPositions; ++i)
        compare(glm::vec3(metres(generator), metres(generator), metres(generator)));
    CHECK(compared == edges.size() * edges.size() * edges.size() + anchorTest::kRandomPositions);
}

TEST_CASE("UEFrameConversion.Anchor.At30KmAUePositionRoundTripsWithinOneUlpOfTheSimValueAndLandsNearTheOrigin", "[SimulationFrame][UEFrameConversion]")
{
    const WorldAnchor anchor{ glm::dvec3(30000.0, 0.0, 30000.0) };
    const FVector anchorUe = YMetres::positionToUe(glm::vec3(0.f), anchor);
    REQUIRE(sameBits(anchorUe, FVector(-3.0e6, 3.0e6, 0.0)));
    REQUIRE(sameBits(YMetres::positionToSim(anchorUe, anchor), glm::vec3(0.f)));

    std::mt19937_64 generator(0x31a0e53u);
    std::uniform_real_distribution<double> metres(-1000.0, 1000.0);
    size_t checked = 0u;
    double farthest = 0.0;
    while (checked < 100000u)
    {
        const glm::dvec3 offset(metres(generator), metres(generator), metres(generator));
        if (glm::length(offset) >= 1000.0)
            continue;
        const FVector ue = anchorUe + FVector(-100.0 * offset.z, 100.0 * offset.x, 100.0 * offset.y);
        const glm::vec3 sim = YMetres::positionToSim(ue, anchor);
        const FVector back = YMetres::positionToUe(sim, anchor);
        INFO("ue " << ue.X << ", " << ue.Y << ", " << ue.Z << " sim " << sim.x << ", " << sim.y << ", " << sim.z);
        const double simLength = glm::length(glm::dvec3(sim));
        REQUIRE(simLength < 1000.0);
        farthest = std::max(farthest, simLength);
        REQUIRE(std::fabs(back.X - ue.X) <= 100.0 * anchorTest::ulpOf(sim.z));
        REQUIRE(std::fabs(back.Y - ue.Y) <= 100.0 * anchorTest::ulpOf(sim.x));
        REQUIRE(std::fabs(back.Z - ue.Z) <= 100.0 * anchorTest::ulpOf(sim.y));
        ++checked;
    }
    CHECK(farthest > 990.0);
}

TEST_CASE("UEFrameConversion.Anchor.AnAnchoredTransformMovesOnlyItsTranslation", "[SimulationFrame][UEFrameConversion]")
{
    const WorldAnchor zero;
    const WorldAnchor anchor{ glm::dvec3(30016.0, 5.0, -64.0) };
    std::mt19937_64 generator(0x31a0e54u);
    std::uniform_real_distribution<double> centimetres(-1.0e6, 1.0e6);
    size_t compared = 0u;
    for (const FQuat& rotation : seededRotations(0x31a0e55u, 2000u))
    {
        const FTransform transform(rotation, FVector(centimetres(generator), centimetres(generator), centimetres(generator)));
        const glm::mat4 plain = YMetres::transformToSim(transform);
        REQUIRE(sameBits(YMetres::transformToSim(transform, zero), plain));
        const glm::mat4 anchored = YMetres::transformToSim(transform, anchor);
        for (glm::length_t column = 0; column < 3; ++column)
            REQUIRE(sameBits(glm::vec3(anchored[column]), glm::vec3(plain[column])));
        REQUIRE(sameBits(glm::vec3(anchored[3]), YMetres::positionToSim(transform.GetTranslation(), anchor)));
        ++compared;
    }
    CHECK(compared == 2000u);
}

TEST_CASE("UEFrameConversion.Anchor.AnAsymmetricAnchorWithADatumGivesTheHandComputedValueOnEveryAxisBothWays", "[SimulationFrame][UEFrameConversion]")
{
    const WorldAnchor anchor{ glm::dvec3(64.0, -12.0, -128.0) };

    CHECK(sameBits(YMetres::positionToUe(glm::vec3(0.f), anchor), FVector(12800.0, 6400.0, -1200.0)));
    CHECK(sameBits(YMetres::positionToUe(glm::vec3(1.5f, -0.25f, 2.f), anchor), FVector(12600.0, 6550.0, -1225.0)));
    CHECK(sameBits(YMetres::positionToUe(glm::vec3(-64.f, 12.f, 128.f), anchor), FVector(0.0, -0.0, -0.0)));

    CHECK(sameBits(YMetres::positionToSim(FVector(12800.0, 6400.0, -1200.0), anchor), glm::vec3(0.f)));
    CHECK(sameBits(YMetres::positionToSim(FVector(0.0, 0.0, 0.0), anchor), glm::vec3(-64.f, 12.f, 128.f)));
    CHECK(sameBits(YMetres::positionToSim(FVector(150.0, -250.0, 75.0), anchor), glm::vec3(-66.5f, 12.75f, 126.5f)));
    CHECK(sameBits(YMetres::positionToSimD(FVector(150.0, -250.0, 75.0), anchor), glm::dvec3(-66.5, 12.75, 126.5)));

    std::vector<FQuat> rotations = seededRotations(0x31a0e56u, 63u);
    rotations.push_back(FQuat::Identity);
    size_t translationsMatched = 0u;
    for (const FQuat& rotation : rotations)
    {
        const glm::mat4 anchored = YMetres::transformToSim(FTransform(rotation, FVector(150.0, -250.0, 75.0)), anchor);
        translationsMatched += sameBits(glm::vec3(anchored[3]), glm::vec3(-66.5f, 12.75f, 126.5f)) ? 1u : 0u;
    }
    CHECK(rotations.size() == 64u);
    CHECK(translationsMatched == rotations.size());
}

TEST_CASE("UEFrameConversion.Anchor.TheIniValueIsParsedAndValidatedAsTheCApiValidatesTheManifest", "[SimulationFrame][UEFrameConversion]")
{
    using worldAnchorRange::AnchorFault;
    const UEWorldAnchorSettings none = ueWorldAnchor::settingsOf(std::nullopt, std::nullopt);
    CHECK(none.valid());
    CHECK(sameBits(none.anchor.world, glm::dvec3(0.0)));
    CHECK(none.rangeMetres == 4000.0);

    const UEWorldAnchorSettings aligned = ueWorldAnchor::settingsOf(std::string("30016;0;29952"), std::string("30"));
    CHECK(aligned.valid());
    CHECK(sameBits(aligned.anchor.world, glm::dvec3(30016.0, 0.0, 29952.0)));
    CHECK(aligned.rangeMetres == 30.0);
    CHECK(ueWorldAnchor::settingsOf(std::string(" 64 , -12 , -128 "), std::string("0")).valid());
    CHECK(ueWorldAnchor::settingsOf(std::string("64,-12,-128"), std::string("0")).rangeMetres == 4000.0);

    const UEWorldAnchorSettings negativeZero = ueWorldAnchor::settingsOf(std::string("-0;-0.0;-0"), std::nullopt);
    REQUIRE(negativeZero.valid());
    CHECK(sameBits(negativeZero.anchor.world, glm::dvec3(0.0)));
    CHECK(sameBits(YMetres::positionToSim(FVector(-0.0, 0.0, -0.0), negativeZero.anchor), YMetres::vectorToSim(FVector(-0.0, 0.0, -0.0))));
    CHECK(sameBits(YMetres::positionToUe(glm::vec3(-0.f, -0.f, -0.f), negativeZero.anchor), YMetres::vectorToUe(glm::vec3(-0.f, -0.f, -0.f))));

    const UEWorldAnchorSettings offGrid = ueWorldAnchor::settingsOf(std::string("30000,0,30000"), std::nullopt);
    CHECK(offGrid.readable);
    CHECK(offGrid.fault == AnchorFault::NotChunkAligned);
    CHECK_FALSE(offGrid.valid());
    CHECK(ueWorldAnchor::settingsOf(std::string("0,0.5,0"), std::nullopt).fault == AnchorFault::NotIntegerMetres);
    CHECK(ueWorldAnchor::settingsOf(std::string("64.5;0;0"), std::nullopt).fault == AnchorFault::NotIntegerMetres);

    for (const char* unreadable : { "", "1,2", "1,2,3,4", "a,b,c", "1,,3", "nan,0,0", "1e999,0,0" })
    {
        INFO("anchor text \"" << unreadable << "\"");
        const UEWorldAnchorSettings settings = ueWorldAnchor::settingsOf(std::string(unreadable), std::nullopt);
        CHECK_FALSE(settings.readable);
        CHECK_FALSE(settings.valid());
    }
    for (const char* unreadable : { "-1", "nan", "inf", "4000m", "" })
    {
        INFO("range text \"" << unreadable << "\"");
        CHECK_FALSE(ueWorldAnchor::settingsOf(std::nullopt, std::string(unreadable)).valid());
    }
}
} // namespace ueFrameConversionTest

#endif
