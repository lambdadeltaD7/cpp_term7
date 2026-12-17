#include "params.h"

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "domains.h"
#include "funcs.h"


namespace
{

constexpr std::size_t kMaxDimension = 1000;
constexpr std::size_t kDefaultRandomIterations = 100000;
constexpr std::size_t kDefaultDeformIterations = 100;
constexpr double kDefaultAlpha = 1.0;
constexpr double kDefaultBeta = 0.5;
constexpr double kDefaultGamma = 2.0;
constexpr double kDefaultVertexDist = 1.0;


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


std::optional<std::string> read_line(
    std::istream& in,
    std::ostream& out,
    const std::string& prompt
)
{
    out << prompt;
    out.flush();

    std::string line;
    if (!std::getline(in, line))
    {
        return std::nullopt;
    }

    return trim(line);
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


std::optional<std::size_t> get_dim(std::istream& in, std::ostream& out)
{
    while (true)
    {
        const auto line = read_line(in, out, "Dimension: ");
        if (!line)
        {
            return std::nullopt;
        }

        std::size_t dimension = 0;
        if (!parse_size(*line, dimension) || dimension == 0)
        {
            out << "Dimension must be a positive integer.\n";
            continue;
        }

        if (dimension > kMaxDimension)
        {
            out << "Dimension must not exceed " << kMaxDimension << ".\n";
            continue;
        }

        return dimension;
    }
}


std::optional<vec> get_point(
    std::istream& in,
    std::ostream& out,
    std::size_t dimension,
    const std::string& label
)
{
    while (true)
    {
        const auto line = read_line(
            in,
            out,
            label + " (" + std::to_string(dimension) + " coordinates): "
        );
        if (!line)
        {
            return std::nullopt;
        }

        std::istringstream stream(*line);
        std::vector<std::string> tokens;
        std::string token;
        while (stream >> token)
        {
            tokens.push_back(token);
        }

        if (tokens.size() != dimension)
        {
            out << "Expected exactly " << dimension << " coordinates.\n";
            continue;
        }

        vec point;
        point.reserve(dimension);
        bool valid = true;

        for (const std::string& coordinate : tokens)
        {
            double value = 0.0;
            if (!parse_double(coordinate, value))
            {
                valid = false;
                break;
            }
            point.push_back(value);
        }

        if (!valid)
        {
            out << "All coordinates must be finite numbers.\n";
            continue;
        }

        return point;
    }
}


std::optional<std::shared_ptr<Rect>> get_borders(
    std::istream& in,
    std::ostream& out,
    std::size_t dimension
)
{
    while (true)
    {
        const auto first = get_point(in, out, dimension, "First point");
        if (!first)
        {
            return std::nullopt;
        }

        const auto second = get_point(in, out, dimension, "Second point");
        if (!second)
        {
            return std::nullopt;
        }

        vec lower(dimension);
        vec upper(dimension);
        bool non_degenerate = true;

        for (std::size_t i = 0; i < dimension; ++i)
        {
            lower[i] = std::min((*first)[i], (*second)[i]);
            upper[i] = std::max((*first)[i], (*second)[i]);

            if (lower[i] == upper[i])
            {
                non_degenerate = false;
            }
        }

        if (!non_degenerate)
        {
            out << "Every coordinate of the two points must differ.\n";
            continue;
        }

        return std::make_shared<Rect>(lower, upper);
    }
}


bool has_function(std::size_t dimension)
{
    for (const Func& function : funcs)
    {
        if (function.dim() > 0 &&
            static_cast<std::size_t>(function.dim()) == dimension)
        {
            return true;
        }
    }

    return false;
}


std::optional<Func*> get_function(
    std::istream& in,
    std::ostream& out,
    std::size_t dimension
)
{
    struct Match
    {
        std::size_t index;
        Func* function;
    };

    std::vector<Match> matches;
    for (std::size_t i = 0; i < funcs.size(); ++i)
    {
        if (funcs[i].dim() > 0 &&
            static_cast<std::size_t>(funcs[i].dim()) == dimension)
        {
            matches.push_back({i, &funcs[i]});
        }
    }

    if (matches.empty())
    {
        return static_cast<Func*>(nullptr);
    }

    out << "Available functions for dimension " << dimension << ":\n";
    for (std::size_t i = 0; i < matches.size(); ++i)
    {
        out << "  " << (i + 1) << ") function #" << matches[i].index
            << " (dim=" << dimension << ")\n";
    }

    while (true)
    {
        const auto line = read_line(
            in,
            out,
            "Select function [1-" + std::to_string(matches.size()) + "]: "
        );
        if (!line)
        {
            return std::nullopt;
        }

        std::size_t choice = 0;
        if (!parse_size(*line, choice) ||
            choice == 0 ||
            choice > matches.size())
        {
            out << "Enter a number from 1 to " << matches.size() << ".\n";
            continue;
        }

        return matches[choice - 1].function;
    }
}


std::optional<MethodKind> get_method(std::istream& in, std::ostream& out)
{
    out << "Available methods:\n"
        << "  1) Random search\n"
        << "  2) Deformable polyhedron\n";

    while (true)
    {
        const auto line = read_line(in, out, "Select method [1-2]: ");
        if (!line)
        {
            return std::nullopt;
        }

        std::size_t choice = 0;
        if (!parse_size(*line, choice) || choice == 0 || choice > 2)
        {
            out << "Enter 1 or 2.\n";
            continue;
        }

        return choice == 1
            ? MethodKind::RandomSearch
            : MethodKind::DeformPoly;
    }
}


std::optional<std::size_t> get_max_iterations(
    std::istream& in,
    std::ostream& out,
    std::size_t default_value
)
{
    while (true)
    {
        const auto line = read_line(
            in,
            out,
            "Maximum iterations [press Enter for default: " +
                std::to_string(default_value) + "]: "
        );
        if (!line)
        {
            return std::nullopt;
        }

        if (line->empty())
        {
            return default_value;
        }

        std::size_t iterations = 0;
        if (!parse_size(*line, iterations) || iterations == 0)
        {
            out << "Maximum iterations must be a positive integer "
                   "or empty for the default.\n";
            continue;
        }

        return iterations;
    }
}


std::optional<RandomSearchParams> get_random_params(
    std::istream& in,
    std::ostream& out
)
{
    RandomSearchParams params;

    const auto iterations = get_max_iterations(
        in,
        out,
        kDefaultRandomIterations
    );
    if (!iterations)
    {
        return std::nullopt;
    }
    params.max_iterations = *iterations;

    while (true)
    {
        const auto line = read_line(
            in,
            out,
            "Random seed [press Enter for a random seed]: "
        );
        if (!line)
        {
            return std::nullopt;
        }

        if (line->empty())
        {
            std::random_device device;
            params.seed = device();
            return params;
        }

        if (!parse_unsigned_int(*line, params.seed))
        {
            out << "Seed must be a non-negative integer that fits in "
                   "unsigned int, or empty for a random seed.\n";
            continue;
        }

        return params;
    }
}


std::string double_prompt(const std::string& name, double default_value)
{
    std::ostringstream prompt;
    prompt << name << " [press Enter for default: " << default_value << "]: ";
    return prompt.str();
}


std::optional<double> get_positive_double(
    std::istream& in,
    std::ostream& out,
    const std::string& name,
    double default_value
)
{
    while (true)
    {
        const auto line = read_line(
            in,
            out,
            double_prompt(name, default_value)
        );
        if (!line)
        {
            return std::nullopt;
        }

        if (line->empty())
        {
            return default_value;
        }

        double value = 0.0;
        if (!parse_double(*line, value) || value <= 0.0)
        {
            out << name << " must be a finite number greater than 0 "
                   "or empty for the default.\n";
            continue;
        }

        return value;
    }
}


std::optional<DeformPolyParams> get_deform_params(
    std::istream& in,
    std::ostream& out
)
{
    DeformPolyParams params;

    const auto iterations = get_max_iterations(
        in,
        out,
        kDefaultDeformIterations
    );
    if (!iterations)
    {
        return std::nullopt;
    }
    params.max_iterations = *iterations;

    const auto alpha = get_positive_double(
        in,
        out,
        "alpha",
        kDefaultAlpha
    );
    if (!alpha)
    {
        return std::nullopt;
    }
    params.alpha = *alpha;

    while (true)
    {
        const auto line = read_line(
            in,
            out,
            double_prompt("beta (0 < beta < 1)", kDefaultBeta)
        );
        if (!line)
        {
            return std::nullopt;
        }

        if (line->empty())
        {
            params.beta = kDefaultBeta;
            break;
        }

        double value = 0.0;
        if (!parse_double(*line, value) || value <= 0.0 || value >= 1.0)
        {
            out << "beta must be a finite number strictly between 0 and 1 "
                   "or empty for the default.\n";
            continue;
        }

        params.beta = value;
        break;
    }

    while (true)
    {
        const auto line = read_line(
            in,
            out,
            double_prompt("gamma (gamma > 1)", kDefaultGamma)
        );
        if (!line)
        {
            return std::nullopt;
        }

        if (line->empty())
        {
            params.gamma = kDefaultGamma;
            break;
        }

        double value = 0.0;
        if (!parse_double(*line, value) || value <= 1.0)
        {
            out << "gamma must be a finite number greater than 1 "
                   "or empty for the default.\n";
            continue;
        }

        params.gamma = value;
        break;
    }

    const auto vertex_dist = get_positive_double(
        in,
        out,
        "vertex_dist",
        kDefaultVertexDist
    );
    if (!vertex_dist)
    {
        return std::nullopt;
    }
    params.vertex_dist = *vertex_dist;

    return params;
}

} // namespace


std::optional<OptimizationParams> get_params(std::istream& in, std::ostream& out)
{
    while (true)
    {
        const auto dimension = get_dim(in, out);
        if (!dimension)
        {
            return std::nullopt;
        }

        if (!has_function(*dimension))
        {
            out << "No functions with dimension " << *dimension
                << " are available. Try another dimension.\n";
            continue;
        }

        const auto domain = get_borders(in, out, *dimension);
        if (!domain)
        {
            return std::nullopt;
        }

        const auto function = get_function(in, out, *dimension);
        if (!function)
        {
            return std::nullopt;
        }

        if (*function == nullptr)
        {
            out << "No functions with dimension " << *dimension
                << " are available. Try another dimension.\n";
            continue;
        }

        const auto method = get_method(in, out);
        if (!method)
        {
            return std::nullopt;
        }

        OptimizationParams params;
        params.domain = *domain;
        params.function = *function;
        params.method = *method;

        if (*method == MethodKind::RandomSearch)
        {
            const auto random_params = get_random_params(in, out);
            if (!random_params)
            {
                return std::nullopt;
            }
            params.random_search = *random_params;
        }
        else
        {
            const auto deform_params = get_deform_params(in, out);
            if (!deform_params)
            {
                return std::nullopt;
            }
            params.deform_poly = *deform_params;
        }

        return params;
    }
}
