#ifndef CLOUDLET_UNIT_SCALING_HPP
#define CLOUDLET_UNIT_SCALING_HPP

#include <cstdint>
#include <iomanip>
#include <string>
#include <sstream>

enum class Scale : std::uint64_t
{
    Byte,
    Kb,
    Mb,
    Gb,
    Tb
};

std::string scale_to_string(Scale scale);

struct UnitScale
{
    Scale scale;
    double value;

    [[nodiscard]] std::string to_string() const
    {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(2) << value << " " << scale_to_string(scale);
        return ss.str();
    }

    static UnitScale create (Scale scale, double value)
    {
        return UnitScale(scale, value);
    }
};

UnitScale unit_scaling(const std::uintmax_t& size);

#endif //CLOUDLET_UNIT_SCALING_HPP
