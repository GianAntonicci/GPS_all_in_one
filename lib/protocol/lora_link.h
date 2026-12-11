#pragma once
// Camada de enlace entre os dois aparelhos: ACK, reenvio e deduplicação.
// Pura (sem Arduino): o tempo e o aleatório são injetados.

#include <cstddef>
#include <cstdint>
#include "framer.h"
#include "protocol.h"

enum class Delivery : uint8_t { Delivered, Failed };
// Mantido temporariamente até a Etapa 2 remover a máquina de SOS do firmware/UI.
enum class SosState : uint8_t { Idle, Sending, Received, Seen };

struct LinkTiming {
  // SF11/BW125/CR4-8 (336 bit/s): MSG de 48 caracteres ~2,2 s no ar + ACK ~1 s.
  uint32_t ackTimeoutMs = 7000, jitterMaxMs = 1000;
  uint8_t msgMaxAttempts = 3;
  uint32_t dedupTtlMs = 60000;
};

class LinkSink {
 public:
  // Retorna quantos ms a escrita bloqueou (espera do AUX); os timers contam a partir dali.
  virtual uint32_t sendFrame(const char* data, size_t len) = 0;
  virtual void onPacket(const Packet& p, const Frame& f) = 0;  // pacote novo do amigo
  virtual void onDelivery(uint8_t seq, Delivery d) = 0;          // MSG/PING
  virtual void onIdConflict() = 0;  // chegou frame com o MEU ID: outro aparelho usa o mesmo ID
  virtual void onUnknownFrame(const Frame&) {}  // frame malformado ou tipo desconhecido (ex.: firmware antigo)
  virtual ~LinkSink() = default;
};

class Link {
 public:
  Link(LinkSink& sink, const char* myId, uint8_t initialSeq, uint32_t (*rand32)(),
       LinkTiming t = {});

  void onFrame(const Frame& f, uint32_t now);
  void tick(uint32_t now);

  int sendMsg(const char* text, uint32_t now);  // seq, ou -1 se já há MSG/PING pendente
  int sendPing(uint32_t now);
  void sendPos(double lat, double lon, int32_t alt, uint8_t bat, uint32_t now,
               bool hasBaroAlt = false, int32_t baroAlt = 0);

  uint32_t lastPeerRxMs() const { return lastPeerRx_; }
  bool hasPeer() const { return hasPeer_; }

 private:
  struct Pending {
    bool active = false;
    Packet pkt{};
    uint8_t attempts = 0;
    uint32_t nextMs = 0;
  };
  struct SeenEntry {
    bool used = false;
    char id[3] = {};
    uint8_t seq = 0;
    uint32_t at = 0;
  };
  static constexpr size_t kDedup = 16;

  uint8_t nextSeq() { return seq_++; }
  Packet make(PktType t);
  uint32_t transmit(const Packet& p);  // retorna ms bloqueados
  uint32_t jitter();
  int startReliable(Packet p, uint32_t now);
  void handleAck(uint8_t ackSeq);
  bool isDuplicate(const Packet& p, uint32_t now);

  LinkSink& sink_;
  char myId_[3];
  uint8_t seq_;
  uint32_t (*rand_)();
  LinkTiming t_;

  Pending msg_;
  SeenEntry dedup_[kDedup];
  size_t dedupNext_ = 0;

  bool hasPeer_ = false;
  uint32_t lastPeerRx_ = 0;
};
