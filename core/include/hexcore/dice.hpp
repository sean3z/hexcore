// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace hexcore {

enum class RollMode { Normal, Advantage, Disadvantage };

struct DiceExpr {
  int count = 1;
  int sides = 20;
  int modifier = 0;
  RollMode mode = RollMode::Normal;

  std::string to_string() const;
};

struct RollResult {
  DiceExpr expr;
  std::vector<int> dice;       // kept dice, or both d20s when adv/dis
  std::vector<int> dropped;    // discarded dice for advantage/disadvantage
  int total = 0;
};

struct RollLogEntry {
  std::uint64_t sequence = 0;
  std::string notation;
  RollMode mode = RollMode::Normal;
  std::vector<int> dice;
  std::vector<int> dropped;
  int modifier = 0;
  int total = 0;
};

struct RollOutcome {
  bool ok = false;
  std::string error;
  RollResult value;
};

// Parses NdM, NdM+K, NdM-K, and optional "adv"/"dis" suffixes.
// A leading "dM" is treated as 1dM.
DiceExpr parse_dice(std::string_view notation);

// Accepts parse_dice notation or a non-negative integer constant such as "0".
// Throws Error that names content_id and field when the string is unusable.
void require_content_dice(std::string_view notation, const std::string& content_id,
                          std::string_view field);

// Host-owned, seeded generator. Same seed and roll sequence always
// produce the same faces. Every roll is appended to the log.
class DiceEngine {
 public:
  explicit DiceEngine(std::uint64_t seed);

  std::uint64_t seed() const { return seed_; }
  void reseed(std::uint64_t seed);

  int roll_die(int sides);
  RollResult roll(const DiceExpr& expr);
  RollResult roll(std::string_view notation);
  RollOutcome try_roll(std::string_view notation);

  const std::vector<RollLogEntry>& log() const { return log_; }
  void clear_log() { log_.clear(); }

 private:
  std::uint64_t next_u64();
  int roll_die_internal(int sides);

  std::uint64_t seed_;
  std::mt19937_64 rng_;
  std::vector<RollLogEntry> log_;
};

}  // namespace hexcore
