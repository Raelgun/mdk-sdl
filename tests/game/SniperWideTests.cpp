#include <doctest.h>

#include "Asserts.h"
#include "game/hud/SniperOverlay.h"

using Mdk::Game::Hud::SniperOverlay;

// The scope's wide frame (a mod's SNIPERS1_WIDE): which part of it fills each side of a window wider
// than the 4:3 screen.

namespace
{
    constexpr float Height = 360.f;
    constexpr float ScreenWidth = 480.f;

    float Left(float canvasWidth) { return (canvasWidth - ScreenWidth) / 2.f; }
}

TEST_CASE("SniperWideTests.NoStripsOnAFourByThreeWindow")
{
    CHECK(SniperOverlay::WideStrips(ScreenWidth, 0.f, 32.f / 9.f).empty());
}

TEST_CASE("SniperWideTests.AnImageAsWideAsTheWindowFillsBothSidesWhole")
{
    auto width = Height * 32.f / 9.f;
    auto strips = SniperOverlay::WideStrips(width, Left(width), 32.f / 9.f);
    REQUIRE(strips.size() == 2);
    CHECK_PRECISION(0.f, strips[0].From, 3);
    CHECK_PRECISION(Left(width), strips[0].To, 3);
    CHECK_PRECISION(0.f, strips[0].U0, 3);
    CHECK_PRECISION(Left(width) / width, strips[0].U1, 3);
    CHECK_PRECISION(width - Left(width), strips[1].From, 3);
    CHECK_PRECISION(width, strips[1].To, 3);
    CHECK_PRECISION(1.f, strips[1].U1, 3);
}

TEST_CASE("SniperWideTests.ANarrowerWindowCropsTheImageSymmetrically")
{
    // 21:9 window on a 32:9 image: the image's middle fills it, the edges are cut.
    auto width = Height * 21.f / 9.f;
    auto strips = SniperOverlay::WideStrips(width, Left(width), 32.f / 9.f);
    auto imageWidth = Height * 32.f / 9.f;
    auto cut = (imageWidth - width) / 2.f / imageWidth;
    REQUIRE(strips.size() == 2);
    CHECK_PRECISION(cut, strips[0].U0, 3);
    CHECK_PRECISION(1.f - cut, strips[1].U1, 3);
    // The strips and the screen's own pixels are the same image: u runs on at the screen's edge.
    CHECK_PRECISION(0.5f - ScreenWidth / 2.f / imageWidth, strips[0].U1, 3);
    CHECK_PRECISION(0.5f + ScreenWidth / 2.f / imageWidth, strips[1].U0, 3);
}

TEST_CASE("SniperWideTests.AWiderWindowThanTheImageLeavesBlackBeyondIt")
{
    auto width = Height * 32.f / 9.f;
    auto strips = SniperOverlay::WideStrips(width, Left(width), 21.f / 9.f);
    auto imageWidth = Height * 21.f / 9.f;
    REQUIRE(strips.size() == 2);
    CHECK_PRECISION((width - imageWidth) / 2.f, strips[0].From, 3);
    CHECK_PRECISION(0.f, strips[0].U0, 3);
    CHECK_PRECISION(width - (width - imageWidth) / 2.f, strips[1].To, 3);
    CHECK_PRECISION(1.f, strips[1].U1, 3);
}
