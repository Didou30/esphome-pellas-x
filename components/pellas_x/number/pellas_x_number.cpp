#include "pellas_x_number.h"
#include "esphome/core/log.h"

namespace esphome {
namespace pellas_x {

static const char *const TAG = "pellas_x.number";

void PellasXDebitNumber::setup() {
  this->pref_ = global_preferences->make_preference<float>(this->get_object_id_hash());
  float value = this->initial_value_;
  this->pref_.load(&value);
  this->publish_state(value);
  this->parent_->set_debit_vis1(value);
}

void PellasXDebitNumber::control(float value) {
  this->publish_state(value);
  this->parent_->set_debit_vis1(value);
  this->pref_.save(&value);
}

void PellasXDebitNumber::dump_config() {
  LOG_NUMBER("", "Débit de la vis 1", this);
  ESP_LOGCONFIG(TAG, "  Valeur restaurée : %.1f kg/h", this->parent_->get_debit_vis1());
}

}  // namespace pellas_x
}  // namespace esphome
