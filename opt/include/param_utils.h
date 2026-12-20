#ifndef PARAM_UTILS_H
#define PARAM_UTILS_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "domains.h"
#include "funcs.h"


namespace param_utils
{

inline constexpr std::size_t kMaxDimension = 1000;
inline constexpr std::size_t kDefaultRandomIterations = 100000;
inline constexpr std::size_t kDefaultDeformIterations = 100;
inline constexpr std::size_t kDefaultRandomSleepMs = 50;
inline constexpr std::size_t kDefaultDeformSleepMs = 100;
inline constexpr double kDefaultAlpha = 1.0;
inline constexpr double kDefaultBeta = 0.5;
inline constexpr double kDefaultGamma = 2.0;
inline constexpr double kDefaultVertexDist = 1.0;


std::string trim(const std::string& text);

bool parse_size(const std::string& text, std::size_t& value);

bool parse_unsigned_int(const std::string& text, unsigned int& value);

bool parse_double(const std::string& text, double& value);

bool has_function(std::size_t dimension);

std::vector<Func*> matching_functions(std::size_t dimension);

bool make_rect(
    const vec& first,
    const vec& second,
    std::shared_ptr<Rect>& rect,
    std::string& error
);

} // namespace param_utils

#endif
