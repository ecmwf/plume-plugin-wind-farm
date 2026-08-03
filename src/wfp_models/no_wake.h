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

#include "wfp_model.h"


namespace wind_farm_plugin {


/**
 * @brief Baseline wind farm model: turbines see the undisturbed wind of the host model.
 *
 * All behaviour is WFPModel's own default. Power is the turbine power curve applied to the local wind at each turbine,
 * with no wake deficit. Use it to get the power output of a farm without any assumption on its effect on the wind,
 * or as the upper-bound reference for wake models such as Jensen. One-way only (no coupling).
 */
class NoWake final : public WFPModel {

public:
    NoWake(const eckit::Configuration& conf);

    constexpr static const char* type() { return "no_wake"; }
};


}  // namespace wind_farm_plugin
