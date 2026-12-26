// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {

class HexcoreArea : public Node3D {
  GDCLASS(HexcoreArea, Node3D)

 protected:
  static void _bind_methods();
  void _notification(int what);

 public:
  void set_area_id(const String& id);
  String get_area_id() const;
  void set_bounds_min(const Vector3& value);
  Vector3 get_bounds_min() const;
  void set_bounds_max(const Vector3& value);
  Vector3 get_bounds_max() const;
  void register_area();
  void register_with_areas();

 private:
  String area_id_;
  Vector3 bounds_min_;
  Vector3 bounds_max_ = Vector3(20, 0, 20);
};

class HexcoreSpawnPoint : public Node3D {
  GDCLASS(HexcoreSpawnPoint, Node3D)

 protected:
  static void _bind_methods();
  void _notification(int what);

 public:
  void set_spawn_id(const String& id);
  String get_spawn_id() const;
  void set_party_spawn(bool value);
  bool get_party_spawn() const;

 private:
  String spawn_id_;
  bool party_spawn_ = true;
};

class HexcoreActorSpawn : public Node3D {
  GDCLASS(HexcoreActorSpawn, Node3D)

 protected:
  static void _bind_methods();
  void _notification(int what);

 public:
  void set_actor_id(const String& id);
  String get_actor_id() const;
  void set_creature_id(const String& id);
  String get_creature_id() const;
  void set_side(const String& side);
  String get_side() const;

 private:
  String actor_id_;
  String creature_id_;
  String side_ = "enemy";
};

class HexcoreEncounterTrigger : public Node3D {
  GDCLASS(HexcoreEncounterTrigger, Node3D)

 protected:
  static void _bind_methods();
  void _notification(int what);

 public:
  void set_trigger_id(const String& id);
  String get_trigger_id() const;
  void set_radius_feet(double value);
  double get_radius_feet() const;
  void fire();

 private:
  String trigger_id_;
  double radius_feet_ = 30.0;
};

class HexcoreDoor : public Node3D {
  GDCLASS(HexcoreDoor, Node3D)

 protected:
  static void _bind_methods();
  void _notification(int what);

 public:
  void set_door_id(const String& id);
  String get_door_id() const;
  void set_open(bool value);
  bool is_open() const;
  void open_door();
  void close_door();

 private:
  String door_id_;
  bool open_ = false;
};

class HexcoreAreaLink : public Node3D {
  GDCLASS(HexcoreAreaLink, Node3D)

 protected:
  static void _bind_methods();
  void _notification(int what);

 public:
  void set_link_id(const String& id);
  String get_link_id() const;
  void set_target_area(const String& id);
  String get_target_area() const;
  void set_target_spawn(const String& id);
  String get_target_spawn() const;
  void request_transition();

 private:
  String link_id_;
  String target_area_;
  String target_spawn_;
};

class HexcoreCombatGrid : public Node3D {
  GDCLASS(HexcoreCombatGrid, Node3D)

 protected:
  static void _bind_methods();

 public:
  void set_bounds_min(const Vector3& value);
  Vector3 get_bounds_min() const;
  void set_bounds_max(const Vector3& value);
  Vector3 get_bounds_max() const;
  void derive_grid();
  void derive_grid_from_navmesh(const PackedVector3Array& samples);
  void derive_from_bounds();
  void derive_from_navmesh(const PackedVector3Array& samples);
  int get_width() const;
  int get_height() const;
  Vector3 snap_feet(const Vector3& feet) const;

 private:
  Vector3 bounds_min_;
  Vector3 bounds_max_ = Vector3(20, 0, 20);
  int width_ = 0;
  int height_ = 0;
};

}  // namespace godot
