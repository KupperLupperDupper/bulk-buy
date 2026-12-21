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
inline int AmountKeyAt(const Screen& s, float x, float y, float lineRight, float lineY) {
    const float more = lineRight - kKeySize / 2, less = more - kKeyDistance, half = s.Px(kKeySize / 2 + 2);
    auto near = [half](float a, float b) { return a - b <= half && b - a <= half; };
    if (!near(y, s.Y(lineY))) return 0;
    if (near(x, s.X(more))) return 1;
    if (near(x, s.X(less))) return -1;
    return 0;
}

}  // namespace bb
