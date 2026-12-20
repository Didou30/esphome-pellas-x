#pragma once

#include "esphome/components/pellas_x/pellas_x.h"
#include "esphome/components/button/button.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace pellas_x {

/// Bouton de remise à zéro du cumul de marche de la vis 1.
class PellasXResetButton : public button::Button, public Parented<PellasX> {
 protected:
  void press_action() override { this->parent_->reset_vis1_runtime(); }
};

}  // namespace pellas_x
}  // namespace esphome
