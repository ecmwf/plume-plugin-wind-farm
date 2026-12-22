/**
 * (C) Copyright 2025- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities
 * granted to it by virtue of its status as an intergovernmental organisation
 * nor does it submit to any jurisdiction.
 */

#pragma once

#include "eckit/config/Configuration.h"

#include "../wind_map.h"
#include "../wind_turbine.h"
#include "wfp_model.h"


namespace wind_farm_plugin {

class JensenModel final : public WFPModel {

public:
    JensenModel(const eckit::Configuration& conf);

    /**
     * @brief Computes wind speed at given points
     *
     * @param avgWind
     * @param windFarm
     * @param points
     * @return std::vector<WindPoint>
     */
    std::vector<WindPoint> computeWindAtPoints(const WindMap& wMap, const WindFarm& windFarm,
                                               const std::vector<std::unique_ptr<LatLonPoint>>& points) const override;

    /**
     * @brief class name
     *
     * @return constexpr const char*
     */
    static const char* type() { return "jensen"; }

protected:
    /// Wind at each local turbine, reduced by the analytic wake deficit.
    std::vector<WindPoint> computeWindAtTurbines(const WindMap& wMap, const WindFarm& windFarm) const override;

private:
    // wake expansion factor
    double kw_;

    /**
     * @brief Quantities the wake formula needs that don't vary across query points within one call.
     *
     * @todo PLUME-101: turbinePositions is rebuilt on every call although turbines don't move during a run.
     */
    struct WakeContext {
        Vec3 ambientWind;         // undisturbed wind (u, v, 0), before any turbine's wake reduces it
        Vec3 windDirection;       // unit vector along ambientWind
        Vec3 crossWindDirection;  // unit vector perpendicular to windDirection — the wake-width axis

        // Local map-projection origin (farm average lat/lon), all Cartesian positions are relative to it
        LatLonPoint wfCenter{0.0, 0.0};  // LatLonPoint has no default ctor — overwritten in buildWakeContext()

        // windTurbinesGlobal() in local (x, y) metres
        std::vector<Vec3> turbinePositions;
    };

    WakeContext buildWakeContext(const WindMap& wMap, const WindFarm& windFarm) const;

    /// The analytic wake-deficit formula at a single point, whether a turbine or an arbitrary location.
    WindPoint windAfterWakeAt(const WakeContext& ctx, const LatLonPoint& p,
                              const std::vector<std::unique_ptr<WindTurbine>>& globalTurbines) const;
};


}  // namespace wind_farm_plugin
