#pragma once

#include "esphome/components/pellas_x/pellas_x.h"
#include "esphome/components/number/number.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"

namespace esphome {
namespace pellas_x {

/// Débit de la vis 1 en kg/h, sauvegardé en flash et relu par le composant
/// principal pour calculer la consommation.
class PellasXDebitNumber : public number::Number, public Component, public Parented<PellasX> {
 public:
  void setup() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA - 1.0f; }
  void set_initial_value(float v) { this->initial_value_ = v; }

 protected:
  void control(float value) override;

  float initial_value_{2.5f};
  ESPPreferenceObject pref_;
};

}  // namespace pellas_x
}  // namespace esphome
