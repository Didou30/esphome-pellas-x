#pragma once

#include "esphome/components/pellas_x/pellas_x.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace pellas_x {

class PellasXBinarySensor : public binary_sensor::BinarySensor, public Parented<PellasX> {};

}  // namespace pellas_x
}  // namespace esphome
