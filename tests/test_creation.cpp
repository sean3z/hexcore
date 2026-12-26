// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/content.hpp"
#include "hexcore/creation.hpp"
#include "hexcore/dice.hpp"
#include "hexcore/session.hpp"

#include <algorithm>
#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

namespace {

std::string data_root() { return std::string(HEXCORE_SOURCE_DIR) + "/data"; }
std::string schema_root() { return std::string(HEXCORE_SOURCE_DIR) + "/schemas/v1"; }
std::string rules_path() { return std::string(HEXCORE_SOURCE_DIR) + "/examples/rules.yaml"; }

hexcore::CreationCatalog catalog() {
  return hexcore::load_creation_catalog(data_root(), schema_root(), rules_path());
}

hexcore::AbilityScores array_scores(int str, int dex, int con, int intel, int wis, int cha) {
  hexcore::AbilityScores scores;
  scores.strength = str;
  scores.dexterity = dex;
  scores.constitution = con;
  scores.intelligence = intel;
  scores.wisdom = wis;
  scores.charisma = cha;
  return scores;
}

hexcore::CreationDraft fighter_draft() {
  hexcore::CreationDraft draft;
  draft.name = "Ryn";
  draft.race = "human";
  draft.class_id = "fighter";
  draft.background = "acolyte";
  draft.ability_method = hexcore::AbilityMethod::StandardArray;
  draft.abilities = array_scores(15, 14, 13, 8, 12, 10);
  draft.skills = {"athletics", "perception"};
  draft.fighting_style = "defense";
  draft.equipment_choices = {0, 0, 1, 0};
  return draft;
}

hexcore::CreationDraft wizard_draft() {
  hexcore::CreationDraft draft;
  draft.name = "Iri";
  draft.race = "elf";
  draft.subrace = "high_elf";
  draft.class_id = "wizard";
  draft.background = "acolyte";
  draft.ability_method = hexcore::AbilityMethod::StandardArray;
  draft.abilities = array_scores(8, 14, 13, 15, 12, 10);
  draft.skills = {"arcana", "history"};
  draft.equipment_choices = {0, 1, 0, 0};
  draft.cantrips = {"srd51.fire_bolt", "srd51.ray_of_frost", "srd51.mage_hand"};
  draft.racial_cantrip = "srd51.light";
  draft.spells = {"srd51.magic_missile", "srd51.shield", "srd51.detect_magic",
                  "srd51.mage_armor", "srd51.sleep", "srd51.burning_hands"};
  draft.languages = {"draconic"};
  return draft;
}

hexcore::CreationDraft cleric_draft() {
  hexcore::CreationDraft draft;
  draft.name = "Bram";
  draft.race = "dwarf";
  draft.subrace = "hill_dwarf";
  draft.class_id = "cleric";
  draft.background = "acolyte";
  draft.subclass = "life";
  draft.ability_method = hexcore::AbilityMethod::PointBuy;
  // 15, 8, 14, 10, 15, 8 = 9+0+7+2+9+0 = 27
  draft.abilities = array_scores(15, 8, 14, 10, 15, 8);
  draft.skills = {"medicine", "persuasion"};
  draft.equipment_choices = {0, 0, 1, 0, 0};
  draft.cantrips = {"srd51.sacred_flame", "srd51.guidance", "srd51.spare_the_dying"};
  draft.tool_choice = "smiths_tools";
  return draft;
}

hexcore::CreationDraft rogue_draft() {
  hexcore::CreationDraft draft;
  draft.name = "Sable";
  draft.race = "halfling";
  draft.subrace = "lightfoot";
  draft.class_id = "rogue";
  draft.background = "acolyte";
  draft.ability_method = hexcore::AbilityMethod::StandardArray;
  draft.abilities = array_scores(8, 15, 14, 12, 10, 13);
  draft.skills = {"stealth", "acrobatics", "perception", "deception"};
  draft.expertise = {"stealth", "perception"};
  draft.equipment_choices = {0, 0, 0, 0};
  return draft;
}

void fill_cleric_spells(hexcore::CreationDraft& draft, const hexcore::CreationCatalog& pack) {
  hexcore::CreationResult preview = hexcore::validate_draft(draft, pack);
  (void)preview;
  // Hill dwarf: wis 15+1=16, modifier +3, prepared = 4 at level 1.
  draft.spells = {"srd51.guiding_bolt", "srd51.healing_word", "srd51.shield_of_faith",
                  "srd51.sanctuary"};
}

hexcore::LevelUpChoice basic_level(const std::string& class_id, int next_level) {
  hexcore::LevelUpChoice choice;
  if (class_id == "wizard" && next_level == 2) {
    choice.subclass = "evocation";
  }
  if ((class_id == "fighter" || class_id == "rogue") && next_level == 3) {
    choice.subclass = class_id == "fighter" ? "champion" : "thief";
  }
  if (next_level == 4) {
    choice.asi_one = hexcore::Ability::Constitution;
    choice.asi_one_amount = 2;
  }
  if (class_id == "wizard") {
    if (next_level == 2) {
      choice.new_spells = {"srd51.charm_person", "srd51.thunderwave"};
    } else if (next_level == 3) {
      choice.new_spells = {"srd51.scorching_ray", "srd51.misty_step"};
    } else if (next_level == 4) {
      choice.new_cantrips = {"srd51.prestidigitation"};
      choice.new_spells = {"srd51.invisibility", "srd51.mirror_image"};
    } else if (next_level == 5) {
      choice.new_spells = {"srd51.fireball", "srd51.counterspell"};
    }
  }
  if (class_id == "cleric" && next_level == 4) {
    choice.new_cantrips = {"srd51.light"};
  }
  return choice;
}

}  // namespace

void test_creation() {
  using namespace hexcore;

  const CreationCatalog pack = catalog();
  CHECK(pack.races.size() >= 9);
  CHECK(pack.classes.count("fighter") == 1);
  CHECK(pack.classes.count("rogue") == 1);
  CHECK(pack.backgrounds.count("acolyte") == 1);
  CHECK_EQ(pack.classes.at("fighter").hit_die, 10);
  CHECK(pack.races.at("dwarf").model.empty());
  CHECK(pack.races.at("human").model.empty());
  CHECK(pack.races.at("halfling").model_scale < pack.races.at("human").model_scale);
  CHECK(pack.races.at("gnome").model_scale < pack.races.at("human").model_scale);
  CHECK_EQ(pack.races.at("dwarf").model_width > 1.0f, true);
  CHECK_EQ(pack.classes.at("fighter").model, "res://assets/kaykit/adventurers/Knight.glb");
  CHECK_EQ(pack.classes.at("wizard").model, "res://assets/kaykit/adventurers/Mage.glb");
  if (pack.classes.at("cleric").model.find("/extras/") != std::string::npos) {
    CHECK_EQ(pack.classes.at("cleric").model, "res://assets/kaykit/extras/characters/Cleric.glb");
  } else {
    CHECK_EQ(pack.classes.at("cleric").model, "res://assets/kaykit/adventurers/Knight.glb");
  }
  CHECK_EQ(pack.classes.at("rogue").model, "res://assets/kaykit/adventurers/Rogue_Hooded.glb");
  CHECK(pack.classes.size() >= 12);
  CHECK_EQ(pack.classes.at("barbarian").model, "res://assets/kaykit/adventurers/Barbarian.glb");
  CHECK_EQ(pack.classes.at("paladin").model, "res://assets/kaykit/adventurers/Knight.glb");
  CHECK_EQ(pack.classes.at("sorcerer").model, "res://assets/kaykit/adventurers/Mage.glb");
  const RaceDef modeled = load_race_yaml(
      "schema_version: 1\nid: srd51.race.human\nname: Human\nsize: Medium\nspeed: 30\nmodel: res://models/human.glb\n",
      "schema_version: 1\nrequired:\n  schema_version: int\n  id: string\n  name: string\n  size: string\n  speed: int\noptional:\n  model: string\n");
  CHECK_EQ(modeled.model, "res://models/human.glb");
  CHECK_EQ(pack.classes.at("wizard").subclass_level, 2);
  CHECK_EQ(pack.classes.at("cleric").subclass_level, 1);
  CHECK_EQ(pack.classes.at("rogue").subclass_level, 3);
  CHECK_EQ(xp_for_level(1), 0);
  CHECK_EQ(xp_for_level(2), 300);
  CHECK_EQ(xp_for_level(5), 6500);
  CHECK_EQ(xp_for_level(6), 14000);
  CHECK_EQ(xp_for_level(20), 355000);
  CHECK_EQ(proficiency_bonus(20), 6);
  CHECK_EQ(level_for_xp(299), 1);
  CHECK_EQ(level_for_xp(300), 2);
  CHECK_EQ(proficiency_bonus(4), 2);
  CHECK_EQ(proficiency_bonus(5), 3);
  CHECK_EQ(point_buy_cost(15), 9);
  CHECK_EQ(average_hp_gain(10), 6);

  DiceEngine dice(42);
  const auto rolled = roll_ability_scores(dice);
  CHECK_EQ(rolled.size(), 6u);
  CHECK_EQ(dice.log().size(), 6u);
  for (int score : rolled) {
    CHECK(score >= 3 && score <= 18);
  }

  CreationDraft bad_array = fighter_draft();
  bad_array.abilities.strength = 16;
  CHECK(!validate_draft(bad_array, pack).ok);

  CreationDraft bad_points = cleric_draft();
  fill_cleric_spells(bad_points, pack);
  bad_points.abilities.strength = 14;
  CHECK(!validate_draft(bad_points, pack).ok);

  CreationDraft missing_subrace = wizard_draft();
  missing_subrace.subrace.clear();
  CHECK(!validate_draft(missing_subrace, pack).ok);

  CreationDraft dup_skill = fighter_draft();
  dup_skill.skills = {"athletics", "athletics"};
  CHECK(!validate_draft(dup_skill, pack).ok);

  CreationDraft granted = fighter_draft();
  granted.skills = {"insight", "athletics"};
  CHECK(!validate_draft(granted, pack).ok);

  CreationDraft no_style = fighter_draft();
  no_style.fighting_style.clear();
  CHECK(!validate_draft(no_style, pack).ok);

  CreationDraft early_subclass = fighter_draft();
  early_subclass.subclass = "champion";
  CHECK(!validate_draft(early_subclass, pack).ok);

  CreationDraft cleric_no_domain = cleric_draft();
  fill_cleric_spells(cleric_no_domain, pack);
  cleric_no_domain.subclass.clear();
  CHECK(!validate_draft(cleric_no_domain, pack).ok);

  CreationDraft wizard_short_book = wizard_draft();
  wizard_short_book.spells = {"srd51.magic_missile"};
  CHECK(!validate_draft(wizard_short_book, pack).ok);

  CreationDraft rogue_no_expertise = rogue_draft();
  rogue_no_expertise.expertise.clear();
  CHECK(!validate_draft(rogue_no_expertise, pack).ok);

  CreationDraft rolled_draft = fighter_draft();
  rolled_draft.ability_method = AbilityMethod::Rolled;
  rolled_draft.rolled_scores = rolled;
  rolled_draft.abilities.strength = rolled[0];
  rolled_draft.abilities.dexterity = rolled[1];
  rolled_draft.abilities.constitution = rolled[2];
  rolled_draft.abilities.intelligence = rolled[3];
  rolled_draft.abilities.wisdom = rolled[4];
  rolled_draft.abilities.charisma = rolled[5];
  CHECK(validate_draft(rolled_draft, pack).ok);

  DiceEngine host_dice(7);
  CreationDraft auto_roll = fighter_draft();
  auto_roll.ability_method = AbilityMethod::Rolled;
  auto_roll.rolled_scores.clear();
  CreationResult rolled_built = build_character(auto_roll, pack, &host_dice);
  CHECK(!rolled_built.ok);  // assigned scores still standard array, not the new rolls
  auto_roll.rolled_scores = roll_ability_scores(host_dice);
  auto_roll.abilities.strength = auto_roll.rolled_scores[0];
  auto_roll.abilities.dexterity = auto_roll.rolled_scores[1];
  auto_roll.abilities.constitution = auto_roll.rolled_scores[2];
  auto_roll.abilities.intelligence = auto_roll.rolled_scores[3];
  auto_roll.abilities.wisdom = auto_roll.rolled_scores[4];
  auto_roll.abilities.charisma = auto_roll.rolled_scores[5];
  CHECK(build_character(auto_roll, pack, &host_dice).ok);

  CreationResult fighter = build_character(fighter_draft(), pack);
  CHECK(fighter.ok);
  CHECK_EQ(fighter.sheet.level, 1);
  CHECK_EQ(fighter.sheet.abilities.strength, 16);
  CHECK_EQ(fighter.sheet.max_hp, 10 + 2);
  CHECK(fighter.sheet.armor_class >= 16);
  CHECK(fighter.sheet.features.size() >= 2);
  CHECK_EQ(fighter.sheet.proficiency_bonus, 2);

  CreationResult wizard = build_character(wizard_draft(), pack);
  CHECK(wizard.ok);
  CHECK_EQ(wizard.sheet.abilities.intelligence, 16);
  CHECK_EQ(wizard.sheet.spellbook.size(), 6u);
  CHECK(wizard.sheet.cantrips.size() >= 4);
  CHECK_EQ(wizard.sheet.spell_slots[1], 2);

  CreationDraft cleric_ok = cleric_draft();
  fill_cleric_spells(cleric_ok, pack);
  CreationResult cleric = build_character(cleric_ok, pack);
  CHECK(cleric.ok);
  CHECK_EQ(cleric.sheet.subclass, "life");
  CHECK_EQ(cleric.sheet.abilities.constitution, 16);
  CHECK_EQ(cleric.sheet.max_hp, 8 + 3 + 1);
  CHECK(cleric.sheet.domain_spells.size() >= 2);
  CHECK_EQ(cleric.sheet.darkvision_feet, 60);

  CreationResult rogue = build_character(rogue_draft(), pack);
  CHECK(rogue.ok);
  CHECK_EQ(rogue.sheet.sneak_attack_dice, 1);
  CHECK_EQ(rogue.sheet.expertise.size(), 2u);
  CHECK_EQ(rogue.sheet.size, "Small");

  const std::string json = sheet_to_json(fighter.sheet);
  const CharacterSheet loaded = sheet_from_json(json);
  CHECK_EQ(loaded.name, fighter.sheet.name);
  CHECK_EQ(loaded.max_hp, fighter.sheet.max_hp);
  CHECK_EQ(loaded.abilities.strength, fighter.sheet.abilities.strength);
  const std::string path = "/tmp/hexcore_ryn.json";
  save_sheet_file(fighter.sheet, path);
  const CharacterSheet from_file = load_sheet_file(path);
  CHECK_EQ(from_file.class_id, "fighter");

  const Character converted = character_from_sheet(fighter.sheet, pack);
  CHECK_EQ(converted.level, 1);
  CHECK(!converted.attacks.empty());

  auto level_class = [&](CreationResult built, const std::string& class_id) {
    CHECK(built.ok);
    CharacterSheet sheet = built.sheet;
    DiceEngine level_dice(99);
    for (int next = 2; next <= 5; ++next) {
      sheet = award_xp(sheet, xp_for_level(next) - sheet.xp).sheet;
      LevelUpChoice choice = basic_level(class_id, next);
      CreationResult early = validate_level_up(built.sheet, choice, pack);
      if (next == 2) {
        CHECK(!early.ok);
      }
      CreationResult leveled = apply_level_up(sheet, choice, pack, level_dice);
      CHECK(leveled.ok);
      sheet = leveled.sheet;
      CHECK_EQ(sheet.level, next);
      CHECK_EQ(sheet.proficiency_bonus, proficiency_bonus(next));
      CHECK(sheet.max_hp > built.sheet.max_hp);
      if (next == 4) {
        CHECK(sheet.abilities.constitution >= built.sheet.abilities.constitution + 2);
      }
      if (class_id == "wizard") {
        CHECK_EQ(static_cast<int>(sheet.spellbook.size()), 6 + 2 * (next - 1));
        CHECK(sheet.spell_slots[1] >= 2);
      }
      if (class_id == "cleric" && next >= 2) {
        CHECK(sheet.features.end() !=
              std::find(sheet.features.begin(), sheet.features.end(), "channel_divinity"));
      }
      if (class_id == "fighter" && next >= 3) {
        CHECK_EQ(sheet.subclass, "champion");
      }
      if (class_id == "rogue" && next >= 5) {
        CHECK_EQ(sheet.sneak_attack_dice, 3);
      }
    }
    CHECK_EQ(sheet.level, 5);
    CHECK_EQ(sheet.proficiency_bonus, 3);
    const CharacterSheet round_trip = sheet_from_json(sheet_to_json(sheet));
    CHECK_EQ(round_trip.level, 5);
  };

  level_class(fighter, "fighter");
  level_class(wizard, "wizard");
  level_class(cleric, "cleric");
  level_class(rogue, "rogue");

  CreationResult rolled_hp_base = build_character(fighter_draft(), pack);
  CharacterSheet rolled_sheet = award_xp(rolled_hp_base.sheet, 300).sheet;
  LevelUpChoice rolled_choice;
  rolled_choice.roll_hp = true;
  DiceEngine hp_dice(3);
  CreationResult rolled_level = apply_level_up(rolled_sheet, rolled_choice, pack, hp_dice);
  CHECK(rolled_level.ok);
  CHECK_EQ(hp_dice.log().size(), 1u);

  LevelUpChoice feat_choice;
  feat_choice.take_feat = true;
  feat_choice.feat = "grappler";
  CharacterSheet asi_sheet = fighter.sheet;
  asi_sheet = award_xp(asi_sheet, 2700).sheet;
  asi_sheet.level = 3;
  asi_sheet.subclass = "champion";
  CreationCatalog feats_off = pack;
  feats_off.rules.feats = false;
  CHECK(!validate_level_up(asi_sheet, feat_choice, feats_off).ok);
  CreationCatalog feats_on = pack;
  feats_on.rules.feats = true;
  CHECK(validate_level_up(asi_sheet, feat_choice, feats_on).ok);
  LevelUpChoice missing_asi;
  CHECK(!validate_level_up(asi_sheet, missing_asi, pack).ok);
  LevelUpChoice asi_pick;
  asi_pick.asi_one = Ability::Strength;
  asi_pick.asi_one_amount = 2;
  CHECK(validate_level_up(asi_sheet, asi_pick, pack).ok);
  CharacterSheet wizard_ready = wizard.sheet;
  wizard_ready = award_xp(wizard_ready, 300).sheet;
  LevelUpChoice no_subclass;
  no_subclass.new_spells = {"srd51.charm_person", "srd51.thunderwave"};
  CHECK(!validate_level_up(wizard_ready, no_subclass, pack).ok);
  LevelUpChoice wizard_pick;
  wizard_pick.subclass = "evocation";
  wizard_pick.new_spells = {"srd51.charm_person", "srd51.thunderwave"};
  CHECK(validate_level_up(wizard_ready, wizard_pick, pack).ok);
  CharacterSheet wizard_three = wizard_ready;
  DiceEngine wizard_dice(17);
  wizard_three = apply_level_up(wizard_three, wizard_pick, pack, wizard_dice).sheet;
  CHECK_EQ(wizard_three.level, 2);
  wizard_three = award_xp(wizard_three, xp_for_level(3) - wizard_three.xp).sheet;
  LevelUpChoice wizard_to_three;
  wizard_to_three.new_spells = {"srd51.scorching_ray", "srd51.misty_step"};
  CHECK(validate_level_up(wizard_three, wizard_to_three, pack).ok);
  LevelUpChoice wizard_asi_early = wizard_to_three;
  wizard_asi_early.asi_one = Ability::Intelligence;
  wizard_asi_early.asi_one_amount = 2;
  CreationResult early_asi = validate_level_up(wizard_three, wizard_asi_early, pack);
  CHECK(!early_asi.ok);
  CHECK(early_asi.errors.end() !=
        std::find(early_asi.errors.begin(), early_asi.errors.end(),
                  "no ability score improvement at this level"));
  const ClassDef* wizard_class = nullptr;
  for (const auto& entry : pack.classes) {
    if (entry.second.id == "wizard" || entry.first == "wizard") {
      wizard_class = &entry.second;
    }
  }
  CHECK(wizard_class != nullptr);
  CHECK(std::find(wizard_class->asi_levels.begin(), wizard_class->asi_levels.end(), 3) ==
        wizard_class->asi_levels.end());
  CHECK(std::find(wizard_class->asi_levels.begin(), wizard_class->asi_levels.end(), 4) !=
        wizard_class->asi_levels.end());

  HostSession session;
  session.start_exploration(data_root(), 11, 2);
  JoinResult client = session.join("Bea");
  CHECK(session.claim("player-1", "fighter").ok);
  CHECK(session.claim("player-2", "wizard").ok);
  CHECK(!session.submit_character("player-2", "fighter", draft_to_json(fighter_draft())).ok);
  CreationDraft invalid = fighter_draft();
  invalid.fighting_style.clear();
  CHECK(!session.submit_character("player-1", "fighter", draft_to_json(invalid)).ok);
  CHECK(session.submit_character("player-1", "fighter", draft_to_json(fighter_draft())).ok);
  CHECK_EQ(session.encounter().find_actor("fighter")->name, "Ryn");
  CHECK(session.submit_character("player-2", "wizard", draft_to_json(wizard_draft())).ok);
  CHECK_EQ(session.encounter().find_actor("wizard")->name, "Iri");
  CHECK(client.ok);

  HostSession sheet_session;
  sheet_session.start_exploration(data_root(), 13, 2);
  CHECK(sheet_session.claim("player-1", "fighter").ok);
  CreationResult built = build_character(fighter_draft(), catalog(), nullptr);
  CHECK(built.ok);
  CHECK(json_looks_like_sheet(sheet_to_json(built.sheet)));
  CHECK(validate_sheet(built.sheet, catalog()).ok);
  CHECK(sheet_session.submit_character("player-1", "fighter", sheet_to_json(built.sheet)).ok);
  CHECK_EQ(sheet_session.encounter().find_actor("fighter")->name, "Ryn");
  CHECK(!sheet_session.encounter().find_actor("fighter")->model.empty());
  CharacterSheet broken = built.sheet;
  broken.race = "not-a-race";
  CHECK(!sheet_session.submit_character("player-1", "fighter", sheet_to_json(broken)).ok);

  CharacterSheet high = built.sheet;
  DiceEngine high_dice(21);
  for (int next = 2; next <= 6; ++next) {
    high = award_xp(high, xp_for_level(next) - high.xp).sheet;
    LevelUpChoice choice;
    if (next == 3) {
      choice.subclass = "champion";
    }
    if (next == 4 || next == 6) {
      choice.asi_one = Ability::Constitution;
      choice.asi_one_amount = 2;
    }
    CreationResult leveled = apply_level_up(high, choice, pack, high_dice);
    CHECK(leveled.ok);
    high = leveled.sheet;
  }
  CHECK_EQ(high.level, 6);
  CHECK(std::find(high.features.begin(), high.features.end(), "ability_score_improvement") !=
        high.features.end());

  CreationCatalog multi = pack;
  multi.rules.multiclassing = true;
  CharacterSheet fighter_ready = award_xp(built.sheet, xp_for_level(2) - built.sheet.xp).sheet;
  LevelUpChoice dip;
  dip.class_id = "rogue";
  CHECK(!validate_level_up(fighter_ready, dip, pack).ok);
  CHECK(validate_level_up(fighter_ready, dip, multi).ok);
  CreationResult dipped = apply_level_up(fighter_ready, dip, multi, high_dice);
  CHECK(dipped.ok);
  CHECK_EQ(dipped.sheet.level, 2);
  CHECK_EQ(dipped.sheet.classes.size(), 2u);
  CHECK(std::find(dipped.sheet.armor_proficiencies.begin(), dipped.sheet.armor_proficiencies.end(),
                  "light") != dipped.sheet.armor_proficiencies.end());
}
