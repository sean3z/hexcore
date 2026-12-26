// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace hexcore {

struct RuntimeSignal {
  std::string name;
  std::string subject;
  std::string detail;
};

class SignalBus {
 public:
  using Listener = std::function<void(const RuntimeSignal&)>;

  int subscribe(Listener listener);
  void unsubscribe(int id);
  void emit(const RuntimeSignal& signal) const;
  void clear();

 private:
  struct Slot {
    int id = 0;
    Listener listener;
  };
  std::vector<Slot> listeners_;
  int next_id_ = 1;
};

SignalBus& runtime_signals();
void emit_runtime_signal(const std::string& name, const std::string& subject = {},
                         const std::string& detail = {});

}  // namespace hexcore
