// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace hexcore {

enum class Condition {
  Prone,
  Poisoned,
  Frightened,
  Unconscious,
  Incapacitated,
  Dead,
  Stable,
  Restrained
};

const char* condition_name(Condition condition);
Condition parse_condition(std::string_view text);
bool has_condition(const std::vector<Condition>& conditions, Condition condition);
void add_condition(std::vector<Condition>& conditions, Condition condition);
void remove_condition(std::vector<Condition>& conditions, Condition condition);

}  // namespace hexcore
