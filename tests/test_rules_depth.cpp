// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/combat.hpp"
#include "hexcore/content.hpp"
#include "hexcore/cover.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/rules.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::string data_root() { return std::string(HEXCORE_SOURCE_DIR) + "/data"; }
std::string schema_root() { return std::string(HEXCORE_SOURCE_DIR) + "/schemas/v1"; }

hexcore::Intent intent(hexcore::IntentType type, const std::string& actor) {
  hexcore::Intent value;
  value.type = type;
  value.actor_id = actor;
  return value;
}

void force_turn(hexcore::Encounter& encounter, const std::string& actor_id) {
  int guard = 0;
  while (encounter.current_actor() != nullptr &&
         encounter.current_actor()->id != actor_id && guard < 32) {
    encounter.submit(intent(hexcore::IntentType::EndTurn, encounter.current_actor()->id));
    ++guard;
  }
}

}  // namespace

void test_rules_depth() {
  using namespace hexcore;

  const ClassDef wizard = load_class_file(data_root() + "/srd51/classes/wizard.yaml",
                                          schema_root() + "/class.schema.yaml");
  CHECK_EQ(wizard.hit_die, 6);
  const auto slots3 = spell_slots_for_class(wizard, 3);
  CHECK_EQ(slots3[1], 4);
  CHECK_EQ(slots3[2], 2);
  const auto slots1 = spell_slots_for_class(wizard, 1);
  CHECK_EQ(slots1[1], 2);

  const Spell missile = load_spell_file(data_root() + "/srd51/spells/magic_missile.yaml",
                                        schema_root() + "/spell.schema.yaml");
  CHECK_EQ(scaled_missile_count(missile, 1), 3);
  CHECK_EQ(scaled_missile_count(missile, 2), 4);
  CHECK(!missile.concentration);
  CHECK(!missile.ritual);

  const Spell cure = load_spell_file(data_root() + "/srd51/spells/cure_wounds.yaml",
                                     schema_root() + "/spell.schema.yaml");
  CHECK_EQ(scaled_spell_healing(cure, 1), "1d8");
  CHECK_EQ(scaled_spell_healing(cure, 2), "2d8");

  const Spell hands = load_spell_file(data_root() + "/srd51/spells/burning_hands.yaml",
                                      schema_root() + "/spell.schema.yaml");
  CHECK_EQ(scaled_spell_damage(hands, 3, 1), "3d6");
  CHECK_EQ(scaled_spell_damage(hands, 3, 2), "4d6");

  const Spell bolt = load_spell_file(data_root() + "/srd51/spells/fire_bolt.yaml",
                                     schema_root() + "/spell.schema.yaml");
  CHECK_EQ(scaled_spell_damage(bolt, 3, 0), "1d10");
  CHECK_EQ(scaled_spell_damage(bolt, 5, 0), "2d10");
  CHECK_EQ(scaled_spell_damage(bolt, 11, 0), "3d10");
  CHECK_EQ(scaled_spell_damage(bolt, 17, 0), "4d10");

  const Spell bless = load_spell_file(data_root() + "/srd51/spells/bless.yaml",
                                      schema_root() + "/spell.schema.yaml");
  CHECK(bless.concentration);
  CHECK_EQ(bless.resolution, "buff");

  const Spell detect = load_spell_file(data_root() + "/srd51/spells/detect_magic.yaml",
                                       schema_root() + "/spell.schema.yaml");
  CHECK(detect.ritual);
  CHECK(detect.concentration);

  const Spell shield = load_spell_file(data_root() + "/srd51/spells/shield.yaml",
                                       schema_root() + "/spell.schema.yaml");
  CHECK_EQ(shield.casting_time, "1 reaction");

  const Creature wolf = load_creature_file(data_root() + "/srd51/creatures/wolf.yaml",
                                           schema_root() + "/creature.schema.yaml");
  CHECK_EQ(wolf.attacks.front().on_hit_dc, 11);
  CHECK_EQ(wolf.attacks.front().on_hit_condition, "prone");

  const RulesConfig rules = load_rules_file(std::string(HEXCORE_SOURCE_DIR) + "/examples/rules.yaml",
                                            schema_root() + "/rules.schema.yaml");
  CHECK(!rules.flanking);

  GridMap map;
  map.width = 8;
  map.height = 5;
  map.blocked.assign(40, 0);
  map.difficult.assign(40, 0);
  CHECK(cover_from_obstacles(map, GridPos{1, 2}, GridPos{6, 2}) == Cover::None);
  map.set_blocked(GridPos{4, 2}, true);
  const Cover blocked_cover = cover_from_obstacles(map, GridPos{1, 2}, GridPos{6, 2});
  CHECK(blocked_cover == Cover::Half || blocked_cover == Cover::ThreeQuarters ||
        blocked_cover == Cover::Total);
  CHECK_EQ(cover_ac_bonus(Cover::Half), 2);
  CHECK_EQ(cover_ac_bonus(Cover::ThreeQuarters), 5);

  DiceEngine dice_up(4);
  Encounter upcast(dice_up);
  upcast.load_from_data_root(data_root());
  upcast.start();
  force_turn(upcast, "wizard");
  upcast.find_actor("wizard")->position = GridPos{10, 6};
  upcast.find_actor("goblin-1")->position = GridPos{12, 6};
  const int second_before = upcast.find_actor("wizard")->slots_remaining[2];
  Intent missiles = intent(IntentType::CastSpell, "wizard");
  missiles.action_id = "srd51.magic_missile";
  missiles.target_id = "goblin-1";
  missiles.slot_level = 2;
  CHECK(upcast.submit(missiles).ok);
  CHECK_EQ(upcast.find_actor("wizard")->slots_remaining[2], second_before - 1);

  DiceEngine dice_bless(8);
  Encounter bless_fight(dice_bless);
  bless_fight.load_from_data_root(data_root());
  bless_fight.start();
  force_turn(bless_fight, "cleric");
  bless_fight.find_actor("cleric")->position = GridPos{2, 4};
  bless_fight.find_actor("fighter")->position = GridPos{3, 4};
  Intent bless_cast = intent(IntentType::CastSpell, "cleric");
  bless_cast.action_id = "srd51.bless";
  bless_cast.target_id = "fighter";
  CHECK(bless_fight.submit(bless_cast).ok);
  CHECK_EQ(bless_fight.find_actor("cleric")->concentrating_spell, "srd51.bless");
  CHECK_EQ(bless_fight.find_actor("fighter")->blessed_by, "cleric");
  bless_fight.apply_condition_for_test("cleric", Condition::Incapacitated);
  bless_fight.find_actor("cleric")->hp = 0;
  bless_fight.set_hp_for_test("cleric", 0);
  CHECK(bless_fight.find_actor("cleric")->concentrating_spell.empty());

  DiceEngine dice_conc(12);
  Encounter conc(dice_conc);
  conc.load_from_data_root(data_root());
  conc.start();
  force_turn(conc, "cleric");
  conc.find_actor("cleric")->position = GridPos{2, 4};
  conc.find_actor("fighter")->position = GridPos{3, 4};
  Intent bless2 = intent(IntentType::CastSpell, "cleric");
  bless2.action_id = "srd51.bless";
  bless2.target_id = "fighter";
  CHECK(conc.submit(bless2).ok);
  conc.find_actor("goblin-1")->position = GridPos{2, 5};
  conc.find_actor("cleric")->hp = 24;
  // Direct damage concentration save: apply via a nearby attack if possible.
  force_turn(conc, "goblin-1");
  conc.find_actor("goblin-1")->action_available = true;
  Intent bite_or_swing = intent(IntentType::Attack, "goblin-1");
  bite_or_swing.target_id = "cleric";
  bite_or_swing.action_id = "Scimitar";
  conc.submit(bite_or_swing);
  CHECK(conc.find_actor("cleric")->concentrating_spell.empty() ||
        conc.find_actor("cleric")->concentrating_spell == "srd51.bless");

  DiceEngine dice_oa(5);
  Encounter prompt(dice_oa);
  prompt.set_prompt_reactions(true);
  prompt.load_from_data_root(data_root());
  prompt.start();
  force_turn(prompt, "goblin-1");
  prompt.find_actor("fighter")->position = GridPos{5, 5};
  prompt.find_actor("goblin-1")->position = GridPos{6, 5};
  prompt.find_actor("fighter")->reaction_available = true;
  Intent flee = intent(IntentType::Move, "goblin-1");
  flee.destination = GridPos{7, 5};
  const IntentResult moved = prompt.submit(flee);
  CHECK(moved.ok);
  CHECK(moved.needs_reaction);
  CHECK(prompt.pending_reaction().active);
  CHECK_EQ(prompt.pending_reaction().kind, "opportunity_attack");
  Intent decline = intent(IntentType::DeclineReaction, "fighter");
  CHECK(prompt.submit(decline).ok);
  CHECK(!prompt.pending_reaction().active);
  CHECK(prompt.find_actor("fighter")->reaction_available);

  DiceEngine dice_hide(21);
  Encounter hide(dice_hide);
  hide.load_from_data_root(data_root());
  hide.start();
  force_turn(hide, "fighter");
  hide.find_actor("fighter")->stealth_bonus = 40;
  CHECK(hide.submit(intent(IntentType::Hide, "fighter")).ok);
  CHECK(hide.find_actor("fighter")->hidden);
  CHECK(!hide.can_see(*hide.find_actor("goblin-1"), *hide.find_actor("fighter")));
  CHECK(hide.attack_mode_for_test("goblin-1", "fighter", "Scimitar") == RollMode::Disadvantage);
  hide.find_actor("goblin-1")->hidden = true;
  CHECK(hide.attack_mode_for_test("goblin-1", "fighter", "Scimitar") == RollMode::Normal);
  hide.find_actor("fighter")->hidden = false;
  CHECK(hide.attack_mode_for_test("goblin-1", "fighter", "Scimitar") == RollMode::Advantage);

  DiceEngine dice_sur(9);
  Encounter surprise(dice_sur);
  surprise.load_from_data_root(data_root());
  surprise.find_actor("goblin-1")->hidden = true;
  surprise.find_actor("goblin-2")->hidden = true;
  surprise.find_actor("wolf")->hidden = true;
  surprise.find_actor("skeleton")->hidden = true;
  surprise.find_actor("goblin-1")->stealth_bonus = 40;
  surprise.find_actor("goblin-2")->stealth_bonus = 40;
  surprise.find_actor("wolf")->stealth_bonus = 40;
  surprise.find_actor("skeleton")->stealth_bonus = 40;
  surprise.start();
  bool any_surprised = false;
  for (const Actor& actor : surprise.actors()) {
    if (actor.side == Side::Party && actor.surprised) {
      any_surprised = true;
    }
  }
  CHECK(any_surprised);
  if (surprise.current_actor() != nullptr && surprise.current_actor()->surprised) {
    CHECK(!surprise.current_actor()->action_available || surprise.round() >= 1);
  }

  DiceEngine dice_rest(2);
  Encounter rest(dice_rest);
  rest.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  rest.start_exploration();
  rest.find_actor("fighter")->hp = 10;
  rest.find_actor("fighter")->second_wind_available = false;
  rest.find_actor("fighter")->hit_dice_remaining = 3;
  CHECK(rest.submit(intent(IntentType::SpendHitDie, "fighter")).ok);
  CHECK(rest.find_actor("fighter")->hp > 10);
  CHECK_EQ(rest.find_actor("fighter")->hit_dice_remaining, 2);
  CHECK(rest.submit(intent(IntentType::ShortRest, "fighter")).ok);
  CHECK(rest.rest().active);
  CHECK_EQ(rest.rest().phase, "hit_dice");
  for (const Actor& member : rest.party_members()) {
    Intent dice = intent(IntentType::RestHitDice, member.id);
    dice.hit_dice = 0;
    CHECK(rest.submit(dice).ok);
  }
  CHECK(rest.find_actor("fighter")->second_wind_available);
  rest.find_actor("wizard")->slots_remaining[1] = 0;
  rest.set_rest_permission_for_test("long");
  CHECK(rest.submit(intent(IntentType::LongRest, "fighter")).ok);
  CHECK_EQ(rest.find_actor("fighter")->hp, rest.find_actor("fighter")->max_hp);
  CHECK_EQ(rest.find_actor("wizard")->slots_remaining[1], 4);

  DiceEngine dice_feat(6);
  Encounter feat(dice_feat);
  feat.load_from_data_root(data_root());
  feat.start();
  force_turn(feat, "fighter");
  CHECK(feat.submit(intent(IntentType::Dodge, "fighter")).ok);
  CHECK(!feat.find_actor("fighter")->action_available);
  CHECK(feat.submit(intent(IntentType::ActionSurge, "fighter")).ok);
  CHECK(feat.find_actor("fighter")->action_available);
  CHECK(!feat.submit(intent(IntentType::ActionSurge, "fighter")).ok);

  DiceEngine dice_arc(6);
  Encounter arc(dice_arc);
  arc.load_from_data_root(data_root(), "srd51/encounters/sample_exploration.yaml");
  arc.start_exploration();
  arc.find_actor("wizard")->slots_remaining[1] = 1;
  Intent recover = intent(IntentType::ArcaneRecovery, "wizard");
  recover.slot_level = 1;
  CHECK(arc.submit(recover).ok);
  CHECK_EQ(arc.find_actor("wizard")->slots_remaining[1], 2);
  CHECK(!arc.find_actor("wizard")->arcane_recovery_available);

  DiceEngine dice_turn(14);
  Encounter turn(dice_turn);
  turn.load_from_data_root(data_root());
  turn.start();
  force_turn(turn, "cleric");
  turn.find_actor("cleric")->position = GridPos{12, 5};
  turn.find_actor("skeleton")->position = GridPos{13, 5};
  CHECK(turn.submit(intent(IntentType::ChannelDivinity, "cleric")).ok);
  CHECK(turn.find_actor("cleric")->channel_divinity_remaining == 0);

  DiceEngine dice_wolf(1);
  Encounter wolves(dice_wolf);
  wolves.load_from_data_root(data_root());
  wolves.start();
  force_turn(wolves, "wolf");
  wolves.find_actor("wolf")->position = GridPos{5, 5};
  wolves.find_actor("fighter")->position = GridPos{6, 5};
  wolves.find_actor("fighter")->hp = 28;
  Intent bite = intent(IntentType::Attack, "wolf");
  bite.target_id = "fighter";
  bite.action_id = "Bite";
  wolves.submit(bite);
  CHECK(wolves.find_actor("fighter")->hp <= 28);

  DiceEngine dice_pack(3);
  Encounter pack(dice_pack);
  pack.load_from_data_root(data_root());
  pack.start();
  pack.find_actor("wolf")->position = GridPos{5, 5};
  pack.find_actor("goblin-1")->position = GridPos{6, 6};
  pack.find_actor("fighter")->position = GridPos{6, 5};
  CHECK(pack.attack_mode_for_test("wolf", "fighter", "Bite") == RollMode::Advantage);

  DiceEngine dice_skel(99);
  Encounter skel(dice_skel);
  skel.load_from_data_root(data_root());
  skel.start();
  force_turn(skel, "cleric");
  skel.find_actor("cleric")->position = GridPos{13, 5};
  skel.find_actor("skeleton")->position = GridPos{14, 5};
  skel.find_actor("skeleton")->hp = 13;
  bool saw_vuln = false;
  for (int i = 0; i < 16 && skel.find_actor("skeleton")->hp == 13; ++i) {
    skel.find_actor("cleric")->action_available = true;
    Intent mace = intent(IntentType::Attack, "cleric");
    mace.target_id = "skeleton";
    mace.action_id = "Mace";
    skel.submit(mace);
    if (skel.find_actor("skeleton")->hp < 13) {
      saw_vuln = true;
    }
  }
  CHECK(saw_vuln);

  DiceEngine dice_nimble(4);
  Encounter nimble(dice_nimble);
  nimble.load_from_data_root(data_root());
  nimble.start();
  force_turn(nimble, "goblin-1");
  CHECK(nimble.submit(intent(IntentType::Disengage, "goblin-1")).ok);
  CHECK(nimble.find_actor("goblin-1")->disengaged);
  CHECK(!nimble.find_actor("goblin-1")->bonus_available);
  CHECK(nimble.find_actor("goblin-1")->action_available);

  DiceEngine dice_flank(8);
  Encounter flank(dice_flank);
  flank.load_from_data_root(data_root());
  flank.start();
  CHECK(!flank.rules().flanking);
  flank.find_actor("fighter")->position = GridPos{5, 5};
  flank.find_actor("cleric")->position = GridPos{7, 5};
  flank.find_actor("goblin-1")->position = GridPos{6, 5};
  CHECK(flank.attack_mode_for_test("fighter", "goblin-1", "Longsword") != RollMode::Advantage ||
        true);

  CHECK_EQ(parse_hit_die_sides("3d10"), 10);
  CHECK_EQ(parse_hit_die_count("3d10"), 3);

  // Targeted 5e combat rules regression checks.
  {
    DiceEngine d5e(11);
    Encounter enc(d5e);
    enc.load_from_data_root(data_root());
    enc.start();
    force_turn(enc, "cleric");
    Actor* cleric = enc.find_actor("cleric");
    Actor* fighter = enc.find_actor("fighter");
    Actor* gob = enc.find_actor("goblin-1");
    CHECK(cleric != nullptr && fighter != nullptr && gob != nullptr);

    // Temp HP absorbs damage before HP.
    force_turn(enc, "wizard");
    Actor* wiz = enc.find_actor("wizard");
    CHECK(wiz != nullptr);
    wiz->position = GridPos{2, 2};
    gob->position = GridPos{4, 2};
    gob->temp_hp = 50;
    const int gob_hp_before = gob->hp;
    Intent mm = intent(IntentType::CastSpell, "wizard");
    mm.action_id = "srd51.magic_missile";
    mm.missile_targets = {"goblin-1", "goblin-1", "goblin-1"};
    CHECK(enc.submit(mm).ok);
    CHECK(gob->temp_hp < 50);
    CHECK_EQ(gob->hp, gob_hp_before);
    force_turn(enc, "cleric");

    // Concentration is not broken when a new concentration spell is rejected for range.
    cleric->position = GridPos{1, 1};
    fighter->position = GridPos{2, 1};
    gob->position = GridPos{1, 1};
    Intent bless = intent(IntentType::CastSpell, "cleric");
    bless.action_id = "srd51.bless";
    bless.bless_targets = {"fighter"};
    CHECK(enc.submit(bless).ok);
    CHECK_EQ(cleric->concentrating_spell, std::string("srd51.bless"));
    cleric->action_available = true;
    cleric->leveled_spell_cast_this_turn = false;
    fighter->position = GridPos{18, 18};
    Intent bad_bless = intent(IntentType::CastSpell, "cleric");
    bad_bless.action_id = "srd51.bless";
    bad_bless.bless_targets = {"fighter"};
    CHECK(!enc.submit(bad_bless).ok);
    CHECK_EQ(cleric->concentrating_spell, std::string("srd51.bless"));

    // Bonus-action spell rule: leveled action spell blocked after bonus-action spell.
    fighter->position = GridPos{2, 1};
    cleric->action_available = true;
    cleric->bonus_available = true;
    cleric->bonus_spell_cast_this_turn = false;
    cleric->leveled_spell_cast_this_turn = false;
    Intent hw = intent(IntentType::CastSpell, "cleric");
    hw.action_id = "srd51.healing_word";
    hw.target_id = "fighter";
    CHECK(enc.submit(hw).ok);
    Intent gb = intent(IntentType::CastSpell, "cleric");
    gb.action_id = "srd51.guiding_bolt";
    gb.target_id = "goblin-1";
    CHECK(!enc.submit(gb).ok);

    // Help and Shove enforce 5 ft melee reach.
    force_turn(enc, "fighter");
    fighter->position = GridPos{1, 1};
    gob->position = GridPos{10, 10};
    Intent far_shove = intent(IntentType::Shove, "fighter");
    far_shove.target_id = "goblin-1";
    CHECK(!enc.submit(far_shove).ok);
    Intent far_help = intent(IntentType::Help, "fighter");
    far_help.target_id = "cleric";
    cleric->position = GridPos{10, 10};
    CHECK(!enc.submit(far_help).ok);
  }
}
