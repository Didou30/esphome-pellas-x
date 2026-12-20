#pragma once

#include "esphome/components/pellas_x/pellas_x.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace pellas_x {

class PellasXTextSensor : public text_sensor::TextSensor, public Parented<PellasX> {};

}  // namespace pellas_x
}  // namespace esphome
