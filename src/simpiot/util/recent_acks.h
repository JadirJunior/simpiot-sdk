#pragma once

#include <string.h>

#include "../protocol/types.h"

namespace simpiot {

// Últimos ACKs enviados. O QoS 1 pode entregar o mesmo comando duas vezes:
// quando o msgId já está aqui, o comando não roda de novo e o ACK é repetido.
class RecentAcks {
 public:
  static constexpr size_t CAPACITY = 8;

  const Ack* find(const char* msgId) const {
    if (!msgId || !msgId[0]) return nullptr;
    for (size_t i = 0; i < _count; i++) {
      if (strcmp(_items[i].msgId, msgId) == 0) return &_items[i];
    }
    return nullptr;
  }

  void remember(const Ack& ack) {
    if (!ack.msgId[0]) return;
    _items[_next] = ack;
    _next = (_next + 1) % CAPACITY;
    if (_count < CAPACITY) _count++;
  }

 private:
  Ack _items[CAPACITY];
  size_t _next = 0;
  size_t _count = 0;
};

}  // namespace simpiot
