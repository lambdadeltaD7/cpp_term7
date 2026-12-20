#include "funcs.h"

#include <algorithm>


namespace
{

vec clamp_to_domain(const Rect& domain, vec point)
{
	const vec lower = domain.lower();
	const vec upper = domain.upper();

	for (std::size_t i = 0;
		 i < point.size() && i < lower.size() && i < upper.size();
		 ++i)
	{
		point[i] = std::max(lower[i], std::min(upper[i], point[i]));
	}

	return point;
}


vec find_f5_min(const Rect& domain)
{
	return clamp_to_domain(domain, vec{1.0, -2.0});
}


vec find_f6_min(const Rect& domain)
{
	return clamp_to_domain(domain, vec{-1.0, 0.5, 3.0});
}

} // namespace


Func f1(
	2,
	[](const vec& x){
		return x[0] * x[0] + x[1] * x[1];
	},
	[](const Rect& r){
		return vec{0.0, 0.0};
	},
	"f1(x) = x0^2 + x1^2"
	
);


Func f2(
	2,
	[](const vec& x){
		return 100.0 * std::pow(x[1] - x[0] * x[0], 2)
			 + std::pow(1.0 - x[0], 2);
	},
	[](const Rect& r){
		return vec{0.0, 0.0};
	},
	"f2(x) = 100*(x1 - x0^2)^2 + (1 - x0)^2"
	
);


Func f3(
	3,
	[](const vec& x){
		return x[0] * x[0] + x[1] * x[1] - x[2] * x[2];
	},
	[](const Rect& r){
		return vec{0.0, 0.0, 0.0};
	},
	"f3(x) = x0^2 + x1^2 - x2^2"
	
);


Func f4(
	3,
	[](const vec& x){
		return std::pow(x[0] - 1.0, 2)
			 + std::pow(x[1] + 2.0, 2)
			 + std::pow(x[2] - 0.5, 2);
	},
	[](const Rect& r){
		return vec{0.0, 0.0, 0.0};
	},
	"f4(x) = (x0 - 1)^2 + (x1 + 2)^2 + (x2 - 0.5)^2"
	
);


Func f5(
	2,
	[](const vec& x){
		return 2.0 * std::pow(x[0] - 1.0, 2)
			 + 3.0 * std::pow(x[1] + 2.0, 2) + 5.0;
	},
	find_f5_min,
	"f5(x) = 2*(x0 - 1)^2 + 3*(x1 + 2)^2 + 5"
);


Func f6(
	3,
	[](const vec& x){
		return std::pow(x[0] + 1.0, 2)
			 + 4.0 * std::pow(x[1] - 0.5, 2)
			 + 2.0 * std::pow(x[2] - 3.0, 2);
	},
	find_f6_min,
	"f6(x) = (x0 + 1)^2 + 4*(x1 - 0.5)^2 + 2*(x2 - 3)^2"
);


std::vector<Func> funcs{f1, f2, f3, f4, f5, f6};

