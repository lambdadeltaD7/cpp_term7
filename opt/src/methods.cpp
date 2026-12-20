#include "methods.h"
#include "stopping_criterion.h"
#include "utils.h"

#include <limits>

using vec = std::vector<double>;


IterativeMethod::IterativeMethod(std::size_t max_iterations): 
	max_iterations_{max_iterations},
    done_{false}
{
	if (max_iterations_ == 0)
	{
		throw std::invalid_argument("N must be positive");
	}

}


std::size_t IterativeMethod::get_max_iters() const 
{
    return max_iterations_;
}


SearchResults IterativeMethod::get_search_res() const 
{
    return search_res_;
}


void IterativeMethod::setup_optimization(OptimizationContext opt_ctxt)
{
    opt_ctxt_ = opt_ctxt;
    opt_ctxt_.stopping_criteria.insert(
        opt_ctxt_.stopping_criteria.begin(),
        std::make_shared<MaxIter>(max_iterations_)
    );
}


void IterativeMethod::update_done()
{
    for(const auto& st_cr : opt_ctxt_.stopping_criteria)
    {
        if(st_cr->check(*this))
        {
            st_cr->get_stop_msg(*this);
            done_ = true;
        }
    }
} 


bool IterativeMethod::is_done() const
{
    return done_;
}


RandomSearch::RandomSearch
(
	std::size_t max_iterations,
	std::mt19937& generator
):    
	IterativeMethod{max_iterations},
	generator_{generator},
    point_updated_{false}
{}


bool RandomSearch::is_updated() const
{
    return point_updated_;
}


void RandomSearch::optimization_step() 
{
    if (search_res_.iterations == 0)
    {
        search_res_.point = opt_ctxt_.domain->sample(generator_); 
        search_res_.value = (*opt_ctxt_.function)(search_res_.point);
    }

	vec& current = search_res_.point;
	double& current_value = search_res_.value;

    vec candidate = opt_ctxt_.domain->sample(generator_);
    double candidate_value = (*opt_ctxt_.function)(candidate);

    if (candidate_value < current_value) {
        current = std::move(candidate);
        current_value = candidate_value;
        point_updated_ = true;
    }
    else{
        point_updated_ = false;
    }
    
	++search_res_.iterations;

    update_done();
}


DeformPoly::DeformPoly
(	
	std::size_t max_iterations,
	double alpha,
	double beta,
	double gamma
):
	IterativeMethod{max_iterations},
	alpha_{alpha},
	beta_{beta},
	gamma_{gamma}
{}


double fitting_vertex_dist(const Domain& domain, std::size_t n)
{
	const Rect* rect = dynamic_cast<const Rect*>(&domain);
	if (rect == nullptr || n == 0)
	{
		return 1.0;
	}

	const vec lower = rect->lower();
	const vec upper = rect->upper();
	double min_half_extent = std::numeric_limits<double>::infinity();

	for (std::size_t i = 0; i < n && i < lower.size() && i < upper.size(); ++i)
	{
		min_half_extent = std::min(
			min_half_extent,
			(upper[i] - lower[i]) / 2.0
		);
	}

	if (!(min_half_extent > 0.0) || !std::isfinite(min_half_extent))
	{
		return 1.0;
	}

	const double sqrt2 = std::sqrt(2.0);
	const double d1 = (std::sqrt(n + 1) + n - 1) / (n * sqrt2);
	const double d2 = (std::sqrt(n + 1) - 1) / (n * sqrt2);
	const double mean = (d1 + (n - 1) * d2) / (n + 1);
	const double max_offset = std::max({
		std::abs(mean),
		std::abs(d1 - mean),
		std::abs(d2 - mean)
	});

	if (!(max_offset > 0.0))
	{
		return 1.0;
	}

	// Keep a small margin so floating-point rounding stays inside the domain.
	return 0.9 * min_half_extent / max_offset;
}


std::vector<Pair> simplex_init(
	std::size_t n, //dim
	double t, // vertex_dist
	const Func& function,
	const vec& center
)
{
	double sqrt2 = std::sqrt(2);
	double d1 = t / (n * sqrt2) * (std::sqrt(n + 1) + n - 1);
	double d2 = t / (n * sqrt2) * (std::sqrt(n + 1) - 1);

	std::vector<Pair> pairs(1 + n);
	pairs[0].point = vec(n, 0);
    for (std::size_t i=1; i<=n; ++i)
	{
		pairs[i].point = vec(n, d2);
		pairs[i].point[i - 1] = d1;
	}

	// Shift the simplex so its center of mass is at the domain center.
	const vec shift = center - compute_mean(pairs);
	for (Pair& pair : pairs)
	{
		pair.point = pair.point + shift;
		pair.val = function(pair.point);
	}

	return pairs;
}


Pair evaluate_in_domain(
	const Domain& domain,
	const Func& function,
	const vec& point
)
{
	Pair result;
	result.point = domain.project(point);
	result.val = function(result.point);
	return result;
}


void DeformPoly::optimization_step()
{
    std::size_t n = opt_ctxt_.domain->get_dim();

	// some refs for convinience
	vec& current = search_res_.point;
	double& current_value = search_res_.value;
	std::size_t& iterations = search_res_.iterations;
    auto& function = *(opt_ctxt_.function);

    if( iterations == 0 )
    {
        // initialize polygon vertices
        pairs_ = 
            simplex_init(
                n,
                fitting_vertex_dist(*opt_ctxt_.domain, n),
                function,
                opt_ctxt_.domain->center()
            );

        for (Pair& pair : pairs_)
        {
            pair = evaluate_in_domain(*opt_ctxt_.domain, function, pair.point);
        }
            
        // initial sort
        std::sort(pairs_.begin(), pairs_.end(), comp);

        current = pairs_[0].point;
	    current_value = pairs_[0].val;
    }


    // Centroid of every vertex except the worst one.
    vec mass_c(n, 0.0);
    for (std::size_t i = 0; i < n; ++i)
    {
        mass_c += pairs_[i].point;
    }
    mass_c = mass_c * (1.0 / n);

    // reflection
    Pair reflected = evaluate_in_domain(
        *opt_ctxt_.domain,
        function,
        mass_c + alpha_ * (mass_c - pairs_[n].point)
    );

    if (reflected.val < pairs_[0].val)
    {
        // expansion
        Pair expanded = evaluate_in_domain(
            *opt_ctxt_.domain,
            function,
            mass_c + gamma_ * (reflected.point - mass_c)
        );

        pairs_[n] = expanded.val < reflected.val ? expanded : reflected;
    }
    else if (reflected.val < pairs_[n - 1].val)
    {
        pairs_[n] = reflected;
    }
    else
    {
        const bool outside = reflected.val < pairs_[n].val;
        const vec& contraction_base = outside ? reflected.point : pairs_[n].point;

        // contraction
        Pair contracted = evaluate_in_domain(
            *opt_ctxt_.domain,
            function,
            mass_c + beta_ * (contraction_base - mass_c)
        );

        if ((outside && contracted.val <= reflected.val) ||
            (!outside && contracted.val < pairs_[n].val))
        {
            pairs_[n] = contracted;
        }
        else
        {
            // reduction: shrink every vertex except the best toward the best
            for (std::size_t i = 1; i <= n; ++i)
            {
                pairs_[i] = evaluate_in_domain(
                    *opt_ctxt_.domain,
                    function,
                    pairs_[0].point +
                        0.5 * (pairs_[i].point - pairs_[0].point)
                );
            }
        }
    }

    std::sort(pairs_.begin(), pairs_.end(), comp);

    current = pairs_[0].point;
    current_value = pairs_[0].val;
	++iterations;

    update_done();	
}

std::vector<vec> DeformPoly::get_poly() const
{
    std::vector<vec> res;
    
    for (const auto& p : pairs_)
        res.push_back(p.point);

    return res;
}






