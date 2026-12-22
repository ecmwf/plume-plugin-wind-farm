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

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "eckit/config/Configuration.h"

#include "../wind_map.h"
#include "../wind_turbine.h"
#include "wfp_model.h"


namespace wind_farm_plugin {

/**
 * @brief Implicit wind farm parametrisation: raises the host model's surface roughness length where turbines are.
 *
 * Only the surface roughness length for momentum should be touched here — not for heat/moisture.
 *
 * Two-way coupling model. Each grid cell with local turbines gets an effective farm roughness, following Frandsen
 * (1992, J. Wind Eng. Ind. Aerod. 39, Eq. 24-31), blended into the host's background z0m by rotor coverage:
 *
 * @code
 *   lambda        = sum_i( Ct_i(v)/2 * A_rotor_i ) / x^2          (x: local turbine spacing)
 *   wf_roughness  = h_hub * exp(-kappa / sqrt((kappa / ln(h_hub / z0_background))^2 + lambda))
 *   wf_fraction   = min(1, sum_i A_rotor_i / A_cell)
 *   z0m[cell]     = wf_fraction * wf_roughness + (1 - wf_fraction) * z0m[cell]
 * @endcode
 *
 * h_hub is the drag-weighted mean hub height of the cell's turbines. The background term makes an idle farm
 * (lambda -> 0, e.g. below cut-in) return exactly z0_background rather than 0.
 *
 * Time-invariant quantities (turbine grouping, A_cell, x^2, wf_fraction) are cached by initialiseCoupling();
 * wf_roughness is recomputed at every applyCoupling() from the current wind. It only varies continuously with wind
 * if the turbines' thrust curve is tabular: a "constant" Ct curve only changes at cut-in/cut-out.
 *
 * Optional config key `wf_roughness_constant` replaces the dynamic wf_roughness with a fixed value (still blended by
 * wf_fraction), to compare with studies that impose one (Keith et al. 2004; Kirk-Davidoff & Keith 2008; Wang & Prinn
 * 2010). Needs no turbine spacing, so single-turbine farms are only valid in this mode.
 *
 * Wind at turbines and points is not overridden: the host's diffusion scheme already sees the farm through the
 * written z0m, so reading the local wind directly is the right input for power, with no analytic wake correction.
 *
 * @note Beyond Frandsen's single-type, infinite regular array: Ct(v) taken live from each thrust curve, several
 * turbines per cell (drag-weighted h_hub), and the fractional blend with the background z0m. The blend assumes the
 * farm is spread uniformly over the whole cell and its surface types (sea, land, ...); to be refined.
 */
class SurfaceRoughness final : public WFPModel {

public:
    SurfaceRoughness(const eckit::Configuration& conf);

    bool supportsCoupling() const override { return true; }

    void initialiseCoupling(const WindFarm& windFarm, const WindMap& wMap) override;

    void applyCoupling(const WindMap& wMap, const WindFarm& windFarm,
                       plume::data::ModelDataView& modelData) const override;

    const std::string& couplingTargetParam() const override { return targetParam_; }

    static const char* type() { return "roughness"; }

private:
    /**
     * @brief Per-grid-cell quantities cached once by initialiseCoupling() — time-invariant for the run.
     *
     * @todo `fraction` is clamped to [0,1] (see initialiseCoupling()) because its numerator (rotor swept area, a
     * vertical cross-section) and denominator (cell area, a horizontal footprint) are not the same kind of
     * quantity — their ratio isn't inherently bounded like a real ground-coverage fraction is, and exceeds 1 for
     * large rotors and/or many turbines sharing a coarse cell. The clamp keeps the blend well-defined, but
     * doesn't resolve whether rotor swept area is the right numerator at all.
     */
    struct CellData {
        double area               = 0.0;  ///< A_cell (host grid), m^2 — used only for `fraction`.
        double turbineSpacingArea = 0.0;  ///< Frandsen's x^2 (farm-internal spacing), m^2. Unused when constant mode.
        double fraction           = 0.0;  ///< wf_fraction = min(1, sum(A_rotor,i) / A_cell).
    };

    std::string targetParam_;  ///< Writable model parameter written back to, default "z0m".

    double kappa_ = 0.4;  ///< Von Karman constant.

    std::optional<double> wfRoughnessConstant_;  ///< Replaces the dynamic formula when set.

    /**
     * @brief Keyed by nearestPointID; every grid point with >=1 local turbine.
     *
     * @warning The dynamic (non-constant) mode only does not support a single-turbine wind farm because Frandsen's
     *          array framework doesn't extend to N=1.
     */
    std::map<size_t, CellData> cellData_;

    /// Same keys as cellData_: turbines grouped by grid point. Cached once by initialiseCoupling() and reused
    /// by applyCoupling() — turbine-to-point assignment is invariant for the run.
    std::map<size_t, std::vector<const WindTurbine*>> turbinesByPoint_;
};


}  // namespace wind_farm_plugin
