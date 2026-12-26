// SPDX-License-Identifier: Apache-2.0
#include "hexcore/condition.hpp"

#include "hexcore/error.hpp"

#include <algorithm>
#include <cctype>

namespace hexcore {
namespace {

std::string lower_copy(std::string_view text) {
  std::string out(text);
  for (char& ch : out) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return out;
}

}  // namespace

const char* condition_name(Condition condition) {
  switch (condition) {
    case Condition::Prone:
      return "prone";
    case Condition::Poisoned:
      return "poisoned";
    case Condition::Frightened:
      return "frightened";
    case Condition::Unconscious:
      return "unconscious";
    case Condition::Incapacitated:
      return "incapacitated";
    case Condition::Dead:
      return "dead";
    case Condition::Stable:
      return "stable";
    case Condition::Restrained:
      return "restrained";
    case Condition::Blinded:
      return "blinded";
    case Condition::Charmed:
      return "charmed";
    case Condition::Deafened:
      return "deafened";
    case Condition::Grappled:
      return "grappled";
    case Condition::Invisible:
      return "invisible";
    case Condition::Paralyzed:
      return "paralyzed";
    case Condition::Petrified:
      return "petrified";
    case Condition::Stunned:
      return "stunned";
    case Condition::Exhaustion:
      return "exhaustion";
  }
  throw Error("unknown condition");
}

Condition parse_condition(std::string_view text) {
  const std::string key = lower_copy(text);
  if (key == "prone") {
    return Condition::Prone;
  }
  if (key == "poisoned") {
    return Condition::Poisoned;
  }
  if (key == "frightened") {
    return Condition::Frightened;
  }
  if (key == "unconscious") {
    return Condition::Unconscious;
  }
  if (key == "incapacitated") {
    return Condition::Incapacitated;
  }
  if (key == "dead") {
    return Condition::Dead;
  }
  if (key == "stable") {
    return Condition::Stable;
  }
  if (key == "restrained") {
    return Condition::Restrained;
  }
  if (key == "blinded") {
    return Condition::Blinded;
  }
  if (key == "charmed") {
    return Condition::Charmed;
  }
  if (key == "deafened") {
    return Condition::Deafened;
  }
  if (key == "grappled") {
    return Condition::Grappled;
  }
  if (key == "invisible") {
    return Condition::Invisible;
  }
  if (key == "paralyzed") {
    return Condition::Paralyzed;
  }
  if (key == "petrified") {
    return Condition::Petrified;
  }
  if (key == "stunned") {
    return Condition::Stunned;
  }
  if (key == "exhaustion") {
    return Condition::Exhaustion;
  }
  throw Error("unknown condition");
}

bool has_condition(const std::vector<Condition>& conditions, Condition condition) {
  return std::find(conditions.begin(), conditions.end(), condition) != conditions.end();
}

void add_condition(std::vector<Condition>& conditions, Condition condition) {
  if (!has_condition(conditions, condition)) {
    conditions.push_back(condition);
  }
}

void remove_condition(std::vector<Condition>& conditions, Condition condition) {
  conditions.erase(std::remove(conditions.begin(), conditions.end(), condition),
                   conditions.end());
}

}  // namespace hexcore
