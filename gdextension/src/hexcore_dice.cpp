// SPDX-License-Identifier: Apache-2.0
#include "hexcore_dice.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void HexcoreDice::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_seed", "seed"), &HexcoreDice::set_seed);
  ClassDB::bind_method(D_METHOD("get_seed"), &HexcoreDice::get_seed);
  ClassDB::bind_method(D_METHOD("roll", "notation"), &HexcoreDice::roll);
  ClassDB::bind_method(D_METHOD("get_log_size"), &HexcoreDice::get_log_size);
  ClassDB::bind_method(D_METHOD("clear_log"), &HexcoreDice::clear_log);
}

HexcoreDice::HexcoreDice() : owned_(std::make_unique<hexcore::DiceEngine>(1)), engine_(owned_.get()) {}

void HexcoreDice::bind_engine(hexcore::DiceEngine* engine) {
  engine_ = engine != nullptr ? engine : owned_.get();
}

hexcore::DiceEngine* HexcoreDice::engine() { return engine_; }

void HexcoreDice::set_seed(int64_t seed) {
  try {
    engine_->reseed(static_cast<std::uint64_t>(seed));
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreDice: ") + ex.what());
  }
}

int64_t HexcoreDice::get_seed() const {
  try {
    return static_cast<int64_t>(engine_->seed());
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreDice: ") + ex.what());
    return 0;
  }
}

Dictionary HexcoreDice::roll(const String& notation) {
  Dictionary result;
  try {
    const hexcore::RollOutcome outcome =
        engine_->try_roll(std::string(notation.utf8().get_data()));
    result["ok"] = outcome.ok;
    if (!outcome.ok) {
      result["error"] = String(outcome.error.c_str());
      UtilityFunctions::push_error(String("HexcoreDice: ") + outcome.error.c_str());
      return result;
    }

    const hexcore::RollResult& rolled = outcome.value;
    result["total"] = rolled.total;
    result["notation"] = String(rolled.expr.to_string().c_str());
    Array dice;
    for (int face : rolled.dice) {
      dice.push_back(face);
    }
    result["dice"] = dice;
    Array dropped;
    for (int face : rolled.dropped) {
      dropped.push_back(face);
    }
    result["dropped"] = dropped;
    result["log_size"] = static_cast<int64_t>(engine_->log().size());
    return result;
  } catch (const std::exception& ex) {
    result["ok"] = false;
    result["error"] = String(ex.what());
    UtilityFunctions::push_error(String("HexcoreDice: ") + ex.what());
    return result;
  }
}

int HexcoreDice::get_log_size() const {
  try {
    return static_cast<int>(engine_->log().size());
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreDice: ") + ex.what());
    return 0;
  }
}

void HexcoreDice::clear_log() {
  try {
    engine_->clear_log();
  } catch (const std::exception& ex) {
    UtilityFunctions::push_error(String("HexcoreDice: ") + ex.what());
  }
}
