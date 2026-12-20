#pragma once

#include <vector>
#include "esphome/core/component.h"
#include "esphome/core/automation.h"
#include "esphome/core/preferences.h"
#include "esphome/components/uart/uart.h"
#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif
#ifdef USE_BINARY_SENSOR
#include "esphome/components/binary_sensor/binary_sensor.h"
#endif
#ifdef USE_TEXT_SENSOR
#include "esphome/components/text_sensor/text_sensor.h"
#endif

namespace esphome {
namespace pellas_x {

// Trame Plum ecoNET : 0x68 | longueur LE16 | ... | XOR8 | 0x16
static const uint8_t FRAME_START = 0x68;
static const uint8_t FRAME_END = 0x16;
static const uint16_t FRAME_MIN = 10;
static const uint16_t FRAME_MAX = 1000;
static const uint16_t BUFFER_MAX = 2048;

static const uint16_t STATUS_LEN = 332;   // trame d'état du régulateur
static const uint16_t PARAM_LEN = 777;    // table des 255 paramètres
static const uint8_t PARAM_COUNT = 255;
static const uint16_t PARAM_OFFSET = 10;  // premier octet de la table

// Offsets décodés par observation sur une carte R.Control Touch
static const size_t OFF_PHASE = 40;        // code de phase
static const size_t OFF_SORTIES = 41;      // bits des sorties (vis, bougie, ventilateur)
static const size_t OFF_SORTIES_44 = 44;   // recopie partielle, conservée pour comparaison
static const size_t OFF_FLAMME = 89;       // float
static const size_t OFF_TEMP_EAU = 93;     // float
static const size_t OFF_TEMP_CT4 = 97;     // float, sonde CT4 du brûleur
static const size_t OFF_VENTILATEUR = 248; // octet, pourcentage
static const size_t OFF_PUISSANCE = 260;   // float

// Bits de l'octet 41
static const uint8_t BIT_VENTILATEUR = 0x01;
static const uint8_t BIT_VIS1 = 0x02;
static const uint8_t BIT_VIS2 = 0x04;
static const uint8_t BIT_BOUGIE = 0x10;

class PellasX : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

#ifdef USE_SENSOR
  void set_temp_eau(sensor::Sensor *s) { this->temp_eau_ = s; }
  void set_temp_ct4(sensor::Sensor *s) { this->temp_ct4_ = s; }
  void set_flamme(sensor::Sensor *s) { this->flamme_ = s; }
  void set_puissance(sensor::Sensor *s) { this->puissance_ = s; }
  void set_ventilateur(sensor::Sensor *s) { this->ventilateur_ = s; }
  void set_trames(sensor::Sensor *s) { this->trames_ = s; }
  void set_vis1_runtime(sensor::Sensor *s) { this->vis1_runtime_ = s; }
#endif
#ifdef USE_BINARY_SENSOR
  void set_vis1(binary_sensor::BinarySensor *s) { this->vis1_ = s; }
  void set_vis2(binary_sensor::BinarySensor *s) { this->vis2_ = s; }
  void set_bougie(binary_sensor::BinarySensor *s) { this->bougie_ = s; }
  void set_ventilateur_marche(binary_sensor::BinarySensor *s) { this->ventilateur_marche_ = s; }
#endif
#ifdef USE_TEXT_SENSOR
  void set_phase(text_sensor::TextSensor *s) { this->phase_ = s; }
  void set_sorties(text_sensor::TextSensor *s) { this->sorties_ = s; }
  void set_sorties_44(text_sensor::TextSensor *s) { this->sorties_44_ = s; }
  void set_etat(text_sensor::TextSensor *s) { this->etat_ = s; }
#endif

  void set_seuil_flamme(float v) { this->seuil_flamme_ = v; }
  void set_publish_interval(uint32_t ms) { this->publish_interval_ = ms; }
  void set_debug_octets(bool v) { this->debug_octets_ = v; }
  void set_debug_phase(bool v) { this->debug_phase_ = v; }

  void add_on_parameter_change_callback(std::function<void(uint8_t, uint8_t, uint8_t)> &&cb) {
    this->parameter_change_callback_.add(std::move(cb));
  }
  void add_on_screen_write_callback(std::function<void(uint8_t, uint8_t)> &&cb) {
    this->screen_write_callback_.add(std::move(cb));
  }

  /// Remet à zéro le cumul de marche de la vis 1.
  void reset_vis1_runtime();
  /// Valeur d'un paramètre de la dernière table reçue, -1 si inconnue.
  int get_parameter(uint8_t index) const;

 protected:
  void read_uart_();
  void parse_buffer_();
  bool frame_valid_(const uint8_t *f, uint16_t len) const;
  void handle_frame_(const uint8_t *f, uint16_t len);
  void handle_status_(const uint8_t *f);
  void handle_param_table_(const uint8_t *f);
  void handle_screen_cmd_(const uint8_t *f, uint16_t len);
  void log_octets_(const uint8_t *f);
  void log_phase_dump_(const uint8_t *f, uint8_t phase);
  void accumulate_runtime_();
  void publish_counters_();
  void save_runtime_();
  static float read_f32_(const uint8_t *f, size_t offset);
  static bool plausible_(float v, float limit);
  static const char *phase_name_(uint8_t phase);
#ifdef USE_BINARY_SENSOR
  static void publish_bit_(binary_sensor::BinarySensor *s, bool value);
#endif
#ifdef USE_TEXT_SENSOR
  static void publish_bits_(text_sensor::TextSensor *s, uint8_t value, int &last);
#endif

  std::vector<uint8_t> buffer_;
  std::vector<uint8_t> param_snapshot_;
  std::vector<uint8_t> status_snapshot_;
  bool param_have_{false};
  bool status_have_{false};

  uint32_t frame_count_{0};
  uint32_t vis1_runtime_ms_{0};
  uint32_t last_runtime_tick_{0};
  uint32_t last_publish_{0};
  uint32_t last_save_{0};
  int last_phase_{-1};
  int last_sorties_{-1};
  int last_sorties_44_{-1};
  bool vis1_state_{false};

  float seuil_flamme_{30.0f};
  uint32_t publish_interval_{5000};
  bool debug_octets_{false};
  bool debug_phase_{false};

  ESPPreferenceObject pref_;

  CallbackManager<void(uint8_t, uint8_t, uint8_t)> parameter_change_callback_{};
  CallbackManager<void(uint8_t, uint8_t)> screen_write_callback_{};

#ifdef USE_SENSOR
  sensor::Sensor *temp_eau_{nullptr};
  sensor::Sensor *temp_ct4_{nullptr};
  sensor::Sensor *flamme_{nullptr};
  sensor::Sensor *puissance_{nullptr};
  sensor::Sensor *ventilateur_{nullptr};
  sensor::Sensor *trames_{nullptr};
  sensor::Sensor *vis1_runtime_{nullptr};
#endif
#ifdef USE_BINARY_SENSOR
  binary_sensor::BinarySensor *vis1_{nullptr};
  binary_sensor::BinarySensor *vis2_{nullptr};
  binary_sensor::BinarySensor *bougie_{nullptr};
  binary_sensor::BinarySensor *ventilateur_marche_{nullptr};
#endif
#ifdef USE_TEXT_SENSOR
  text_sensor::TextSensor *phase_{nullptr};
  text_sensor::TextSensor *sorties_{nullptr};
  text_sensor::TextSensor *sorties_44_{nullptr};
  text_sensor::TextSensor *etat_{nullptr};
#endif
};

class ParameterChangeTrigger : public Trigger<uint8_t, uint8_t, uint8_t> {
 public:
  explicit ParameterChangeTrigger(PellasX *parent) {
    parent->add_on_parameter_change_callback(
        [this](uint8_t index, uint8_t ancienne, uint8_t nouvelle) { this->trigger(index, ancienne, nouvelle); });
  }
};

class ScreenWriteTrigger : public Trigger<uint8_t, uint8_t> {
 public:
  explicit ScreenWriteTrigger(PellasX *parent) {
    parent->add_on_screen_write_callback([this](uint8_t index, uint8_t valeur) { this->trigger(index, valeur); });
  }
};

template<typename... Ts> class ResetRuntimeAction : public Action<Ts...> {
 public:
  explicit ResetRuntimeAction(PellasX *parent) : parent_(parent) {}
  void play(Ts... x) override { this->parent_->reset_vis1_runtime(); }

 protected:
  PellasX *parent_;
};

}  // namespace pellas_x
}  // namespace esphome
