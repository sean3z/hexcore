// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/actor.hpp"

#include <cctype>
#include <string>
#include <vector>

namespace hexcore {

inline void number_duplicate_enemies(std::vector<Actor>& actors) {
  auto eligible = [](const Actor& actor) {
    return actor.side == Side::Enemy && !actor.is_npc;
  };
  auto used = [&](const std::string& name) {
    for (const Actor& actor : actors) {
      if (actor.name == name) return true;
    }
    return false;
  };
  std::vector<std::string> bases;
  for (const Actor& actor : actors) {
    if (!eligible(actor)) continue;
    int same = 0;
    bool numbered = false;
    const std::string prefix = actor.name + " ";
    for (const Actor& other : actors) {
      if (!eligible(other)) continue;
      if (other.name == actor.name) ++same;
      if (other.name.size() > prefix.size() && other.name.compare(0, prefix.size(), prefix) == 0) {
        bool digits = true;
        for (std::size_t i = prefix.size(); i < other.name.size(); ++i) {
          if (!std::isdigit(static_cast<unsigned char>(other.name[i]))) digits = false;
        }
        numbered = numbered || digits;
      }
    }
    if (same > 1 || numbered) {
      bool seen = false;
      for (const std::string& base : bases) seen = seen || base == actor.name;
      if (!seen) bases.push_back(actor.name);
    }
  }
  for (const std::string& base : bases) {
    int number = 1;
    for (Actor& actor : actors) {
      if (!eligible(actor) || actor.name != base) continue;
      while (used(base + " " + std::to_string(number))) ++number;
      actor.name = base + " " + std::to_string(number++);
    }
  }
}

}  // namespace hexcore
