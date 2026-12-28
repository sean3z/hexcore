// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <iostream>
#include <string>

inline int g_checks = 0;
inline int g_failures = 0;

#define CHECK(cond)                                                              \
  do {                                                                           \
    ++g_checks;                                                                  \
    if (!(cond)) {                                                               \
      ++g_failures;                                                              \
      std::cerr << __FILE__ << ":" << __LINE__ << " CHECK failed: " #cond "\n"; \
    }                                                                            \
  } while (0)

#define CHECK_EQ(a, b)                                                                  \
  do {                                                                                  \
    ++g_checks;                                                                         \
    const auto _hex_a = (a);                                                            \
    const auto _hex_b = (b);                                                            \
    if (!(_hex_a == _hex_b)) {                                                          \
      ++g_failures;                                                                     \
      std::cerr << __FILE__ << ":" << __LINE__ << " CHECK_EQ failed: " #a " == " #b     \
                << " (" << _hex_a << " vs " << _hex_b << ")\n";                         \
    }                                                                                   \
  } while (0)

#define CHECK_THROWS(expr)                                                              \
  do {                                                                                  \
    ++g_checks;                                                                         \
    bool _hex_threw = false;                                                            \
    try {                                                                               \
      (void)(expr);                                                                     \
    } catch (...) {                                                                     \
      _hex_threw = true;                                                                \
    }                                                                                   \
    if (!_hex_threw) {                                                                  \
      ++g_failures;                                                                     \
      std::cerr << __FILE__ << ":" << __LINE__ << " CHECK_THROWS failed: " #expr "\n"; \
    }                                                                                   \
  } while (0)

void test_dice();
void test_ability();
void test_checks();
void test_initiative();
void test_modifiers();
void test_content();
void test_combat();
void test_throw_action();
void test_magic_missile_total_cover();
void test_enemy_ai_paths_around_wall();
void test_vision();
void test_single_player_follower_joins();
void test_rules_depth();
void test_protocol();
void test_session();
void test_creation();
void test_encounter();
void test_campaign();
void test_inventory();
void test_dialogue();
void test_hazards();
void test_pack();
void test_class_features();
void test_immersion();
void test_sounds();
void test_shop();
void test_doors();
