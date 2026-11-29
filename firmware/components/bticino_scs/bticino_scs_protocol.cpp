#include "bticino_scs_protocol.h"
#include "esphome/core/log.h"

namespace esphome::remote_base {

ESPHOME_LOG_TAG(TAG, "remote.bticino_scs");

// Livello fisico BTicino SCS (derivato da KNX TP1):
// 9600 baud => 1 bit = 104.16 µs
// Bit '0': impulso attivo (pulldown del bus) di 34 µs seguito da 70 µs di bus alto (silenzio)
// Bit '1': 104 µs di silenzio (nessun impulso, bus resta alto)
// Start bit: sempre '0' (impulso da 34 µs)
// Stop bit: sempre '1' (104 µs di silenzio)
// Ordine dei bit: LSB FIRST (Bit meno significativo per primo)
// Livello fisico BTicino SCS (9600 baud => 1 bit = 104.16 µs, LSB FIRST)
static constexpr uint32_t BIT_TIME_US = 104;        // 1 / 9600 = 104.16 µs

// TX: impulsi standard sul bus (34 µs mark, 70 µs space)
static constexpr uint32_t TX_ZERO_MARK_US = 34;
static constexpr uint32_t TX_ZERO_SPACE_US = BIT_TIME_US - TX_ZERO_MARK_US; // 70 µs

// RX: dopo modifica hardware il mark è ~25-34 µs (media ~27 µs)
static constexpr uint32_t RX_ZERO_MARK_US = 27;
static constexpr uint32_t RX_ZERO_SPACE_US = BIT_TIME_US - RX_ZERO_MARK_US; // 77 µs
static constexpr uint32_t BIT_ONE_SPACE_US = BIT_TIME_US;   // 104 µs
static constexpr uint32_t STOP_BIT_SPACE_US = 138;          // 104 µs stop + ~34 µs pausa inter-byte nativa
static constexpr uint32_t RX_STOP_BIT_SPACE_US = 138;

void BTicinoSCSProtocol::encode_byte_(RemoteTransmitData *dst, uint8_t data) const {
  // Start bit: logico '0' -> mark attivo di 34 µs
  dst->mark(TX_ZERO_MARK_US);
  uint32_t next_space = TX_ZERO_SPACE_US;

  // 8 bit di dati trasmessi LSB FIRST
  for (uint8_t mask = 1; mask != 0; mask <<= 1) {
    if (data & mask) {
      // Bit '1': bus inattivo, accumula durata bit al prossimo spazio
      next_space += BIT_ONE_SPACE_US;
    } else {
      // Bit '0': emette lo spazio accumulato, seguito da impulso mark da 34 µs
      dst->space(next_space);
      dst->mark(TX_ZERO_MARK_US);
      next_space = TX_ZERO_SPACE_US;
    }
  }

  // Stop bit: logico '1' (104 µs di silenzio prima del byte successivo)
  next_space += STOP_BIT_SPACE_US;
  dst->space(next_space);
}

void BTicinoSCSProtocol::encode(RemoteTransmitData *dst, const BTicinoSCSData &src) {
  dst->set_carrier_frequency(0); // Bus DC a 27V, nessuna frequenza portante IR

  // Stima e riserva buffer impulsi: ogni byte produce al massimo ~18 transizioni
  dst->reserve(src.size() * 18);

  for (size_t i = 0; i < src.size(); i++) {
    this->encode_byte_(dst, src[i]);
  }

  char buf[BTicinoSCSData::FORMAT_BUFFER_SIZE];
  ESP_LOGD(TAG, "Transmitting BTicino SCS: %s", src.format_to(buf));
}

bool BTicinoSCSProtocol::decode_byte_(RemoteReceiveData &src, bool &done, uint8_t &data) {
  // Start bit: atteso mark di ~27 µs dopo lo stadio RX
  if (!src.expect_mark(RX_ZERO_MARK_US))
    return false;

  uint32_t next_space = RX_ZERO_SPACE_US;
  data = 0;

  // 8 bit di dati in formato LSB FIRST
  for (uint8_t mask = 1; mask != 0; mask <<= 1) {
    if (src.expect_space(next_space)) {
      // Rilevato mark dopo next_space: significa che è stato inviato un bit '0'
      if (!src.expect_mark(RX_ZERO_MARK_US))
        return false;
      next_space = RX_ZERO_SPACE_US;
    } else {
      // Nessun impulso: il bus è rimasto alto, bit '1'
      data |= mask;
      next_space += BIT_ONE_SPACE_US;
    }
  }

  // Stop bit: logico '1'
  next_space += RX_STOP_BIT_SPACE_US;

  // Se è presente un byte successivo, ci sarà un nuovo mark allo scadere di next_space.
  // Se non c'è altro byte (bus idle), expect_space fallisce e done diventa true.
  done = !src.expect_space(next_space);
  return true;
}

optional<BTicinoSCSData> BTicinoSCSProtocol::decode(RemoteReceiveData src) {
  // Tenta la decodifica del primo byte
  uint8_t first_byte = 0;
  bool done = false;
  if (!this->decode_byte_(src, done, first_byte)) {
    return {};
  }

  // Riconoscimento ACK singolo (0xA5)
  if (first_byte == BTicinoSCSData::ACK_BYTE) {
    BTicinoSCSData ack_frame({BTicinoSCSData::ACK_BYTE});
    ESP_LOGD(TAG, "Received SCS ACK (0xA5)");
    return ack_frame;
  }

  // Se non è ACK, deve essere l'inizio di una trama standard (0xA8)
  if (first_byte != BTicinoSCSData::START_BYTE) {
    return {};
  }

  BTicinoSCSData out;
  out.data_.push_back(first_byte);

  // Legge i byte successivi fino al terminatore 0xA3 / 0xA5 o fine trasmissione (supporta anche trame estese da 11 byte)
  constexpr size_t MAX_FRAME_BYTES = 16;
  while (!done && out.data_.size() < MAX_FRAME_BYTES) {
    uint8_t byte = 0;
    if (!this->decode_byte_(src, done, byte)) {
      char buf[BTicinoSCSData::FORMAT_BUFFER_SIZE];
      ESP_LOGVV(TAG, "Incomplete SCS packet: %s", out.format_to(buf));
      return {};
    }
    out.data_.push_back(byte);
    if (byte == BTicinoSCSData::END_BYTE || byte == BTicinoSCSData::ACK_BYTE) {
      break;
    }
  }

  char buf[BTicinoSCSData::FORMAT_BUFFER_SIZE];
  if (out.is_valid()) {
    ESP_LOGI(TAG, "Received SCS: %s", out.format_to(buf));
    return out;
  }

  ESP_LOGW(TAG, "Received malformed SCS packet: %s", out.format_to(buf));
  return {};
}

void BTicinoSCSProtocol::dump(const BTicinoSCSData &data) {
  char buf[BTicinoSCSData::FORMAT_BUFFER_SIZE];
  ESP_LOGD(TAG, "Received BTicino SCS: %s", data.format_to(buf));
}

}  // namespace esphome::remote_base

namespace esphome::bticino_scs {

static int hex_digit(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  return -1;
}

static bool parse_scs_frame(const std::string &value, remote_base::BTicinoSCSData &data) {
  std::vector<uint8_t> frame;
  std::string byte_text;

  auto append_byte = [&]() -> bool {
    if (byte_text.empty())
      return true;
    if (byte_text.size() != 2)
      return false;
    int high = hex_digit(byte_text[0]);
    int low = hex_digit(byte_text[1]);
    if (high < 0 || low < 0)
      return false;
    frame.push_back((high << 4) | low);
    byte_text.clear();
    return true;
  };

  for (char c : value) {
    if (hex_digit(c) >= 0) {
      if (byte_text.size() == 2)
        return false;
      byte_text.push_back(c);
    } else if (c == '.' || c == ':' || c == ',' || c == ' ' || c == '\t' || c == '\r' || c == '\n') {
      if (!append_byte())
        return false;
    } else {
      return false;
    }
  }

  if (!append_byte() || frame.size() < 7 || frame.size() > 16)
    return false;

  data = remote_base::BTicinoSCSData(frame);
  return data.is_valid();
}

void BTicinoSCSText::control(const std::string &value) {
  remote_base::BTicinoSCSData data;
  if (!parse_scs_frame(value, data)) {
    ESP_LOGW("bticino_scs", "Frame personalizzato non valido o checksum errato");
    return;
  }
  this->publish_state(value);
  this->transmit_<remote_base::BTicinoSCSProtocol>(data, data.get_tx_send_times(), data.get_tx_send_wait_us());
}

}  // namespace esphome::bticino_scs
