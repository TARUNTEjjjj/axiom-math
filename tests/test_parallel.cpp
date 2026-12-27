#include "axiom/math/expression.hpp"

#include <array>
#include <future>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void check_lane(int lane) {
    using namespace axiom::math;
    for (int i = lane; i < 25000; i += 4) {
        const bool trace = i % 3 == 0;
        const auto input = std::to_string(i) + "/2 + 0.125";
        const auto result = evaluate(input, trace);
        if (result.value != Rational(4 * i + 1, 8) ||
            result.steps.size() != (trace ? 2U : 0U) ||
            (trace && result.steps.back().expression != input)) {
            throw std::runtime_error("Inconsistent value or trace for " + input);
        }
        if (i % 23 == 0) {
            try {
                (void)evaluate(input + " +", true);
                throw std::runtime_error("Accepted missing operand");
            } catch (const ExpressionError& error) {
                if (error.position() != input.size() + 2) throw;
            }
        }
    }
}
}  // namespace

int main() {
    try {
        std::array<std::future<void>, 4> tasks;
        for (int lane = 0; auto& task : tasks) {
            task = std::async(std::launch::async, check_lane, lane++);
        }
        for (auto& task : tasks) task.get();
        std::cout << "25000 expressions checked across four workers\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
