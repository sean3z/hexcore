// SPDX-License-Identifier: Apache-2.0
#include "hexcore/dice.hpp"

#include "hexcore/error.hpp"

#include <cctype>
#include <exception>
#include <limits>

namespace hexcore {
namespace {

std::string_view trim(std::string_view text) {
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
    text.remove_prefix(1);
  }
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
    text.remove_suffix(1);
  }
  return text;
}

std::string lower_copy(std::string_view text) {
  std::string out(text);
  for (char& ch : out) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return out;
}

int parse_int(std::string_view text, const char* what) {
  if (text.empty()) {
    throw Error(std::string("dice notation missing ") + what);
  }
  int value = 0;
  for (char ch : text) {
    if (!std::isdigit(static_cast<unsigned char>(ch))) {
      throw Error(std::string("dice notation has invalid ") + what);
    }
    const int digit = ch - '0';
    if (value > (std::numeric_limits<int>::max() - digit) / 10) {
      throw Error("dice notation integer overflow");
    }
    value = value * 10 + digit;
  }
  return value;
}

}  // namespace

std::string DiceExpr::to_string() const {
  std::string out = std::to_string(count) + "d" + std::to_string(sides);
  if (modifier > 0) {
    out += "+" + std::to_string(modifier);
  } else if (modifier < 0) {
    out += std::to_string(modifier);
  }
  if (mode == RollMode::Advantage) {
    out += " adv";
  } else if (mode == RollMode::Disadvantage) {
    out += " dis";
  }
  return out;
}

DiceExpr parse_dice(std::string_view notation) {
  std::string lowered = lower_copy(trim(notation));
  if (lowered.empty()) {
    throw Error("dice notation is empty");
  }

  DiceExpr expr;
  if (lowered.size() >= 4 && lowered.compare(lowered.size() - 4, 4, " adv") == 0) {
    expr.mode = RollMode::Advantage;
    lowered.resize(lowered.size() - 4);
  } else if (lowered.size() >= 4 && lowered.compare(lowered.size() - 4, 4, " dis") == 0) {
    expr.mode = RollMode::Disadvantage;
    lowered.resize(lowered.size() - 4);
  }
  lowered = std::string(trim(lowered));

  const auto dpos = lowered.find('d');
  if (dpos == std::string::npos) {
    throw Error("dice notation must include 'd'");
  }

  const std::string_view view(lowered);
  const std::string_view count_text = view.substr(0, dpos);
  expr.count = count_text.empty() ? 1 : parse_int(count_text, "dice count");

  std::string_view rest = view.substr(dpos + 1);
  std::size_t sides_len = 0;
  while (sides_len < rest.size() &&
         std::isdigit(static_cast<unsigned char>(rest[sides_len]))) {
    ++sides_len;
  }
  expr.sides = parse_int(rest.substr(0, sides_len), "die sides");
  rest.remove_prefix(sides_len);

  if (!rest.empty()) {
    if (rest.front() != '+' && rest.front() != '-') {
      throw Error("dice notation modifier must start with + or -");
    }
    const int sign = rest.front() == '-' ? -1 : 1;
    expr.modifier = sign * parse_int(rest.substr(1), "modifier");
  }

  if (expr.count < 1 || expr.count > 100) {
    throw Error("dice count must be between 1 and 100");
  }
  if (expr.sides < 2 || expr.sides > 1000) {
    throw Error("die sides must be between 2 and 1000");
  }
  if (expr.mode != RollMode::Normal && (expr.count != 1 || expr.sides != 20)) {
    throw Error("advantage and disadvantage apply to a single d20");
  }
  return expr;
}

void require_content_dice(std::string_view notation, const std::string& content_id,
                          std::string_view field) {
  const std::string_view trimmed = trim(notation);
  if (trimmed.empty()) {
    throw Error(content_id + " has empty " + std::string(field));
  }
  bool constant = true;
  for (char ch : trimmed) {
    if (!std::isdigit(static_cast<unsigned char>(ch))) {
      constant = false;
      break;
    }
  }
  if (constant) {
    (void)parse_int(trimmed, "constant");
    return;
  }
  try {
    (void)parse_dice(trimmed);
  } catch (const std::exception& ex) {
    throw Error(content_id + " has invalid " + std::string(field) + " '" +
                std::string(trimmed) + "': " + ex.what());
  }
}

DiceEngine::DiceEngine(std::uint64_t seed) : seed_(seed), rng_(seed) {}

void DiceEngine::reseed(std::uint64_t seed) {
  seed_ = seed;
  rng_.seed(seed);
  log_.clear();
  next_group_ = 1;
  end_roll_group();
}

std::uint64_t DiceEngine::next_u64() { return rng_(); }

int DiceEngine::roll_die_internal(int sides) {
  if (sides < 2) {
    throw Error("die sides must be at least 2");
  }
  const std::uint64_t bound = static_cast<std::uint64_t>(sides);
  const std::uint64_t limit =
      (std::numeric_limits<std::uint64_t>::max() / bound) * bound;
  std::uint64_t sample = 0;
  do {
    sample = next_u64();
  } while (sample >= limit);
  return static_cast<int>(sample % bound) + 1;
}

int DiceEngine::roll_die(int sides) {
  DiceExpr expr;
  expr.count = 1;
  expr.sides = sides;
  const int face = roll(expr).total;
  if (RollLogEntry* entry = last_entry()) {
    entry->label = entry->label.empty() ? "Die" : entry->label;
  }
  return face;
}

RollResult DiceEngine::roll(std::string_view notation) {
  return roll(parse_dice(notation));
}

RollOutcome DiceEngine::try_roll(std::string_view notation) {
  RollOutcome outcome;
  try {
    outcome.value = roll(notation);
    outcome.ok = true;
  } catch (const std::exception& ex) {
    outcome.ok = false;
    outcome.error = ex.what();
  }
  return outcome;
}

RollResult DiceEngine::roll(const DiceExpr& expr) {
  if (expr.count < 1 || expr.sides < 2) {
    throw Error("invalid dice expression");
  }

  RollResult result;
  result.expr = expr;

  auto roll_pool = [&]() {
    std::vector<int> faces;
    faces.reserve(static_cast<std::size_t>(expr.count));
    int sum = 0;
    for (int i = 0; i < expr.count; ++i) {
      const int face = roll_die_internal(expr.sides);
      faces.push_back(face);
      sum += face;
    }
    return std::pair<std::vector<int>, int>{std::move(faces), sum};
  };

  if (expr.mode == RollMode::Normal) {
    auto [faces, sum] = roll_pool();
    result.dice = std::move(faces);
    result.total = sum + expr.modifier;
  } else {
    auto first = roll_pool();
    auto second = roll_pool();
    const bool take_first =
        expr.mode == RollMode::Advantage ? first.second >= second.second
                                         : first.second <= second.second;
    if (take_first) {
      result.dice = std::move(first.first);
      result.dropped = std::move(second.first);
      result.total = first.second + expr.modifier;
    } else {
      result.dice = std::move(second.first);
      result.dropped = std::move(first.first);
      result.total = second.second + expr.modifier;
    }
  }

  RollLogEntry entry;
  entry.sequence = static_cast<std::uint64_t>(log_.size() + 1);
  entry.notation = expr.to_string();
  entry.mode = expr.mode;
  entry.dice = result.dice;
  entry.dropped = result.dropped;
  entry.modifier = expr.modifier;
  entry.total = result.total;
  entry.sides = expr.sides;
  log_.push_back(std::move(entry));
  stamp_last();
  return result;
}

void DiceEngine::stamp_last() {
  if (log_.empty()) {
    return;
  }
  RollLogEntry& entry = log_.back();
  entry.group = open_group_;
  entry.actor_id = open_actor_;
  entry.label = open_label_;
}

void DiceEngine::begin_roll_group(std::string actor_id) {
  open_group_ = next_group_++;
  open_actor_ = std::move(actor_id);
  open_label_.clear();
}

void DiceEngine::set_roll_label(std::string label) { open_label_ = std::move(label); }

void DiceEngine::end_roll_group() {
  open_group_ = 0;
  open_actor_.clear();
  open_label_.clear();
}

RollLogEntry* DiceEngine::last_entry() {
  if (log_.empty()) {
    return nullptr;
  }
  return &log_.back();
}

void DiceEngine::tag_last(std::string outcome, std::string damage_type, std::string mitigation) {
  RollLogEntry* entry = last_entry();
  if (entry == nullptr) {
    return;
  }
  if (!outcome.empty()) {
    entry->outcome = std::move(outcome);
  }
  if (!damage_type.empty()) {
    entry->damage_type = std::move(damage_type);
  }
  if (!mitigation.empty()) {
    entry->mitigation = std::move(mitigation);
  }
}

void DiceEngine::tag_group(std::string outcome, std::string damage_type, std::string mitigation) {
  if (log_.empty()) {
    return;
  }
  const std::uint64_t group = log_.back().group;
  if (group == 0) {
    tag_last(std::move(outcome), std::move(damage_type), std::move(mitigation));
    return;
  }
  for (RollLogEntry& entry : log_) {
    if (entry.group != group) {
      continue;
    }
    if (!outcome.empty() && entry.outcome.empty()) {
      entry.outcome = outcome;
    }
    if (!damage_type.empty() && entry.damage_type.empty()) {
      entry.damage_type = damage_type;
    }
    if (!mitigation.empty()) {
      entry.mitigation = mitigation;
    }
  }
}

void DiceEngine::isolate_from(std::size_t index, std::string label, std::string actor_id) {
  for (std::size_t i = index; i < log_.size(); ++i) {
    log_[i].group = 0;
    log_[i].label = label;
    log_[i].actor_id = actor_id;
    log_[i].outcome.clear();
    log_[i].damage_type.clear();
    log_[i].mitigation.clear();
  }
}

void DiceEngine::revise_last(int modifier, int total) {
  RollLogEntry* entry = last_entry();
  if (entry == nullptr) {
    return;
  }
  entry->modifier = modifier;
  entry->total = total;
}

}  // namespace hexcore
