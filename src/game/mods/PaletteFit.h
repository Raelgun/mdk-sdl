#pragma once

#include <vector>

#include "core/DotNet.h"
#include "formats/Palette.h"
#include "game/hd_textures/HdImage.h"

namespace Mdk::Game::Mods
{
    // A mod's RGBA image fitted to a 256-colour palette, for the original look: that look draws index
    // textures through the palette, so a full-colour image has to become indices of its colours. The
    // image is resampled to the screen's own pixel grid (a given number of rows, as wide as its
    // proportions make it) and each pixel takes its nearest palette colour, the error spread to the next
    // pixels (Floyd-Steinberg) so that dark gradients don't band. Index 0 is transparent in the game, so
    // it is used for the transparent pixels only.
    class PaletteFit
    {
    public:
        struct Image
        {
            int Width = 0;
            int Height = 0;
            std::vector<byte> Indices;
        };

        // The image as palette indices, `height` rows high.
        static Image Fit(const HdTextures::HdImage& image, const Formats::Palette& palette, int height);

    private:
        static constexpr int Channels = 4;
        static constexpr int Rgb = 3;
        static constexpr int Opaque = 255;
        // The colour search runs on 5 bits per channel (a 32768 entries table), not on each pixel.
        static constexpr int LevelBits = 5;
        static constexpr int Levels = 1 << LevelBits;
        static constexpr int Shift = 8 - LevelBits;

        // Straight colours and alpha, a byte each.
        struct Samples
        {
            std::vector<byte> Colours;
            std::vector<byte> Alpha;
        };

        // The image averaged down (or up) to width x height: straight colours and alpha. The image's
        // colours are premultiplied (ModImages).
        static Samples Resample(const HdTextures::HdImage& image, int width, int height);

        // For each colour (5 bits a channel) its nearest palette index from 1 up: green weighs most, as
        // the eye sees it best.
        static std::vector<byte> NearestTable(const Formats::Palette& palette);
    };
}
