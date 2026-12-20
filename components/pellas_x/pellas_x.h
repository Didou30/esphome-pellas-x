#pragma once

#include <vector>
#include "esphome/core/component.h"
#include "esphome/core/automation.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace pellas_x {

// --- Trame Plum ecoNET : 0x68 | longueur LE16 | ... | XOR8 | 0x16 -----------
static const uint8_t FRAME_START = 0x68;
static const uint8_t FRAME_END = 0x16;
static const uint16_t FRAME_MIN = 10;
static const uint16_t FRAME_MAX = 1000;
static const uint16_t BUFFER_MAX = 2048;

static const uint16_t STATUS_LEN = 332;
static const uint16_t PARAM_LEN = 777;
static const uint8_t PARAM_COUNT = 255;
static const uint16_t PARAM_OFFSET = 10;

// --- Offsets décodés par observation sur une carte R.Control Touch ----------
static const size_t OFF_PHASE = 40;
static const size_t OFF_SORTIES = 41;
static const size_t OFF_SORTIES_44 = 44;
static const size_t OFF_FLAMME = 89;
static const size_t OFF_TEMP_EAU = 93;
static const size_t OFF_TEMP_CT4 = 97;
static const size_t OFF_VENTILATEUR = 248;
static const size_t OFF_PUISSANCE = 260;

// --- Bits de l'octet 41 (décodés les 19 et 20/12/2026) ---------------------
static const uint8_t BIT_VENTILATEUR = 0x01;
static const uint8_t BIT_VIS1 = 0x02;
static const uint8_t BIT_VIS2 = 0x04;
static const uint8_t BIT_BOUGIE = 0x10;

enum PellasXSensorType : uint8_t {
  SENSOR_TEMP_EAU = 0,
  SENSOR_TEMP_CT4,
  SENSOR_FLAMME,
  SENSOR_PUISSANCE,
  SENSOR_VENTILATEUR,
  SENSOR_TRAMES,
  SENSOR_VIS1_RUNTIME,
  SENSOR_CONSO_KG,
  SENSOR_ENERGIE_KWH,
  SENSOR_DEBIT_INSTANTANE,
  SENSOR_TYPE_COUNT,
};

enum PellasXBinarySensorType : uint8_t {
  BINARY_VIS1 = 0,
  BINARY_VIS2,
  BINARY_BOUGIE,
  BINARY_VENTILATEUR,
  BINARY_TYPE_COUNT,
};

enum PellasXTextSensorType : uint8_t {
  TEXT_PHASE = 0,
  TEXT_SORTIES,
  TEXT_SORTIES_44,
  TEXT_ETAT,
  TEXT_TYPE_COUNT,
};

class PellasXSensor;
class PellasXBinarySensor;
class PellasXTextSensor;

/// Écoute le bus RS485 du brûleur et distribue les valeurs aux entités filles.
/// Le composant ne transmet jamais rien sur le bus.
class PellasX : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void set_sensor(PellasXSensorType type, PellasXSensor *s) { this->sensors_[type] = s; }
  void set_binary_sensor(PellasXBinarySensorType type, PellasXBinarySensor *s) { this->binary_sensors_[type] = s; }
  void set_text_sensor(PellasXTextSensorType type, PellasXTextSensor *s) { this->text_sensors_[type] = s; }

  void set_seuil_flamme(float v) { this->seuil_flamme_ = v; }
  void set_pci(float v) { this->pci_ = v; }
  void set_publish_interval(uint32_t ms) { this->publish_interval_ = ms; }
  void set_debug_octets(bool v) { this->debug_octets_ = v; }
  void set_debug_phase(bool v) { this->debug_phase_ = v; }

  void set_debit_vis1(float kg_h) { this->debit_vis1_ = kg_h; }
  float get_debit_vis1() const { return this->debit_vis1_; }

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

  void publish_sensor_(PellasXSensorType type, float value);
  void publish_binary_(PellasXBinarySensorType type, bool value);
  void publish_text_(PellasXTextSensorType type, const std::string &value);
  void publish_bits_(PellasXTextSensorType type, uint8_t value, int &last);

  static float read_f32_(const uint8_t *f, size_t offset);
  static bool plausible_(float v, float limit);
  static const char *phase_name_(uint8_t phase);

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
  float pci_{4.8f};
  float debit_vis1_{2.5f};
  uint32_t publish_interval_{5000};
  bool debug_octets_{false};
  bool debug_phase_{false};

  ESPPreferenceObject pref_;

  CallbackManager<void(uint8_t, uint8_t, uint8_t)> parameter_change_callback_{};
  CallbackManager<void(uint8_t, uint8_t)> screen_write_callback_{};

  PellasXSensor *sensors_[SENSOR_TYPE_COUNT]{};
  PellasXBinarySensor *binary_sensors_[BINARY_TYPE_COUNT]{};
  PellasXTextSensor *text_sensors_[TEXT_TYPE_COUNT]{};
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

template<typename... Ts> class ResetRuntimeAction : public Action<Ts...>, public Parented<PellasX> {
 public:
  void play(Ts... x) override { this->parent_->reset_vis1_runtime(); }
};

}  // namespace pellas_x
}  // namespace esphome
