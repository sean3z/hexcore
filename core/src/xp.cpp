// SPDX-License-Identifier: Apache-2.0
#include "hexcore/xp.hpp"

#include <cctype>
#include <string>

namespace hexcore {
namespace {

std::string trim_copy(std::string text) {
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
    text.erase(text.begin());
  }
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
    text.pop_back();
  }
  return text;
}

}  // namespace

int xp_for_challenge(const std::string& challenge) {
  const std::string cr = trim_copy(challenge);
  if (cr == "0") {
    return 10;
  }
  if (cr == "1/8") {
    return 25;
  }
  if (cr == "1/4") {
    return 50;
  }
  if (cr == "1/2") {
    return 100;
  }
  if (cr == "1") {
    return 200;
  }
  if (cr == "2") {
    return 450;
  }
  if (cr == "3") {
    return 700;
  }
  if (cr == "4") {
    return 1100;
  }
  if (cr == "5") {
    return 1800;
  }
  if (cr == "6") {
    return 2300;
  }
  if (cr == "7") {
    return 2900;
  }
  if (cr == "8") {
    return 3900;
  }
  if (cr == "9") {
    return 5000;
  }
  if (cr == "10") {
    return 5900;
  }
  return 0;
}

int creature_xp_value(int listed_xp, const std::string& challenge) {
  if (listed_xp > 0) {
    return listed_xp;
  }
  return xp_for_challenge(challenge);
}

int split_xp(int total_xp, int party_size) {
  if (total_xp <= 0 || party_size <= 0) {
    return 0;
  }
  return total_xp / party_size;
}

int defeated_enemy_xp(const std::vector<Actor>& actors) {
  int total = 0;
  for (const Actor& actor : actors) {
    if (actor.side != Side::Enemy) {
      continue;
    }
    if (actor.hp > 0 && actor.alive()) {
      continue;
    }
    total += creature_xp_value(actor.xp, actor.challenge);
  }
  return total;
}

int party_xp_share(const std::vector<Actor>& actors) {
  int party = 0;
  for (const Actor& actor : actors) {
    if (actor.side == Side::Party && actor.is_pc) {
      ++party;
    }
  }
  return split_xp(defeated_enemy_xp(actors), party);
}

}  // namespace hexcore
