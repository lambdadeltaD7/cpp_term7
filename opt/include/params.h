#ifndef PARAMS_H
#define PARAMS_H

#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>

#include "domains.h"
#include "funcs.h"


enum class MethodKind
{
    RandomSearch,
    DeformPoly
};


struct RandomSearchParams
{
    std::size_t max_iterations = 0;
    unsigned int seed = 0;
    std::size_t sleep_ms = 50;
};


struct DeformPolyParams
{
    std::size_t max_iterations = 0;
    double alpha = 1.0;
    double beta = 0.5;
    double gamma = 2.0;
    double vertex_dist = 1.0;
    std::size_t sleep_ms = 100;
};


struct OptimizationParams
{
    std::shared_ptr<Rect> domain;
    Func* function = nullptr;
    MethodKind method = MethodKind::RandomSearch;
    RandomSearchParams random_search;
    DeformPolyParams deform_poly;
};


std::optional<OptimizationParams> get_params(
    std::istream& in = std::cin,
    std::ostream& out = std::cout
);

#endif
