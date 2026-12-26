// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/runtime.hpp"
#include "hexcore/signals.hpp"

#include <string>
#include <vector>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_runtime() {
  using namespace hexcore;

  LiveRuntime& runtime = live_runtime();
  runtime.reseed(7);
  CHECK_EQ(runtime.dice().seed(), 7u);
  const int first = runtime.dice().roll_die(20);
  CHECK(first >= 1 && first <= 20);

  runtime.reset_play();
  CHECK(runtime.encounter() != nullptr);
  CHECK(runtime.campaign() != nullptr);
  CHECK(&runtime.encounter()->dice() == &runtime.dice());

  std::vector<std::string> seen;
  const int listener = runtime_signals().subscribe([&](const RuntimeSignal& signal) {
    seen.push_back(signal.name + ":" + signal.subject);
  });

  const std::string root = HEXCORE_SOURCE_DIR;
  DiceEngine dice(11);
  Encounter encounter(dice);
  encounter.load_from_data_root(root + "/data", "srd51/encounters/sample_skirmish.yaml");
  encounter.start();
  encounter.setup_single_player("player-1", "fighter");

  bool started = false;
  bool turn = false;
  for (const std::string& item : seen) {
    if (item.rfind("combat.started:", 0) == 0) {
      started = true;
    }
    if (item.rfind("combat.turn_started:", 0) == 0) {
      turn = true;
    }
  }
  CHECK(started);
  CHECK(turn);

  runtime_signals().unsubscribe(listener);
}
