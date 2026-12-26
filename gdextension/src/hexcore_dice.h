// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>

#include "hexcore/dice.hpp"

#include <memory>

namespace godot {

class HexcoreDice : public RefCounted {
  GDCLASS(HexcoreDice, RefCounted)

 protected:
  static void _bind_methods();

 public:
  HexcoreDice();

  void bind_engine(hexcore::DiceEngine* engine);
  hexcore::DiceEngine* engine();

  void set_seed(int64_t seed);
  int64_t get_seed() const;
  Dictionary roll(const String& notation);
  int get_log_size() const;
  void clear_log();

 private:
  std::unique_ptr<hexcore::DiceEngine> owned_;
  hexcore::DiceEngine* engine_ = nullptr;
};

}  // namespace godot
