// SPDX-License-Identifier: Apache-2.0
#include "hexcore_area_nodes.h"

#include "hexcore/areas.hpp"
#include "hexcore/combat.hpp"
#include "hexcore/runtime.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace {

std::string utf8(const String& text) { return std::string(text.utf8().get_data()); }

hexcore::AreaRecord record_for(const String& id, const char* kind) {
  hexcore::AreaRecord record;
  record.id = utf8(id);
  record.kind = kind;
  return record;
}

}  // namespace

void HexcoreArea::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_area_id", "id"), &HexcoreArea::set_area_id);
  ClassDB::bind_method(D_METHOD("get_area_id"), &HexcoreArea::get_area_id);
  ClassDB::bind_method(D_METHOD("set_bounds_min", "value"), &HexcoreArea::set_bounds_min);
  ClassDB::bind_method(D_METHOD("get_bounds_min"), &HexcoreArea::get_bounds_min);
  ClassDB::bind_method(D_METHOD("set_bounds_max", "value"), &HexcoreArea::set_bounds_max);
  ClassDB::bind_method(D_METHOD("get_bounds_max"), &HexcoreArea::get_bounds_max);
  ClassDB::bind_method(D_METHOD("register_area"), &HexcoreArea::register_area);
  ClassDB::bind_method(D_METHOD("register_with_areas"), &HexcoreArea::register_with_areas);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "area_id"), "set_area_id", "get_area_id");
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "bounds_min"), "set_bounds_min", "get_bounds_min");
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "bounds_max"), "set_bounds_max", "get_bounds_max");
}

void HexcoreArea::_notification(int what) {
  if (what == NOTIFICATION_READY) {
    register_area();
  } else if (what == NOTIFICATION_EXIT_TREE && !area_id_.is_empty()) {
    hexcore::live_areas().unregister_node(utf8(area_id_));
  }
}

void HexcoreArea::set_area_id(const String& id) { area_id_ = id; }
String HexcoreArea::get_area_id() const { return area_id_; }
void HexcoreArea::set_bounds_min(const Vector3& value) { bounds_min_ = value; }
Vector3 HexcoreArea::get_bounds_min() const { return bounds_min_; }
void HexcoreArea::set_bounds_max(const Vector3& value) { bounds_max_ = value; }
Vector3 HexcoreArea::get_bounds_max() const { return bounds_max_; }

void HexcoreArea::register_with_areas() { register_area(); }

void HexcoreArea::register_area() {
  if (area_id_.is_empty()) {
    area_id_ = get_name();
  }
  hexcore::AreaRecord record = record_for(area_id_, "area");
  record.min_x = bounds_min_.x;
  record.min_z = bounds_min_.z;
  record.max_x = bounds_max_.x;
  record.max_z = bounds_max_.z;
  hexcore::live_areas().register_node(record);
}

void HexcoreSpawnPoint::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_spawn_id", "id"), &HexcoreSpawnPoint::set_spawn_id);
  ClassDB::bind_method(D_METHOD("get_spawn_id"), &HexcoreSpawnPoint::get_spawn_id);
  ClassDB::bind_method(D_METHOD("set_party_spawn", "value"), &HexcoreSpawnPoint::set_party_spawn);
  ClassDB::bind_method(D_METHOD("get_party_spawn"), &HexcoreSpawnPoint::get_party_spawn);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "spawn_id"), "set_spawn_id", "get_spawn_id");
  ADD_PROPERTY(PropertyInfo(Variant::BOOL, "party_spawn"), "set_party_spawn", "get_party_spawn");
}

void HexcoreSpawnPoint::_notification(int what) {
  if (what == NOTIFICATION_READY) {
    if (spawn_id_.is_empty()) {
      spawn_id_ = get_name();
    }
    hexcore::live_areas().register_node(record_for(spawn_id_, "spawn"));
  }
}

void HexcoreSpawnPoint::set_spawn_id(const String& id) { spawn_id_ = id; }
String HexcoreSpawnPoint::get_spawn_id() const { return spawn_id_; }
void HexcoreSpawnPoint::set_party_spawn(bool value) { party_spawn_ = value; }
bool HexcoreSpawnPoint::get_party_spawn() const { return party_spawn_; }

void HexcoreActorSpawn::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_actor_id", "id"), &HexcoreActorSpawn::set_actor_id);
  ClassDB::bind_method(D_METHOD("get_actor_id"), &HexcoreActorSpawn::get_actor_id);
  ClassDB::bind_method(D_METHOD("set_creature_id", "id"), &HexcoreActorSpawn::set_creature_id);
  ClassDB::bind_method(D_METHOD("get_creature_id"), &HexcoreActorSpawn::get_creature_id);
  ClassDB::bind_method(D_METHOD("set_side", "side"), &HexcoreActorSpawn::set_side);
  ClassDB::bind_method(D_METHOD("get_side"), &HexcoreActorSpawn::get_side);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "actor_id"), "set_actor_id", "get_actor_id");
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "creature_id"), "set_creature_id", "get_creature_id");
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "side"), "set_side", "get_side");
}

void HexcoreActorSpawn::_notification(int what) {
  if (what == NOTIFICATION_READY) {
    if (actor_id_.is_empty()) {
      actor_id_ = get_name();
    }
    hexcore::AreaRecord record = record_for(actor_id_, "actor_spawn");
    record.target = utf8(creature_id_);
    hexcore::live_areas().register_node(record);
  }
}

void HexcoreActorSpawn::set_actor_id(const String& id) { actor_id_ = id; }
String HexcoreActorSpawn::get_actor_id() const { return actor_id_; }
void HexcoreActorSpawn::set_creature_id(const String& id) { creature_id_ = id; }
String HexcoreActorSpawn::get_creature_id() const { return creature_id_; }
void HexcoreActorSpawn::set_side(const String& side) { side_ = side; }
String HexcoreActorSpawn::get_side() const { return side_; }

void HexcoreEncounterTrigger::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_trigger_id", "id"), &HexcoreEncounterTrigger::set_trigger_id);
  ClassDB::bind_method(D_METHOD("get_trigger_id"), &HexcoreEncounterTrigger::get_trigger_id);
  ClassDB::bind_method(D_METHOD("set_radius_feet", "value"), &HexcoreEncounterTrigger::set_radius_feet);
  ClassDB::bind_method(D_METHOD("get_radius_feet"), &HexcoreEncounterTrigger::get_radius_feet);
  ClassDB::bind_method(D_METHOD("fire"), &HexcoreEncounterTrigger::fire);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "trigger_id"), "set_trigger_id", "get_trigger_id");
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radius_feet"), "set_radius_feet", "get_radius_feet");
}

void HexcoreEncounterTrigger::_notification(int what) {
  if (what == NOTIFICATION_READY) {
    if (trigger_id_.is_empty()) {
      trigger_id_ = get_name();
    }
    hexcore::live_areas().register_node(record_for(trigger_id_, "trigger"));
  }
}

void HexcoreEncounterTrigger::set_trigger_id(const String& id) { trigger_id_ = id; }
String HexcoreEncounterTrigger::get_trigger_id() const { return trigger_id_; }
void HexcoreEncounterTrigger::set_radius_feet(double value) { radius_feet_ = value; }
double HexcoreEncounterTrigger::get_radius_feet() const { return radius_feet_; }

void HexcoreEncounterTrigger::fire() {
  if (trigger_id_.is_empty()) {
    trigger_id_ = get_name();
  }
  hexcore::live_areas().fire_trigger(utf8(trigger_id_), "in_place");
  if (hexcore::Encounter* encounter = hexcore::live_runtime().encounter()) {
    encounter->start_in_place_combat(utf8(trigger_id_), static_cast<int>(radius_feet_));
    return;
  }
  Object* hexcore = Engine::get_singleton()->get_singleton("Hexcore");
  if (hexcore == nullptr) {
    return;
  }
  Object* combat = hexcore->get("combat");
  if (combat != nullptr) {
    combat->call("start_in_place_combat", trigger_id_, static_cast<int>(radius_feet_));
  }
}

void HexcoreDoor::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_door_id", "id"), &HexcoreDoor::set_door_id);
  ClassDB::bind_method(D_METHOD("get_door_id"), &HexcoreDoor::get_door_id);
  ClassDB::bind_method(D_METHOD("set_open", "value"), &HexcoreDoor::set_open);
  ClassDB::bind_method(D_METHOD("is_open"), &HexcoreDoor::is_open);
  ClassDB::bind_method(D_METHOD("open_door"), &HexcoreDoor::open_door);
  ClassDB::bind_method(D_METHOD("close_door"), &HexcoreDoor::close_door);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "door_id"), "set_door_id", "get_door_id");
  ADD_PROPERTY(PropertyInfo(Variant::BOOL, "open"), "set_open", "is_open");
}

void HexcoreDoor::_notification(int what) {
  if (what == NOTIFICATION_READY) {
    if (door_id_.is_empty()) {
      door_id_ = get_name();
    }
    hexcore::AreaRecord record = record_for(door_id_, "door");
    record.open = open_;
    hexcore::live_areas().register_node(record);
  }
}

void HexcoreDoor::set_door_id(const String& id) { door_id_ = id; }
String HexcoreDoor::get_door_id() const { return door_id_; }
void HexcoreDoor::set_open(bool value) { open_ = value; }
bool HexcoreDoor::is_open() const { return open_; }

void HexcoreDoor::open_door() {
  open_ = true;
  hexcore::live_areas().set_door_open(utf8(door_id_.is_empty() ? String(get_name()) : door_id_), true);
}

void HexcoreDoor::close_door() {
  open_ = false;
  hexcore::live_areas().set_door_open(utf8(door_id_.is_empty() ? String(get_name()) : door_id_), false);
}

void HexcoreAreaLink::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_link_id", "id"), &HexcoreAreaLink::set_link_id);
  ClassDB::bind_method(D_METHOD("get_link_id"), &HexcoreAreaLink::get_link_id);
  ClassDB::bind_method(D_METHOD("set_target_area", "id"), &HexcoreAreaLink::set_target_area);
  ClassDB::bind_method(D_METHOD("get_target_area"), &HexcoreAreaLink::get_target_area);
  ClassDB::bind_method(D_METHOD("set_target_spawn", "id"), &HexcoreAreaLink::set_target_spawn);
  ClassDB::bind_method(D_METHOD("get_target_spawn"), &HexcoreAreaLink::get_target_spawn);
  ClassDB::bind_method(D_METHOD("request_transition"), &HexcoreAreaLink::request_transition);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "link_id"), "set_link_id", "get_link_id");
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "target_area"), "set_target_area", "get_target_area");
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "target_spawn"), "set_target_spawn", "get_target_spawn");
}

void HexcoreAreaLink::_notification(int what) {
  if (what == NOTIFICATION_READY) {
    if (link_id_.is_empty()) {
      link_id_ = get_name();
    }
    hexcore::AreaRecord record = record_for(link_id_, "link");
    record.target = utf8(target_area_);
    hexcore::live_areas().register_node(record);
  }
}

void HexcoreAreaLink::set_link_id(const String& id) { link_id_ = id; }
String HexcoreAreaLink::get_link_id() const { return link_id_; }
void HexcoreAreaLink::set_target_area(const String& id) { target_area_ = id; }
String HexcoreAreaLink::get_target_area() const { return target_area_; }
void HexcoreAreaLink::set_target_spawn(const String& id) { target_spawn_ = id; }
String HexcoreAreaLink::get_target_spawn() const { return target_spawn_; }

void HexcoreAreaLink::request_transition() {
  hexcore::live_areas().request_transition(utf8(link_id_.is_empty() ? String(get_name()) : link_id_),
                                           utf8(target_area_));
}

void HexcoreCombatGrid::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_bounds_min", "value"), &HexcoreCombatGrid::set_bounds_min);
  ClassDB::bind_method(D_METHOD("get_bounds_min"), &HexcoreCombatGrid::get_bounds_min);
  ClassDB::bind_method(D_METHOD("set_bounds_max", "value"), &HexcoreCombatGrid::set_bounds_max);
  ClassDB::bind_method(D_METHOD("get_bounds_max"), &HexcoreCombatGrid::get_bounds_max);
  ClassDB::bind_method(D_METHOD("derive_grid"), &HexcoreCombatGrid::derive_grid);
  ClassDB::bind_method(D_METHOD("derive_grid_from_navmesh", "samples"),
                       &HexcoreCombatGrid::derive_grid_from_navmesh);
  ClassDB::bind_method(D_METHOD("derive_from_bounds"), &HexcoreCombatGrid::derive_from_bounds);
  ClassDB::bind_method(D_METHOD("derive_from_navmesh", "samples"), &HexcoreCombatGrid::derive_from_navmesh);
  ClassDB::bind_method(D_METHOD("get_width"), &HexcoreCombatGrid::get_width);
  ClassDB::bind_method(D_METHOD("get_height"), &HexcoreCombatGrid::get_height);
  ClassDB::bind_method(D_METHOD("snap_feet", "feet"), &HexcoreCombatGrid::snap_feet);
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "bounds_min"), "set_bounds_min", "get_bounds_min");
  ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "bounds_max"), "set_bounds_max", "get_bounds_max");
}

void HexcoreCombatGrid::set_bounds_min(const Vector3& value) { bounds_min_ = value; }
Vector3 HexcoreCombatGrid::get_bounds_min() const { return bounds_min_; }
void HexcoreCombatGrid::set_bounds_max(const Vector3& value) { bounds_max_ = value; }
Vector3 HexcoreCombatGrid::get_bounds_max() const { return bounds_max_; }

void HexcoreCombatGrid::derive_from_bounds() { derive_grid(); }

void HexcoreCombatGrid::derive_grid() {
  const hexcore::GridMap grid =
      hexcore::derive_combat_grid(bounds_min_.x, bounds_min_.z, bounds_max_.x, bounds_max_.z);
  width_ = grid.width;
  height_ = grid.height;
  if (hexcore::Encounter* encounter = hexcore::live_runtime().encounter()) {
    encounter->apply_combat_grid(grid);
  }
}

void HexcoreCombatGrid::derive_from_navmesh(const PackedVector3Array& samples) {
  derive_grid_from_navmesh(samples);
}

void HexcoreCombatGrid::derive_grid_from_navmesh(const PackedVector3Array& samples) {
  std::vector<std::pair<float, float>> walkable;
  for (int i = 0; i < samples.size(); ++i) {
    walkable.push_back({samples[i].x, samples[i].z});
  }
  const hexcore::GridMap grid = hexcore::derive_combat_grid(bounds_min_.x, bounds_min_.z, bounds_max_.x,
                                                            bounds_max_.z, walkable);
  width_ = grid.width;
  height_ = grid.height;
  if (hexcore::Encounter* encounter = hexcore::live_runtime().encounter()) {
    encounter->apply_combat_grid(grid);
  }
}

int HexcoreCombatGrid::get_width() const { return width_; }
int HexcoreCombatGrid::get_height() const { return height_; }

Vector3 HexcoreCombatGrid::snap_feet(const Vector3& feet) const {
  const hexcore::GridPos cell = hexcore::snap_feet_to_cell(feet.x, feet.z);
  return Vector3(static_cast<float>(cell.x * 5), feet.y, static_cast<float>(cell.y * 5));
}
