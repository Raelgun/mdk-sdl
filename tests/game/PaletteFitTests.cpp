#include <algorithm>
#include <tuple>
#include <vector>

#include <doctest.h>

#include "core/DotNet.h"
#include "formats/Palette.h"
#include "game/hd_textures/HdImage.h"
#include "game/mods/PaletteFit.h"

using namespace Mdk;
using Mdk::Formats::Palette;
using Mdk::Game::HdTextures::HdImage;
using Mdk::Game::Mods::PaletteFit;

// A mod's full-colour image fitted to a palette for the original look (the scope's wide frame).

namespace
{
    constexpr int Channels = 4;
    constexpr byte Opaque = 255;

    struct Colour
    {
        int Index;
        byte R, G, B;
    };

    struct Pixel
    {
        byte R, G, B, A;
    };

    // A palette of magenta but for the colours given by index (red, green, black, white...).
    Palette Colours(const std::vector<Colour>& entries)
    {
        Palette palette;
        for (int i = 1; i < Palette::Size; i++)
        {
            palette.Rgba[i * Channels] = palette.Rgba[i * Channels + 2] = palette.Rgba[i * Channels + 3] = Opaque;
        }

        for (const auto& e : entries)
        {
            palette.Rgba[e.Index * Channels] = e.R;
            palette.Rgba[e.Index * Channels + 1] = e.G;
            palette.Rgba[e.Index * Channels + 2] = e.B;
        }

        return palette;
    }

    HdImage MakeImage(int width, int height, const std::vector<Pixel>& pixels)
    {
        std::vector<byte> rgba;
        for (int i = 0; i < width * height; i++)
        {
            const auto& p = pixels[i % pixels.size()];
            rgba.insert(rgba.end(), {p.R, p.G, p.B, p.A});
        }

        return HdImage{width, height, 1, std::move(rgba)};
    }
}

TEST_CASE("PaletteFitTests.PixelsOfAPaletteColourTakeItsIndex")
{
    auto palette = Colours({{7, Opaque, 0, 0}, {8, 0, Opaque, 0}});
    auto fit = PaletteFit::Fit(MakeImage(2, 1, {{Opaque, 0, 0, Opaque}, {0, Opaque, 0, Opaque}}), palette, 1);
    CHECK(fit.Width == 2);
    CHECK(fit.Height == 1);
    CHECK(fit.Indices == std::vector<byte>{7, 8});
}

TEST_CASE("PaletteFitTests.TheWidthFollowsTheImagesProportions")
{
    auto palette = Colours({{5, 0, 0, 0}});
    auto fit = PaletteFit::Fit(MakeImage(4, 2, {{0, 0, 0, Opaque}}), palette, 4);
    CHECK(fit.Width == 8);
    CHECK(fit.Height == 4);
    CHECK(fit.Indices.size() == 32);
}

TEST_CASE("PaletteFitTests.OnlyTransparentPixelsAreIndexZero")
{
    auto palette = Colours({{5, 0, 0, 0}});
    auto fit = PaletteFit::Fit(MakeImage(2, 1, {{0, 0, 0, Opaque}, {0, 0, 0, 0}}), palette, 1);
    CHECK(fit.Indices == std::vector<byte>{5, 0});
}

TEST_CASE("PaletteFitTests.AGreyBetweenTwoColoursIsDitheredIntoBoth")
{
    auto palette = Colours({{1, 0, 0, 0}, {2, Opaque, Opaque, Opaque}});
    auto fit = PaletteFit::Fit(MakeImage(64, 64, {{128, 128, 128, Opaque}}), palette, 64);
    auto white = std::count(fit.Indices.begin(), fit.Indices.end(), 2) / static_cast<float>(fit.Indices.size());
    CHECK(white >= 0.4f);
    CHECK(white <= 0.6f);
    CHECK(std::all_of(fit.Indices.begin(), fit.Indices.end(), [](byte i) { return i == 1 || i == 2; }));
}
