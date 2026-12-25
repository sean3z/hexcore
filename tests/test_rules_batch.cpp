// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/condition.hpp"
#include "hexcore/content.hpp"

#include <string>

void test_rules_batch() {
  CHECK_EQ(std::string(hexcore::condition_name(hexcore::Condition::Paralyzed)), "paralyzed");
  CHECK(hexcore::parse_condition("invisible") == hexcore::Condition::Invisible);
  const std::string root = HEXCORE_SOURCE_DIR;
  const hexcore::Spell aid = hexcore::load_spell_file(root + "/data/srd51/spells/aid.yaml",
                                                      root + "/schemas/v1/spell.schema.yaml");
  CHECK_EQ(aid.resolution, "effect");
  const hexcore::Spell hold = hexcore::load_spell_file(root + "/data/srd51/spells/hold_person.yaml",
                                                       root + "/schemas/v1/spell.schema.yaml");
  CHECK_EQ(hold.resolution, "save");
}
