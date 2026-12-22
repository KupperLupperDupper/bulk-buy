// Turns places and sizes measured in a 1920x1080 screenshot into the game's current resolution.
#pragma once

namespace bb {

constexpr float kKeySize = 31, kKeyDistance = 36;     // the key squares of the lines, and from one to the next

struct Screen {
    float width = 1920, height = 1080;
    bool edges = true;          // on wide screens: hints stand at the edge, or (false) inside the middle 16:9

    float Scale() const {
        const float across = width / 1920, down = height / 1080;
        return across < down ? across : down;
    }
    float Px(float size) const { return size * Scale(); }
    int Font(int size) const { const int px = static_cast<int>(Px(static_cast<float>(size)) + 0.5f); return px < 1 ? 1 : px; }
    // The hints hang from the bottom right corner. Both give pixels.
    float X(float x) const { return edges ? width - Px(1920 - x) : width / 2 + Px(x - 960); }
    float Y(float y) const { return height - Px(1080 - y); }
};

// Which key of the amount line is at a place in pixels: -1 for the left one (fewer), 1 for the right one (more), 0 for none.
// The line ends at lineRight and is centred on lineY, both in 1920x1080 pixels. A little room around each key counts.
// lessWidth and moreWidth are for keys with a word on them, such as Enter.
inline int AmountKeyAt(const Screen& s, float x, float y, float lineRight, float lineY, float lessWidth = kKeySize, float moreWidth = kKeySize) {
    const float more = lineRight - moreWidth / 2, less = lineRight - moreWidth - (kKeyDistance - kKeySize) - lessWidth / 2;
    auto within = [&s](float a, float b, float size) { const float half = s.Px(size / 2 + 2); return a - b <= half && b - a <= half; };
    if (!within(y, s.Y(lineY), kKeySize)) return 0;
    if (within(x, s.X(more), moreWidth)) return 1;
    if (within(x, s.X(less), lessWidth)) return -1;
    return 0;
}

}  // namespace bb
