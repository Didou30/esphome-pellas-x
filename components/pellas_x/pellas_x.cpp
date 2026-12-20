#include "pellas_x.h"
#include "esphome/core/log.h"
#include <cstring>
#include <cstdio>
#include <cmath>

namespace esphome {
namespace pellas_x {

static const char *const TAG = "pellas_x";
static const uint32_t RUNTIME_SAVE_INTERVAL = 60000;

void PellasX::setup() {
  this->buffer_.reserve(BUFFER_MAX);
  this->pref_ = global_preferences->make_preference<uint32_t>(fnv1_hash("pellas_x_vis1_runtime"));
  uint32_t saved = 0;
  if (this->pref_.load(&saved))
    this->vis1_runtime_ms_ = saved;
  this->last_runtime_tick_ = millis();
  this->last_save_ = this->last_runtime_tick_;
}

void PellasX::dump_config() {
  ESP_LOGCONFIG(TAG, "Brûleur Pellas X (écoute RS485) :");
  ESP_LOGCONFIG(TAG, "  Seuil de flamme : %.0f %%", this->seuil_flamme_);
  ESP_LOGCONFIG(TAG, "  Cumul de marche de la vis 1 restauré : %u s", this->vis1_runtime_ms_ / 1000);
  ESP_LOGCONFIG(TAG, "  Journal des octets qui changent : %s", YESNO(this->debug_octets_));
  ESP_LOGCONFIG(TAG, "  Vidage de trame au changement de phase : %s", YESNO(this->debug_phase_));
  this->check_uart_settings(115200, 1, uart::UART_CONFIG_PARITY_NONE, 8);
}

void PellasX::loop() {
  this->read_uart_();
  this->parse_buffer_();
  this->accumulate_runtime_();
  this->publish_counters_();
}

void PellasX::read_uart_() {
  uint8_t chunk[128];
  while (this->available() > 0) {
    int n = this->available();
    if (n > (int) sizeof(chunk))
      n = sizeof(chunk);
    if (!this->read_array(chunk, n))
      break;
    this->buffer_.insert(this->buffer_.end(), chunk, chunk + n);
    if (this->buffer_.size() > BUFFER_MAX) {
      ESP_LOGW(TAG, "Tampon saturé, on repart de zéro");
      this->buffer_.clear();
    }
  }
}

bool PellasX::frame_valid_(const uint8_t *f, uint16_t len) const {
  uint8_t x = 0;
  for (uint16_t i = 0; i < len - 2; i++)
    x ^= f[i];
  return x == f[len - 2] && f[len - 1] == FRAME_END;
}

void PellasX::parse_buffer_() {
  while (this->buffer_.size() >= 3) {
    if (this->buffer_[0] != FRAME_START) {
      this->buffer_.erase(this->buffer_.begin());
      continue;
    }
    uint16_t len = (uint16_t) this->buffer_[1] | ((uint16_t) this->buffer_[2] << 8);
    if (len < FRAME_MIN || len > FRAME_MAX) {
      this->buffer_.erase(this->buffer_.begin());
      continue;
    }
    if (this->buffer_.size() < len)
      return;  // trame incomplète, on attend la suite

    const uint8_t *f = this->buffer_.data();
    if (!this->frame_valid_(f, len)) {
      this->buffer_.erase(this->buffer_.begin());
      continue;
    }

    this->frame_count_++;
    this->handle_frame_(f, len);
    this->buffer_.erase(this->buffer_.begin(), this->buffer_.begin() + len);
  }
}

void PellasX::handle_frame_(const uint8_t *f, uint16_t len) {
  if (len == STATUS_LEN && f[4] == 0x45) {
    this->handle_status_(f);
  } else if (len == PARAM_LEN && f[7] == 0xE1) {
    this->handle_param_table_(f);
  } else if (len < 20 && f[3] == 0x45 && f[4] == 0x50) {
    this->handle_screen_cmd_(f, len);
  }
}

float PellasX::read_f32_(const uint8_t *f, size_t offset) {
  uint32_t u = (uint32_t) f[offset] | ((uint32_t) f[offset + 1] << 8) | ((uint32_t) f[offset + 2] << 16) |
               ((uint32_t) f[offset + 3] << 24);
  float v;
  std::memcpy(&v, &u, sizeof(v));
  return v;
}

bool PellasX::plausible_(float v, float limit) { return !std::isnan(v) && std::fabs(v) < limit; }

const char *PellasX::phase_name_(uint8_t phase) {
  switch (phase) {
    case 1:
      return "Code 1 (échec flamme ?)";
    case 2:
      return "Allumage";
    case 3:
      return "Stabilisation";
    case 4:
      return "Travail";
    case 6:
      return "Extinction";
    case 7:
      return "Arrêt";
    case 10:
      return "Nettoyage";
    default:
      return nullptr;
  }
}

#ifdef USE_BINARY_SENSOR
void PellasX::publish_bit_(binary_sensor::BinarySensor *s, bool value) {
  if (s != nullptr && (!s->has_state() || s->state != value))
    s->publish_state(value);
}
#endif

#ifdef USE_TEXT_SENSOR
void PellasX::publish_bits_(text_sensor::TextSensor *s, uint8_t value, int &last) {
  if (s == nullptr || (int) value == last)
    return;
  last = value;
  char b[9];
  for (int i = 0; i < 8; i++)
    b[i] = (value & (0x80 >> i)) ? '1' : '0';
  b[8] = '\0';
  s->publish_state(b);
}
#endif

void PellasX::handle_status_(const uint8_t *f) {
  if (this->debug_octets_)
    this->log_octets_(f);

#ifdef USE_SENSOR
  float t_eau = read_f32_(f, OFF_TEMP_EAU);
  if (this->temp_eau_ != nullptr && plausible_(t_eau, 150.0f))
    this->temp_eau_->publish_state(t_eau);

  float t_ct4 = read_f32_(f, OFF_TEMP_CT4);
  if (this->temp_ct4_ != nullptr && plausible_(t_ct4, 100.0f))
    this->temp_ct4_->publish_state(t_ct4);

  float puissance = read_f32_(f, OFF_PUISSANCE);
  if (this->puissance_ != nullptr && plausible_(puissance, 1000.0f))
    this->puissance_->publish_state(puissance);

  if (this->ventilateur_ != nullptr)
    this->ventilateur_->publish_state((float) f[OFF_VENTILATEUR]);
#endif

  float flamme = read_f32_(f, OFF_FLAMME);
  if (plausible_(flamme, 500.0f)) {
#ifdef USE_SENSOR
    if (this->flamme_ != nullptr)
      this->flamme_->publish_state(flamme);
#endif
#ifdef USE_TEXT_SENSOR
    if (this->etat_ != nullptr) {
      const char *etat = flamme > this->seuil_flamme_ ? "ALLUMÉ" : "ÉTEINT";
      if (this->etat_->state != etat)
        this->etat_->publish_state(etat);
    }
#endif
  }

  // Sorties : lecture directe des bits de l'octet 41 (décodé le 19/12/2026)
  uint8_t sorties = f[OFF_SORTIES];
  this->vis1_state_ = (sorties & BIT_VIS1) != 0;
#ifdef USE_BINARY_SENSOR
  publish_bit_(this->vis1_, this->vis1_state_);
  publish_bit_(this->vis2_, (sorties & BIT_VIS2) != 0);
  publish_bit_(this->bougie_, (sorties & BIT_BOUGIE) != 0);
  publish_bit_(this->ventilateur_marche_, (sorties & BIT_VENTILATEUR) != 0);
#endif

  uint8_t phase = f[OFF_PHASE];
  if ((int) phase != this->last_phase_) {
    if (this->debug_phase_)
      this->log_phase_dump_(f, phase);
    this->last_phase_ = phase;
#ifdef USE_TEXT_SENSOR
    if (this->phase_ != nullptr) {
      const char *nom = phase_name_(phase);
      if (nom != nullptr) {
        this->phase_->publish_state(nom);
      } else {
        char b[16];
        snprintf(b, sizeof(b), "Code %u", phase);
        this->phase_->publish_state(b);
      }
    }
#endif
  }

#ifdef USE_TEXT_SENSOR
  publish_bits_(this->sorties_, sorties, this->last_sorties_);
  publish_bits_(this->sorties_44_, f[OFF_SORTIES_44], this->last_sorties_44_);
#endif
}

void PellasX::log_octets_(const uint8_t *f) {
  if (!this->status_have_) {
    this->status_snapshot_.assign(f, f + STATUS_LEN);
    this->status_have_ = true;
    return;
  }
  char out[200];
  int p = 0;
  int nb = 0;
  for (size_t i = 5; i < 330; i++) {
    // On saute les flottants déjà décodés, qui bougent en permanence
    if ((i >= OFF_FLAMME && i <= OFF_TEMP_CT4 + 3) || (i >= OFF_PUISSANCE && i <= OFF_PUISSANCE + 3))
      continue;
    if (f[i] != this->status_snapshot_[i] && p < 180) {
      p += snprintf(out + p, sizeof(out) - p, "[%u]%02X>%02X ", (unsigned) i, this->status_snapshot_[i], f[i]);
      nb++;
    }
  }
  if (nb > 0)
    ESP_LOGI(TAG, "Octets modifiés : %s", out);
  this->status_snapshot_.assign(f, f + STATUS_LEN);
}

void PellasX::log_phase_dump_(const uint8_t *f, uint8_t phase) {
  char hx[3 * 40 + 1];
  for (int i = 0; i < 40; i++)
    snprintf(hx + 3 * i, 4, "%02X ", f[30 + i]);
  ESP_LOGI(TAG, "Phase %u | f[30..69] : %s| f[248]=%u", phase, hx, f[OFF_VENTILATEUR]);
  char hx2[3 * 24 + 1];
  for (int i = 0; i < 24; i++)
    snprintf(hx2 + 3 * i, 4, "%02X ", f[240 + i]);
  ESP_LOGI(TAG, "Phase %u | f[240..263] : %s", phase, hx2);
}

void PellasX::handle_param_table_(const uint8_t *f) {
  if (!this->param_have_) {
    this->param_snapshot_.assign(f, f + PARAM_LEN);
    this->param_have_ = true;
    ESP_LOGI(TAG, "Table reçue (%u paramètres), premier instantané mémorisé", PARAM_COUNT);
    return;
  }

  int changes = 0;
  for (uint8_t i = 0; i < PARAM_COUNT; i++) {
    size_t o = PARAM_OFFSET + 3 * (size_t) i;
    if (f[o] == this->param_snapshot_[o] && f[o + 1] == this->param_snapshot_[o + 1] &&
        f[o + 2] == this->param_snapshot_[o + 2])
      continue;
    ESP_LOGW(TAG, "idx %u (0x%02X) : %u -> %u [min %u max %u]", i, i, this->param_snapshot_[o], f[o], f[o + 1],
             f[o + 2]);
    this->parameter_change_callback_.call(i, this->param_snapshot_[o], f[o]);
    changes++;
  }
  if (changes == 0)
    ESP_LOGI(TAG, "Table relue : aucun changement");

  this->param_snapshot_.assign(f, f + PARAM_LEN);
}

void PellasX::handle_screen_cmd_(const uint8_t *f, uint16_t len) {
  if (f[7] == 0x70 && len >= 13) {
    ESP_LOGW(TAG, "Écran modifie : idx %u (0x%02X) = %u", f[9], f[9], f[10]);
    this->screen_write_callback_.call(f[9], f[10]);
    return;
  }
  std::string hex;
  char t[4];
  for (uint16_t i = 0; i < len; i++) {
    snprintf(t, sizeof(t), "%02X ", f[i]);
    hex += t;
  }
  ESP_LOGD(TAG, "Écran -> régulateur : %s", hex.c_str());
}

void PellasX::accumulate_runtime_() {
  uint32_t now = millis();
  uint32_t dt = now - this->last_runtime_tick_;
  this->last_runtime_tick_ = now;
  // L'intervalle écoulé appartient à l'état courant de la vis, relu à chaque trame
  if (this->vis1_state_ && dt < 5000)
    this->vis1_runtime_ms_ += dt;

  if (now - this->last_save_ >= RUNTIME_SAVE_INTERVAL) {
    this->last_save_ = now;
    this->save_runtime_();
  }
}

void PellasX::save_runtime_() { this->pref_.save(&this->vis1_runtime_ms_); }

void PellasX::reset_vis1_runtime() {
  this->vis1_runtime_ms_ = 0;
  this->save_runtime_();
#ifdef USE_SENSOR
  if (this->vis1_runtime_ != nullptr)
    this->vis1_runtime_->publish_state(0.0f);
#endif
  ESP_LOGI(TAG, "Cumul de marche de la vis 1 remis à zéro");
}

int PellasX::get_parameter(uint8_t index) const {
  if (!this->param_have_)
    return -1;
  return this->param_snapshot_[PARAM_OFFSET + 3 * (size_t) index];
}

void PellasX::publish_counters_() {
  uint32_t now = millis();
  if (now - this->last_publish_ < this->publish_interval_)
    return;
  this->last_publish_ = now;
#ifdef USE_SENSOR
  if (this->trames_ != nullptr)
    this->trames_->publish_state((float) this->frame_count_);
  if (this->vis1_runtime_ != nullptr)
    this->vis1_runtime_->publish_state(this->vis1_runtime_ms_ / 1000.0f);
#endif
}

}  // namespace pellas_x
}  // namespace esphome
