// SPDX-License-Identifier: Apache-2.0
#include "hexcore/signals.hpp"

#include <algorithm>

namespace hexcore {

int SignalBus::subscribe(Listener listener) {
  const int id = next_id_++;
  listeners_.push_back(Slot{id, std::move(listener)});
  return id;
}

void SignalBus::unsubscribe(int id) {
  std::erase_if(listeners_, [id](const Slot& slot) { return slot.id == id; });
}

void SignalBus::emit(const RuntimeSignal& signal) const {
  const auto snapshot = listeners_;
  for (const Slot& slot : snapshot) {
    if (slot.listener) {
      slot.listener(signal);
    }
  }
}

void SignalBus::clear() { listeners_.clear(); }

SignalBus& runtime_signals() {
  static SignalBus bus;
  return bus;
}

void emit_runtime_signal(const std::string& name, const std::string& subject,
                         const std::string& detail) {
  runtime_signals().emit(RuntimeSignal{name, subject, detail});
}

}  // namespace hexcore
