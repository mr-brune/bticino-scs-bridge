#pragma once

#include "esphome/core/component.h"
#include "esphome/core/automation.h"
#include "esphome/components/remote_base/remote_base.h"
#include "esphome/components/text/text.h"
#include <vector>
#include <cstdio>
#include <cstdint>
#include <algorithm>

namespace esphome {
namespace remote_base {

class BTicinoSCSData {
 public:
  static constexpr size_t FORMAT_BUFFER_SIZE = 128;
  static constexpr uint32_t DEFAULT_TX_SEND_TIMES = 6;
  static constexpr uint32_t DEFAULT_TX_SEND_WAIT_US = 25000;
  static constexpr uint32_t SHORT_TX_SEND_TIMES = 3;
  static constexpr uint32_t SHORT_TX_SEND_WAIT_US = 10000;
  static constexpr uint8_t START_BYTE = 0xA8;
  static constexpr uint8_t END_BYTE   = 0xA3;
  static constexpr uint8_t ACK_BYTE   = 0xA5;

  // Codici Tipo Trama in Ricezione (Byte[1])
  static constexpr uint8_t TYPE_STATUS_ACTUATOR = 0xB8; // Luci, Tapparelle, Dimmer
  static constexpr uint8_t TYPE_TEMP_UNDER_25   = 0xB4; // Temp <= 25.5°C
  static constexpr uint8_t TYPE_TEMP_OVER_25    = 0xB5; // Temp > 25.5°C
  static constexpr uint8_t TYPE_DOORBELL        = 0x91; // Citofono / Campanello
  static constexpr uint8_t TYPE_THERMOSTAT      = 0xD2; // Termostato (11 byte)
  static constexpr uint8_t TYPE_GROUP           = 0xEC; // Gruppi (11 byte)

  // Codici Comando (Byte[4] in TX con Byte[3]=0x12)
  static constexpr uint8_t CMD_ON          = 0x00;
  static constexpr uint8_t CMD_OFF         = 0x01;
  static constexpr uint8_t CMD_SHUTTER_UP   = 0x08;
  static constexpr uint8_t CMD_SHUTTER_DOWN = 0x09;
  static constexpr uint8_t CMD_SHUTTER_STOP = 0x0A;

  std::vector<uint8_t> data_;

  BTicinoSCSData() = default;
  BTicinoSCSData(const std::vector<uint8_t> &bytes) : data_(bytes) {}
  BTicinoSCSData(std::initializer_list<uint8_t> bytes) : data_(bytes) {}

  size_t size() const { return this->data_.size(); }
  bool empty() const { return this->data_.empty(); }

  uint8_t operator[](size_t index) const { return this->data_[index]; }
  uint8_t &operator[](size_t index) { return this->data_[index]; }

  const std::vector<uint8_t> &get_data() const { return this->data_; }

  bool is_ack() const {
    return (this->data_.size() == 1 && this->data_[0] == ACK_BYTE);
  }

  uint8_t calc_checksum() const {
    if (this->data_.size() < 3)
      return 0;
    uint8_t cs = 0;
    // XOR di tutti i byte tra il delimitatore di inizio (indice 0)
    // e il byte di checksum (indice size - 2)
    for (size_t i = 1; i < this->data_.size() - 2; i++) {
      cs ^= this->data_[i];
    }
    return cs;
  }

  bool is_valid() const {
    if (this->is_ack())
      return true;
    if (this->data_.size() < 7)
      return false;
    if (this->data_.front() != START_BYTE)
      return false;
    if (this->data_.back() != END_BYTE && this->data_.back() != ACK_BYTE)
      return false;

    return (this->calc_checksum() == this->data_[this->data_.size() - 2]);
  }

  // --- Helper Ricezione Citofonia e Campanello ---
  // Rileva squillo: Byte[1]==0x91, Byte[3]==0x60, Byte[4]==0x08 o 0x00
  bool is_doorbell_ring() const {
    return (this->data_.size() == 7 &&
            this->data_[0] == START_BYTE &&
            this->data_[1] == TYPE_DOORBELL &&
            this->data_[3] == 0x60);
  }

  bool is_doorbell_ring_activation() const {
    return (this->data_.size() == 7 &&
            this->data_[0] == START_BYTE &&
            this->data_[1] == TYPE_DOORBELL &&
            this->data_[3] == 0x60 &&
            this->data_[4] == 0x08);
  }

  bool is_intercom_call_frame() const {
    return (this->data_.size() == 7 &&
            this->data_[0] == START_BYTE &&
            (this->data_[1] == 0xB0 || this->data_[1] == TYPE_DOORBELL || this->data_[1] == 0xB2) &&
            this->data_[3] == 0x60 &&
            this->data_[4] == 0x0C);
  }

  uint32_t get_tx_send_times() const {
    return (this->is_doorbell_ring_activation() || this->is_intercom_call_frame())
               ? SHORT_TX_SEND_TIMES
               : DEFAULT_TX_SEND_TIMES;
  }

  uint32_t get_tx_send_wait_us() const {
    return (this->is_doorbell_ring_activation() || this->is_intercom_call_frame())
               ? SHORT_TX_SEND_WAIT_US
               : DEFAULT_TX_SEND_WAIT_US;
  }

  uint8_t get_apartment_id() const {
    return (this->data_.size() >= 3) ? this->data_[2] : 0;
  }

  // --- Helper Ricezione Attuatori (Luci / Tapparelle / Dimmer) ---
  // Byte[1]==0xB8 (stato attuatore)
  bool is_actuator_status() const {
    return (this->data_.size() == 7 && this->data_[1] == TYPE_STATUS_ACTUATOR);
  }

  // Estrae A (Ambiente, nibble alto) e PL (Punto Luce, nibble basso) dall'indirizzo Byte[2]
  uint8_t get_address() const { return (this->data_.size() >= 3) ? this->data_[2] : 0; }
  uint8_t get_address_a() const { return (this->get_address() >> 4) & 0x0F; }
  uint8_t get_address_pl() const { return this->get_address() & 0x0F; }

  // Restituisce true se lo stato luce è ON (Byte[4]==0x00)
  bool is_switch_on() const {
    return (this->is_actuator_status() && this->data_[4] == CMD_ON);
  }

  // Restituisce true se lo stato luce è OFF (Byte[4]==0x01)
  bool is_switch_off() const {
    return (this->is_actuator_status() && this->data_[4] == CMD_OFF);
  }

  // Restituisce il comando tapparella ricevuto (0x08=UP, 0x09=DOWN, 0x0A=STOP)
  uint8_t get_shutter_state() const {
    return (this->is_actuator_status() && this->data_[3] == 0x12) ? this->data_[4] : 0;
  }

  // --- Helper Ricezione Sensori Temperatura (0xB4 / 0xB5) ---
  bool is_temperature() const {
    return (this->data_.size() == 7 && (this->data_[1] == TYPE_TEMP_UNDER_25 || this->data_[1] == TYPE_TEMP_OVER_25));
  }

  float get_temperature() const {
    if (!this->is_temperature()) return 0.0f;
    float t = (float) this->data_[4] / 10.0f;
    if (this->data_[1] == TYPE_TEMP_OVER_25)
      t += 25.6f;
    return t;
  }

  // --- Generatori di Frame TX (Factory Methods) ---

  // 1. Comando Interruttore Luce (ON=0x00, OFF=0x01)
  // Formato: [0xA8, (A<<4)|PL, 0x00, 0x12, stato, checksum, 0xA3]
  static BTicinoSCSData create_switch(uint8_t a, uint8_t pl, bool turn_on) {
    uint8_t addr = ((a & 0x0F) << 4) | (pl & 0x0F);
    uint8_t state = turn_on ? CMD_ON : CMD_OFF;
    uint8_t cs = addr ^ 0x00 ^ 0x12 ^ state;
    return BTicinoSCSData({START_BYTE, addr, 0x00, 0x12, state, cs, END_BYTE});
  }

  // 2. Comando Tapparella / Serranda (0x08=Alza, 0x09=Abbassa, 0x0A=Stop)
  static BTicinoSCSData create_shutter(uint8_t a, uint8_t pl, uint8_t cmd) {
    uint8_t addr = ((a & 0x0F) << 4) | (pl & 0x0F);
    uint8_t cs = addr ^ 0x00 ^ 0x12 ^ cmd;
    return BTicinoSCSData({START_BYTE, addr, 0x00, 0x12, cmd, cs, END_BYTE});
  }

  // 3. Comando Dimmer (0x00=ON, 0x01=OFF, oppure 10%..100% -> 0x0D..0x9D)
  static BTicinoSCSData create_dimmer(uint8_t a, uint8_t pl, uint8_t percent) {
    uint8_t addr = ((a & 0x0F) << 4) | (pl & 0x0F);
    uint8_t val;
    if (percent == 0) {
      val = CMD_OFF;
    } else if (percent >= 100) {
      val = 0x9D; // 100%
    } else {
      uint8_t step = std::max(1, (int)(percent / 10)) - 1;
      val = (step << 4) | 0x0D;
    }
    uint8_t cs = addr ^ 0x00 ^ 0x12 ^ val;
    return BTicinoSCSData({START_BYTE, addr, 0x00, 0x12, val, cs, END_BYTE});
  }

  // 4. Comando Serratura Portone (Sblocca nativo BTicino)
  // Formato dal firmware Biticino-master / SCS-Raspberry:
  // [0xA8, 0x96, 0xA0 | A, 0x6F, 0xA4, checksum, 0xA3]
  static BTicinoSCSData create_unlock(uint8_t a) {
    uint8_t addr = 0xA0 | (a & 0x0F);
    uint8_t cs = 0x96 ^ addr ^ 0x6F ^ 0xA4;
    return BTicinoSCSData({START_BYTE, 0x96, addr, 0x6F, 0xA4, cs, END_BYTE});
  }

  // 5. Richiesta lettura Sensore Temperatura
  // [0xA8, 0x99, addr, 0x30, 0x00, checksum, 0xA3]
  static BTicinoSCSData create_temp_request(uint8_t addr) {
    uint8_t cs = 0x99 ^ addr ^ 0x30 ^ 0x00;
    return BTicinoSCSData({START_BYTE, 0x99, addr, 0x30, 0x00, cs, END_BYTE});
  }

  const char *format_to(char *buf, size_t max_len = FORMAT_BUFFER_SIZE) const {
    if (max_len == 0 || buf == nullptr)
      return "";
    if (this->is_ack()) {
      snprintf(buf, max_len, "A5 (ACK)");
      return buf;
    }
    int offset = 0;
    for (size_t i = 0; i < this->data_.size(); i++) {
      offset += snprintf(buf + offset, std::max((int) max_len - offset, 0), "%02X%s",
                         this->data_[i], (i + 1 < this->data_.size()) ? "." : "");
    }
    snprintf(buf + offset, std::max((int) max_len - offset, 0), " (%u)", (unsigned) this->data_.size());
    return buf;
  }

  bool operator==(const BTicinoSCSData &rhs) const {
    return this->data_ == rhs.data_;
  }
};

class BTicinoSCSProtocol : public RemoteProtocol<BTicinoSCSData> {
 public:
  void encode(RemoteTransmitData *dst, const BTicinoSCSData &src);
  optional<BTicinoSCSData> decode(RemoteReceiveData src);
  void dump(const BTicinoSCSData &data);

 protected:
  void encode_byte_(RemoteTransmitData *dst, uint8_t data) const;
  bool decode_byte_(RemoteReceiveData &src, bool &done, uint8_t &data);
};

DECLARE_REMOTE_PROTOCOL(BTicinoSCS)

template<typename... Ts>
class BTicinoSCSTransmitAction : public RemoteTransmittable, public Action<Ts...> {
 public:
  BTicinoSCSData data_{};

  void set_raw(const std::vector<uint8_t> &raw) {
    this->data_ = BTicinoSCSData(raw);
  }

  void set_bytes(const std::vector<uint8_t> &payload) {
    if (payload.size() == 4) {
      uint8_t cs = payload[0] ^ payload[1] ^ payload[2] ^ payload[3];
      this->data_ = BTicinoSCSData({BTicinoSCSData::START_BYTE, payload[0], payload[1], payload[2], payload[3], cs, BTicinoSCSData::END_BYTE});
    } else {
      std::vector<uint8_t> frame;
      frame.reserve(payload.size() + 3);
      frame.push_back(BTicinoSCSData::START_BYTE);
      uint8_t cs = 0;
      for (uint8_t b : payload) {
        frame.push_back(b);
        cs ^= b;
      }
      frame.push_back(cs);
      frame.push_back(BTicinoSCSData::END_BYTE);
      this->data_ = BTicinoSCSData(frame);
    }
  }

  void set_switch(uint8_t a, uint8_t pl, bool state) {
    this->data_ = BTicinoSCSData::create_switch(a, pl, state);
  }

  void set_shutter(uint8_t a, uint8_t pl, uint8_t cmd) {
    this->data_ = BTicinoSCSData::create_shutter(a, pl, cmd);
  }

  void set_dimmer(uint8_t a, uint8_t pl, uint8_t percent) {
    this->data_ = BTicinoSCSData::create_dimmer(a, pl, percent);
  }

  void set_unlock(uint8_t a) {
    this->data_ = BTicinoSCSData::create_unlock(a);
  }

  void play(const Ts &...x) override {
    this->transmit_<BTicinoSCSProtocol>(this->data_, this->data_.get_tx_send_times(),
                                        this->data_.get_tx_send_wait_us());
  }
};

}  // namespace remote_base

namespace bticino_scs {

class BTicinoSCSText : public text::Text,
                       public Component,
                       public remote_base::RemoteTransmittable {
 protected:
  void control(const std::string &value) override;
};

}  // namespace bticino_scs
}  // namespace esphome
