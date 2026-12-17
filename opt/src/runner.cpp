#include "runner.h"

#include <iostream>
#include <memory>
#include <random>
#include <vector>

#include "methods.h"
#include "stopping_criterion.h"


namespace
{

template <typename Method>
bool run_method(Method& method, OptimizationContext context)
{
    method.setup_optimization(context);

    while (!method.is_done())
    {
        method.optimization_step();
    }

    std::cout << '\n' << method.get_search_res() << '\n';
    return true;
}

} // namespace


bool run_optimization(const OptimizationParams& params)
{
    if (!params.domain || params.function == nullptr)
    {
        return false;
    }

    OptimizationContext context;
    context.domain = params.domain;
    context.function = params.function;

    // Maximum iterations are added automatically by setup_optimization().

    if (params.method == MethodKind::RandomSearch)
    {
        std::mt19937 generator(params.random_search.seed);
        RandomSearch method(
            params.random_search.max_iterations,
            generator
        );

        return run_method(method, context);
    }

    DeformPoly method(
        params.deform_poly.max_iterations,
        params.deform_poly.alpha,
        params.deform_poly.beta,
        params.deform_poly.gamma,
        params.deform_poly.vertex_dist
    );

    return run_method(method, context);
}
