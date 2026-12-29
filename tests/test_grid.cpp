#include "core/Grid.h"
#include <cassert>
int main() {
    using namespace ts;
    assert(stepPpq(16) == 0.25);
    assert(patternPpq(2) == 8.0);
    std::vector<Block> b { {4, 2} };
    assert(blockAt(b, 1.0, 16, 1) != nullptr);
    assert(blockAt(b, 1.49, 16, 1) != nullptr);
    assert(blockAt(b, 1.5, 16, 1) == nullptr);
    assert(blockAt(b, 0.99, 16, 1) == nullptr);
    assert(blockAt(b, 1.0 + patternPpq(1), 16, 1) != nullptr);
    assert(blockAt(b, -0.1, 16, 1) == nullptr);
    assert(blockAt(b, -3.0, 16, 1) != nullptr);
}
