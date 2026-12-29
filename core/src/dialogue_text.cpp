// SPDX-License-Identifier: Apache-2.0
#include "hexcore/dialogue_text.hpp"

#include "hexcore/error.hpp"

namespace hexcore {

ParsedDialogue parse_dialogue_text(const std::string& markup, const DialogueTiming& timing) {
  ParsedDialogue parsed;
  std::vector<std::string> chars;
  std::vector<int> stack;
  for (std::size_t i = 0; i < markup.size();) {
    bool tag = false;
    if (markup[i] == '[') {
      for (const char* name : {"wave", "shake"}) {
        const int effect = std::string(name) == "wave" ? 1 : 2;
        const std::string open = "[" + std::string(name) + "]";
        const std::string close = "[/" + std::string(name) + "]";
        if (markup.compare(i, open.size(), open) == 0) {
          stack.push_back(effect);
          i += open.size();
          tag = true;
          break;
        }
        if (markup.compare(i, close.size(), close) == 0) {
          if (stack.empty() || stack.back() != effect) {
            throw Error("mismatched dialogue tag: " + close);
          }
          stack.pop_back();
          i += close.size();
          tag = true;
          break;
        }
      }
    }
    if (tag) {
      continue;
    }
    std::size_t end = i + 1;
    while (end < markup.size() &&
           (static_cast<unsigned char>(markup[end]) & 0xc0) == 0x80) {
      ++end;
    }
    chars.push_back(markup.substr(i, end - i));
    parsed.effects.push_back(stack.empty() ? 0 : stack.back());
    i = end;
  }
  if (!stack.empty()) {
    throw Error(std::string("unclosed dialogue tag: [") +
                (stack.back() == 1 ? "wave" : "shake") + "]");
  }

  auto sentence = [](const std::string& c) {
    return c == "." || c == "!" || c == "?" || c == "\xE2\x80\xA6";
  };
  auto digit = [](const std::string& c) {
    return c.size() == 1 && c[0] >= '0' && c[0] <= '9';
  };
  const float cps = timing.chars_per_second > 0.0f ? timing.chars_per_second : 75.0f;
  float time = 0.0f;
  for (std::size_t i = 0; i < chars.size(); ++i) {
    parsed.text += chars[i];
    if (i > 0) {
      const std::string& previous = chars[i - 1];
      const std::string& current = chars[i];
      const bool numeric = i >= 2 && digit(chars[i - 2]) && digit(current);
      time += 1.0f / cps;
      if (previous == ",") {
        if (!numeric) {
          time += timing.comma_pause;
        }
      } else if (sentence(previous) && !sentence(current) && !numeric) {
        time += timing.sentence_pause;
      }
    }
    parsed.times.push_back(time);
  }
  return parsed;
}

}  // namespace hexcore
