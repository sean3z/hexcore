// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string>
#include <vector>

namespace hexcore {

struct DialogueTiming {
  float chars_per_second = 75.0f;
  float comma_pause = 0.05f;
  float sentence_pause = 0.12f;
};

struct DialoguePresentation {
  std::string markup;
  std::string voice;
  float blip_pitch = 1.0f;
  DialogueTiming timing;
};

struct ParsedDialogue {
  std::string text;
  // One entry per Unicode character. Effects: 0 none, 1 wave, 2 shake.
  std::vector<int> effects;
  // Seconds from the start of the line until each character appears.
  std::vector<float> times;
};

// Parses [wave]...[/wave] and [shake]...[/shake]. Other brackets are literal.
ParsedDialogue parse_dialogue_text(const std::string& markup,
                                   const DialogueTiming& timing = {});

}  // namespace hexcore
