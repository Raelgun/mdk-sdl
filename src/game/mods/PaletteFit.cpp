#include "game/mods/PaletteFit.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>

namespace Mdk::Game::Mods
{
    PaletteFit::Image PaletteFit::Fit(const HdTextures::HdImage& image, const Formats::Palette& palette, int height)
    {
        auto width = Math::Max(1, ToInt(MathF::Round(image.Width * static_cast<float>(height) / image.Height)));
        auto samples = Resample(image, width, height);
        auto table = NearestTable(palette);
        std::vector<byte> indices(static_cast<size_t>(width) * height);

        // The error of the pixel before (this row) and of the row below, three channels each, with a
        // pixel of margin on both sides.
        std::array<std::vector<float>, 2> rows;
        rows.fill(std::vector<float>(static_cast<size_t>(width + 2) * Rgb));
        std::array<float, Rgb> value{};
        for (auto y = 0; y < height; y++)
        {
            auto& current = rows[y & 1];
            auto& next = rows[(y + 1) & 1];
            std::fill(next.begin(), next.end(), 0.f);
            for (auto x = 0; x < width; x++)
            {
                auto p = y * width + x;
                if (samples.Alpha[p] < Opaque / 2)
                {
                    continue;
                }

                for (auto c = 0; c < Rgb; c++)
                {
                    value[c] = Math::Clamp(samples.Colours[p * Rgb + c] + current[(x + 1) * Rgb + c], 0.f, static_cast<float>(Opaque));
                }

                auto index = table[((static_cast<int>(value[0]) >> Shift) << (2 * LevelBits))
                    | ((static_cast<int>(value[1]) >> Shift) << LevelBits) | (static_cast<int>(value[2]) >> Shift)];
                indices[p] = index;
                for (auto c = 0; c < Rgb; c++)
                {
                    auto error = value[c] - palette.Rgba[index * Channels + c];
                    current[(x + 2) * Rgb + c] += error * 7.f / 16.f;
                    next[x * Rgb + c] += error * 3.f / 16.f;
                    next[(x + 1) * Rgb + c] += error * 5.f / 16.f;
                    next[(x + 2) * Rgb + c] += error / 16.f;
                }
            }
        }

        return {width, height, std::move(indices)};
    }

    PaletteFit::Samples PaletteFit::Resample(const HdTextures::HdImage& image, int width, int height)
    {
        Samples samples;
        samples.Colours.resize(static_cast<size_t>(width) * height * Rgb);
        samples.Alpha.resize(static_cast<size_t>(width) * height);
        for (auto y = 0; y < height; y++)
        {
            auto y0 = static_cast<int>(static_cast<std::int64_t>(y) * image.Height / height);
            auto y1 = Math::Max(y0 + 1, static_cast<int>(static_cast<std::int64_t>(y + 1) * image.Height / height));
            for (auto x = 0; x < width; x++)
            {
                auto x0 = static_cast<int>(static_cast<std::int64_t>(x) * image.Width / width);
                auto x1 = Math::Max(x0 + 1, static_cast<int>(static_cast<std::int64_t>(x + 1) * image.Width / width));
                std::int64_t r = 0, g = 0, b = 0, a = 0;
                for (auto sy = y0; sy < y1; sy++)
                {
                    for (auto sx = x0; sx < x1; sx++)
                    {
                        auto i = (sy * image.Width + sx) * Channels;
                        r += image.Rgba[i];
                        g += image.Rgba[i + 1];
                        b += image.Rgba[i + 2];
                        a += image.Rgba[i + 3];
                    }
                }

                auto count = (y1 - y0) * (x1 - x0);
                auto p = y * width + x;
                samples.Alpha[p] = static_cast<byte>(a / count);
                if (a > 0)
                {
                    samples.Colours[p * Rgb] = static_cast<byte>(std::min<std::int64_t>(r * Opaque / a, Opaque));
                    samples.Colours[p * Rgb + 1] = static_cast<byte>(std::min<std::int64_t>(g * Opaque / a, Opaque));
                    samples.Colours[p * Rgb + 2] = static_cast<byte>(std::min<std::int64_t>(b * Opaque / a, Opaque));
                }
            }
        }

        return samples;
    }

    std::vector<byte> PaletteFit::NearestTable(const Formats::Palette& palette)
    {
        std::vector<byte> table(Levels * Levels * Levels);
        constexpr int half = (1 << Shift) / 2;
        for (auto r = 0; r < Levels; r++)
        {
            for (auto g = 0; g < Levels; g++)
            {
                for (auto b = 0; b < Levels; b++)
                {
                    int cr = (r << Shift) + half, cg = (g << Shift) + half, cb = (b << Shift) + half;
                    auto best = 1;
                    auto bestDistance = INT_MAX;
                    for (auto i = 1; i < Formats::Palette::Size; i++)
                    {
                        int dr = cr - palette.Rgba[i * Channels], dg = cg - palette.Rgba[i * Channels + 1], db = cb - palette.Rgba[i * Channels + 2];
                        auto distance = 2 * dr * dr + 4 * dg * dg + 3 * db * db;
                        if (distance < bestDistance)
                        {
                            best = i;
                            bestDistance = distance;
                        }
                    }

                    table[(r << (2 * LevelBits)) | (g << LevelBits) | b] = static_cast<byte>(best);
                }
            }
        }

        return table;
    }
}
