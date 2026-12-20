#pragma once

#include "esphome/components/pellas_x/pellas_x.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace pellas_x {

class PellasXSensor : public sensor::Sensor, public Parented<PellasX> {};

}  // namespace pellas_x
}  // namespace esphome
