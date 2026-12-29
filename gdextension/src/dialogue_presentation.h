// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "hexcore/dialogue_text.hpp"
#include "hexcore/error.hpp"

#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

inline void write_dialogue_presentation(Dictionary& dialogue,
                                        const hexcore::DialoguePresentation& presentation) {
  using namespace hexcore;
  ParsedDialogue parsed;
  try {
    parsed = parse_dialogue_text(presentation.markup, presentation.timing);
  } catch (const Error&) {
    parsed.text = presentation.markup;
  }
  if (!presentation.markup.empty()) {
    dialogue["text"] = String::utf8(parsed.text.c_str());
  }
  Array effects;
  Array times;
  for (std::size_t i = 0; i < parsed.effects.size() && i < parsed.times.size(); ++i) {
    effects.push_back(parsed.effects[i]);
    times.push_back(parsed.times[i]);
  }
  Dictionary out;
  out["effects"] = effects;
  out["times"] = times;
  out["chars_per_second"] = presentation.timing.chars_per_second;
  out["blip_pitch"] = presentation.blip_pitch;
  out["voice"] = String::utf8(presentation.voice.c_str());
  dialogue["presentation"] = out;
}

}  // namespace godot
