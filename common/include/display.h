
#pragma once

#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>


namespace trainman
{
    class display
    {
    public:
        virtual bool init() = 0;
        virtual void clear() = 0;
        virtual void fill() = 0;
        virtual void pixel(int x, int y, bool on = true) = 0;

        void hline(int x, int y, int width);
        void vline(int x, int y, int height);
        void rect(int x, int y, int width, int height);
        void fill_rect(
            int x, int y,
            int width, int height,
            bool on = true);
        void character(int x, int y, char c);
        void text(
            int x,
            int y,
            std::string_view str);
        virtual bool show() = 0;
        virtual bool contrast(uint8_t value) = 0;
        virtual bool power(bool on) = 0;
        virtual bool invert(bool enabled) = 0;

    protected:
        using glyph = std::array<uint8_t, 5>;

        static glyph get_glyph(char c);
    };
}
