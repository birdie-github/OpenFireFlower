#include "core/show.h"

#include <algorithm>
#include <cmath>
#include <iostream>

using namespace fireflower;

int main()
{
    constexpr int seed = 2027;
    constexpr int estimates[7][5] = {
        {2,2,60,7,1}, {2,97,60,9,1}, {96,2,62,11,0}, {96,96,66,9,0},
        {97,18,37,96,96}, {29,40,81,17,9}, {29,39,80,21,10}
    };
    Sampler rng(seed);
    std::cout << "Sampler v1, seed " << seed << ", 1000 recipes per row, rates in %\n"
              << "detail selector trails carriers companion glitter slow override comet primary_min primary_max\n";
    bool ok = true;
    const char* names[] = {"Low", "Medium", "High", "Maximum"};
    for (Detail detail : {Detail::low, Detail::medium, Detail::high, Detail::maximum}) {
        for (int selector = 0; selector <= 6; ++selector) {
            int n[7]{};
            int smallest = Simulation::limit, largest = 0;
            for (int i = 0; i < 1000; ++i) {
                const Launch l = sample_launch(selector, detail, rng);
                const Recipe& r = l.recipe;
                n[0] += r.trail != Trail::off || r.comet;
                n[1] += r.carriers;
                n[2] += l.companion_enabled;
                n[3] += r.glitter;
                n[4] += r.trail == Trail::long_glitter;
                n[5] += l.overridden;
                n[6] += r.comet;
                if (r.comet) {
                    ok &= l.overridden && !r.carriers && !r.companion;
                    continue;
                }
                const Counts span = counts(r);
                ok &= r.primary >= span.low && r.primary < std::max(span.high, span.low+1);
                ok &= !r.dense || (!r.carriers && r.trail == Trail::off);
                ok &= r.trail != Trail::long_glitter || r.glitter;
                smallest = std::min(smallest, r.primary);
                largest = std::max(largest, r.primary);
            }
            std::cout << names[int(detail)] << ' ' << selector;
            for (int value : n)
                std::cout << ' ' << value/10.0;
            std::cout << ' ' << smallest << ' ' << largest << '\n';
            for (int j = 0; j < 5; ++j)
                ok &= std::abs(n[j]/10.0 - estimates[selector][j]) <= 10;
            ok &= std::abs(n[5] - 50) < 30;
        }
    }
    return ok ? 0 : 1;
}
