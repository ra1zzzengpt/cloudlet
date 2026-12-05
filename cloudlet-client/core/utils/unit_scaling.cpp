//
// Created by devnull on 13.12.2026.
//

#include <cmath>
#include <cloudlet-client/core/utils/unit_scaling.hpp>

namespace
{
    constexpr long double Kb = 1024.0;
    constexpr long double Mb = 1024.0 * 1024.0;
    constexpr long double Gb = 1024.0 * 1024.0 * 1024.0;
    constexpr long double Tb = 1024.0 * 1024.0 * 1024.0 * 1024.0;
}

UnitScale unit_scaling(const std::uintmax_t& size)
{
    if (size < Kb)
    {
        return UnitScale::create(Scale::Byte, size);
    }
    if (size < Mb)
    {
        return UnitScale::create(Scale::Kb, size / Kb);
    }
    if (size < Gb)
    {
        return UnitScale::create(Scale::Mb, size / Mb);
    }
    if (size < Tb)
    {
        return UnitScale::create(Scale::Gb, size / Gb);
    }
    return UnitScale::create(Scale::Tb, size / Tb);
}

std::string scale_to_string(Scale scale)
{
    switch (scale)
    {
        case Scale::Byte: return "Byte";
        case Scale::Kb: return "Kb";
        case Scale::Mb: return "Mb";
        case Scale::Gb: return "Gb";
        case Scale::Tb: return "Tb";
    }
    return "";
}
