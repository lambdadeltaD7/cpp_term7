#include <vector>
#include <functional>
#include <string>
#include "domains.h"

using vec = std::vector<double>;

#ifndef FUNC_H
#define FUNC_H


class Func
{
private:
	int dim_;	
	std::function<double(const vec&)> callable_;
	std::function<vec(const Rect&)> find_min_;
	std::string str_;
public:
	Func
	(
		int dim,
		std::function<double(const vec&)> callable,
		std::function<vec(const Rect&)> find_min,
		const std::string& str
	):
		dim_{dim},
		callable_{callable},
		find_min_(find_min),
		str_{str}
	{};

    double operator()(const vec& point) const
	{
		return callable_(point);
	}

	vec find_min(const Rect& domain) const
	{
		return find_min_(domain);
	}	
	
	int dim() const
	{
		return dim_;
	}

	std::string to_str() const
	{
		return str_;
	}
};

extern std::vector<Func> funcs;

#endif
