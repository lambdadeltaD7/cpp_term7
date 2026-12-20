#include "param_utils.h"

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <limits>


namespace param_utils
{

std::string trim(const std::string& text)
{
    const std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
    {
        return {};
    }

    const std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}


bool parse_size(const std::string& text, std::size_t& value)
{
    if (text.empty())
    {
        return false;
    }

    for (const unsigned char ch : text)
    {
        if (ch < '0' || ch > '9')
        {
            return false;
        }
    }

    unsigned long long parsed = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto result = std::from_chars(begin, end, parsed);

    if (result.ec != std::errc{} || result.ptr != end)
    {
        return false;
    }

    if (parsed > std::numeric_limits<std::size_t>::max())
    {
        return false;
    }

    value = static_cast<std::size_t>(parsed);
    return true;
}


bool parse_unsigned_int(const std::string& text, unsigned int& value)
{
    if (text.empty())
    {
        return false;
    }

    for (const unsigned char ch : text)
    {
        if (ch < '0' || ch > '9')
        {
            return false;
        }
    }

    unsigned long long parsed = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto result = std::from_chars(begin, end, parsed);

    if (result.ec != std::errc{} || result.ptr != end)
    {
        return false;
    }

    if (parsed > std::numeric_limits<unsigned int>::max())
    {
        return false;
    }

    value = static_cast<unsigned int>(parsed);
    return true;
}


bool parse_double(const std::string& text, double& value)
{
    if (text.empty())
    {
        return false;
    }

    errno = 0;
    char* end = nullptr;
    const double parsed = std::strtod(text.c_str(), &end);

    if (end == text.c_str() || *end != '\0' || errno == ERANGE)
    {
        return false;
    }

    if (!std::isfinite(parsed))
    {
        return false;
    }

    value = parsed;
    return true;
}


bool has_function(std::size_t dimension)
{
    return !matching_functions(dimension).empty();
}


std::vector<Func*> matching_functions(std::size_t dimension)
{
    std::vector<Func*> matches;

    for (Func& function : funcs)
    {
        if (function.dim() > 0 &&
            static_cast<std::size_t>(function.dim()) == dimension)
        {
            matches.push_back(&function);
        }
    }

    return matches;
}


bool make_rect(
    const vec& first,
    const vec& second,
    std::shared_ptr<Rect>& rect,
    std::string& error
)
{
    if (first.empty() || first.size() != second.size())
    {
        error = "Points must have the same positive dimension.";
        return false;
    }

    const std::size_t dimension = first.size();
    vec lower(dimension);
    vec upper(dimension);

    for (std::size_t i = 0; i < dimension; ++i)
    {
        lower[i] = std::min(first[i], second[i]);
        upper[i] = std::max(first[i], second[i]);

        if (lower[i] == upper[i])
        {
            error = "Every coordinate of the two points must differ.";
            return false;
        }
    }

    rect = std::make_shared<Rect>(lower, upper);
    return true;
}

} // namespace param_utils
