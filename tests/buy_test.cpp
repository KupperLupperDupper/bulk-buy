// Tests of src/buy.h and src/lang.h.
#include <cstdint>
#include <cstdio>
#include "../src/buy.h"
#include "../src/lang.h"

static int failures;
static void Check(const char* name, bool ok) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) ++failures;
}

int main() {
    Check("most: room", bb::Most({1, 30, 100000, 7}) == 7);
    Check("most: money", bb::Most({1, 30, 100, 7}) == 3);
    Check("most: unknown room", bb::Most({1, 30, 100000, -1}) == 99);
    Check("most: at least 1", bb::Most({1, 30, 0, 0}) == 1);
    Check("rest: what was asked for", bb::Rest(5, 1, 30, {1, 30, 1000, 50}) == 4);
    Check("rest: money", bb::Rest(5, 1, 30, {1, 30, 70, 50}) == 2);
    Check("rest: room", bb::Rest(5, 1, 30, {1, 30, 1000, 3}) == 3);
    Check("rest: room for items that come in packs", bb::Rest(5, 5, 30, {1, 30, 1000, 12}) == 2);
    Check("rest: unknown room", bb::Rest(5, 1, 30, {1, 30, 1000, -1}) == 4);
    Check("rest: money for no more", bb::Rest(5, 1, 30, {1, 30, 20, 50}) == 0);
    Check("rest: the first one gave nothing", bb::Rest(5, 0, 30, {1, 30, 1000, 50}) == 0);
    Check("bought: at the known price", bb::JustBought({1, 30, 100, 50, 3}, {1, 30, 70, 49, 4}) == 30);
    Check("bought: another price", bb::JustBought({1, 30, 100, 50, 3}, {1, 30, 60, 49, 4}) == 0);
    Check("bought: another item", bb::JustBought({1, 30, 100, 50, 3}, {2, 30, 70, 49, 4}) == 0);
    Check("bought: price not known", bb::JustBought({1, 0, 100, 50, 3}, {1, 0, 60, 49, 4}) == 40);
    Check("bought: price not known and nothing came", bb::JustBought({1, 0, 100, 50, 3}, {1, 0, 60, 50, 3}) == 0);
    for (int l = 0; l < bb::kLanguages; ++l)
        for (int m = 0; m < bb::kMsgs; ++m) {
            const std::string text = bb::Tr(l, static_cast<bb::Msg>(m));
            const bool two = m == static_cast<int>(bb::Msg::Bought), one = two || m == static_cast<int>(bb::Msg::Amount);
            if (text.empty() || (text.find("{1}") != std::string::npos) != one || (text.find("{2}") != std::string::npos) != two) {
                printf("FAIL text %d in %s\n", m, bb::LanguageCode(l));
                ++failures;
            }
        }
    printf(failures ? "%d FAILED\n" : "buy test: all passed\n", failures);
    return failures != 0;
}
