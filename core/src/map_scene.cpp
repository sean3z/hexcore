// SPDX-License-Identifier: Apache-2.0
#include "hexcore/pack.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace hexcore {
namespace {

namespace fs = std::filesystem;

std::string lower_copy(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

std::string trim(std::string text) {
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
    text.erase(text.begin());
  }
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
    text.pop_back();
  }
  return text;
}

bool starts_with(const std::string& text, const std::string& prefix) {
  return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

bool ends_with_ci(const std::string& text, const std::string& suffix) {
  if (text.size() < suffix.size()) {
    return false;
  }
  return lower_copy(text.substr(text.size() - suffix.size())) == lower_copy(suffix);
}

std::string read_bytes(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return {};
  }
  std::ostringstream out;
  out << in.rdbuf();
  return out.str();
}

bool looks_binary(const std::string& bytes) {
  if (bytes.size() >= 4 && bytes.compare(0, 4, "RSRC") == 0) {
    return true;
  }
  if (bytes.size() >= 4 && bytes.compare(0, 4, "RSCC") == 0) {
    return true;
  }
  const std::size_t limit = std::min<std::size_t>(bytes.size(), 256);
  for (std::size_t i = 0; i < limit; ++i) {
    const unsigned char ch = static_cast<unsigned char>(bytes[i]);
    if (ch == 0) {
      return true;
    }
  }
  return false;
}

std::string attr_value(const std::string& header, const std::string& key) {
  const std::string needle = key + "=\"";
  const auto pos = header.find(needle);
  if (pos == std::string::npos) {
    return {};
  }
  const auto start = pos + needle.size();
  const auto end = header.find('"', start);
  if (end == std::string::npos) {
    return {};
  }
  return header.substr(start, end - start);
}

bool rejected_type(const std::string& type) {
  const std::string key = lower_copy(type);
  return key.find("script") != std::string::npos || key.find("gdextension") != std::string::npos ||
         key == "gdscript" || key == "csharpscript" || key == "visualscript";
}

bool allowed_resource_type(const std::string& type) {
  static const std::unordered_set<std::string> kAllowed = {
      "PackedScene",
      "ArrayMesh",
      "Mesh",
      "BoxMesh",
      "SphereMesh",
      "CylinderMesh",
      "CapsuleMesh",
      "PlaneMesh",
      "PrismMesh",
      "TorusMesh",
      "QuadMesh",
      "RibbonTrailMesh",
      "TubeTrailMesh",
      "ImmediateMesh",
      "PlaceholderMesh",
      "StandardMaterial3D",
      "ORMMaterial3D",
      "ShaderMaterial",
      "Shader",
      "VisualShader",
      "CanvasItemMaterial",
      "ParticleProcessMaterial",
      "Texture2D",
      "CompressedTexture2D",
      "ImageTexture",
      "Image",
      "ViewportTexture",
      "AtlasTexture",
      "NoiseTexture2D",
      "PlaceholderTexture2D",
      "PortableCompressedTexture2D",
      "Cubemap",
      "CubemapArray",
      "Texture3D",
      "Texture2DArray",
      "GradientTexture1D",
      "GradientTexture2D",
      "CurveTexture",
      "BoxShape3D",
      "SphereShape3D",
      "CapsuleShape3D",
      "CylinderShape3D",
      "ConvexPolygonShape3D",
      "ConcavePolygonShape3D",
      "SeparationRayShape3D",
      "WorldBoundaryShape3D",
      "HeightMapShape3D",
      "NavigationMesh",
      "NavigationPolygon",
      "Environment",
      "Sky",
      "ProceduralSkyMaterial",
      "PanoramaSkyMaterial",
      "PhysicalSkyMaterial",
      "FogMaterial",
      "CameraAttributesPractical",
      "CameraAttributesPhysical",
      "World3D",
      "AudioStream",
      "AudioStreamOggVorbis",
      "AudioStreamWAV",
      "AudioStreamMP3",
      "Occluder3D",
      "ArrayOccluder3D",
      "BoxOccluder3D",
      "SphereOccluder3D",
      "PolygonOccluder3D",
      "QuadOccluder3D",
      "Skin",
      "Font",
      "FontFile",
      "LabelSettings",
      "StyleBoxFlat",
      "StyleBoxTexture",
      "Theme",
      "FontFile",
      "FontVariation",
      "StyleBoxFlat",
      "StyleBoxTexture",
      "StyleBoxLine",
      "StyleBoxEmpty",
      "Gradient",
      "Curve",
      "Curve2D",
      "Curve3D",
      "Animation",
      "AnimationLibrary",
      "SpriteFrames",
      "TileSet",
      "TileMapPattern",
      "MeshLibrary",
      "PhysicsMaterial",
      "VoxelGIData",
      "LightmapGIData",
      "ReflectionProbe",
      "FogVolume",
      "Compositor",
      "CompositorEffect",
  };
  return kAllowed.count(type) != 0;
}

bool allowed_node_type(const std::string& type) {
  if (type.empty()) {
    return true;
  }
  if (rejected_type(type)) {
    return false;
  }
  static const std::unordered_set<std::string> kAllowed = {
      "Node",
      "Node3D",
      "Node2D",
      "MeshInstance3D",
      "MultiMeshInstance3D",
      "CSGBox3D",
      "CSGSphere3D",
      "CSGCylinder3D",
      "CSGMesh3D",
      "CSGCombiner3D",
      "StaticBody3D",
      "AnimatableBody3D",
      "CharacterBody3D",
      "RigidBody3D",
      "CollisionShape3D",
      "CollisionPolygon3D",
      "Area3D",
      "RayCast3D",
      "ShapeCast3D",
      "NavigationRegion3D",
      "NavigationLink3D",
      "NavigationObstacle3D",
      "OmniLight3D",
      "SpotLight3D",
      "DirectionalLight3D",
      "Light3D",
      "WorldEnvironment",
      "Camera3D",
      "Marker3D",
      "Path3D",
      "PathFollow3D",
      "VisibleOnScreenNotifier3D",
      "OccluderInstance3D",
      "ReflectionProbe",
      "VoxelGI",
      "LightmapGI",
      "FogVolume",
      "GPUParticles3D",
      "CPUParticles3D",
      "Decal",
      "Label3D",
      "Sprite3D",
      "AnimatedSprite3D",
      "AudioStreamPlayer3D",
      "AudioStreamPlayer",
      "AnimationPlayer",
      "AnimationTree",
      "Skeleton3D",
      "BoneAttachment3D",
      "RemoteTransform3D",
      "SpringArm3D",
      "GridMap",
      "ImporterMeshInstance3D",
      "CanvasLayer",
      "Control",
      "ColorRect",
      "TextureRect",
      "NinePatchRect",
      "Label",
      "Button",
      "Panel",
      "PanelContainer",
      "MarginContainer",
      "VBoxContainer",
      "HBoxContainer",
      "CenterContainer",
      "SubViewport",
      "SubViewportContainer",
      "Timer",
  };
  return kAllowed.count(type) != 0;
}

bool data_extension(const std::string& path) {
  static const char* kExt[] = {".glb",  ".gltf", ".bin",  ".png", ".jpg",  ".jpeg", ".webp",
                               ".tga",  ".bmp",  ".svg",  ".ogg", ".wav",  ".mp3",  ".ttf",
                               ".otf",  ".woff", ".res",  ".mesh", ".material"};
  const std::string lower = lower_copy(path);
  for (const char* ext : kExt) {
    if (ends_with_ci(lower, ext)) {
      return true;
    }
  }
  return false;
}

bool nested_text_resource(const std::string& path) {
  return ends_with_ci(path, ".tscn") || ends_with_ci(path, ".tres");
}

bool path_inside(const fs::path& root, const fs::path& candidate) {
  std::error_code ec;
  const fs::path canon_root = fs::weakly_canonical(root, ec);
  const fs::path canon_file = fs::weakly_canonical(candidate, ec);
  const std::string root_text = canon_root.generic_string();
  const std::string file_text = canon_file.generic_string();
  if (file_text == root_text) {
    return true;
  }
  const std::string prefix = root_text.back() == '/' ? root_text : root_text + "/";
  return starts_with(file_text, prefix);
}

struct SceneRoots {
  fs::path pack_root;
  fs::path shipped_root;
};

std::string resolve_ext_path(const std::string& raw, const fs::path& scene_file, const SceneRoots& roots,
                             fs::path& resolved) {
  if (raw.empty()) {
    return "ext_resource is missing a path";
  }
  if (starts_with(raw, "uid://")) {
    return "uid-only resource paths are not allowed";
  }
  if (starts_with(raw, "user://")) {
    return "user:// resource paths are not allowed";
  }
  if (starts_with(raw, "res://")) {
    const std::string rest = raw.substr(6);
    if (rest.find("..") != std::string::npos) {
      return "resource path escapes the shipped assets";
    }
    if (!starts_with(raw, "res://assets/") && !starts_with(raw, "res://maps/") &&
        !starts_with(raw, "res://models/") && !starts_with(raw, "res://ui/")) {
      return "resource path is outside shipped res:// assets: " + raw;
    }
    if (!roots.shipped_root.empty()) {
      resolved = roots.shipped_root / rest;
    } else {
      resolved = rest;
    }
    return {};
  }
  fs::path candidate = raw;
  if (!candidate.is_absolute()) {
    candidate = scene_file.parent_path() / candidate;
  }
  if (!roots.pack_root.empty() && !path_inside(roots.pack_root, candidate)) {
    return "resource path is outside the pack: " + raw;
  }
  resolved = candidate;
  return {};
}

std::string validate_scene_file(const fs::path& path, const SceneRoots& roots,
                                std::unordered_set<std::string>& visiting, bool require_tscn);

std::string validate_nested(const fs::path& nested, const SceneRoots& roots,
                            std::unordered_set<std::string>& visiting) {
  if (!fs::exists(nested)) {
    return {};
  }
  if (nested_text_resource(nested.string())) {
    return validate_scene_file(nested, roots, visiting, ends_with_ci(nested.string(), ".tscn"));
  }
  if (ends_with_ci(nested.string(), ".scn") || ends_with_ci(nested.string(), ".gd") ||
      ends_with_ci(nested.string(), ".gdc") || ends_with_ci(nested.string(), ".cs")) {
    return "nested resource is not an allowed data file: " + nested.string();
  }
  return {};
}

std::string validate_scene_file(const fs::path& path, const SceneRoots& roots,
                                std::unordered_set<std::string>& visiting, bool require_tscn) {
  std::error_code ec;
  const std::string key = fs::weakly_canonical(path, ec).generic_string();
  if (!visiting.insert(key).second) {
    return {};
  }
  if (!fs::exists(path)) {
    return "map scene is missing: " + path.string();
  }
  if (require_tscn && !ends_with_ci(path.string(), ".tscn")) {
    return "pack map scenes must be text .tscn files";
  }
  if (ends_with_ci(path.string(), ".scn") || ends_with_ci(path.string(), ".gd") ||
      ends_with_ci(path.string(), ".gdc") || ends_with_ci(path.string(), ".cs")) {
    return "pack map scenes must be text .tscn files";
  }
  const std::string bytes = read_bytes(path);
  if (bytes.empty() && fs::file_size(path) > 0) {
    return "could not read map scene: " + path.string();
  }
  if (looks_binary(bytes)) {
    return "binary scenes are not allowed";
  }
  const std::string trimmed = trim(bytes);
  if (require_tscn && !starts_with(trimmed, "[gd_scene")) {
    return "pack map scenes must be text .tscn files";
  }
  if (!require_tscn && !starts_with(trimmed, "[gd_scene") && !starts_with(trimmed, "[gd_resource")) {
    return "resource is not a text Godot scene or resource";
  }

  std::istringstream lines(bytes);
  std::string line;
  int line_no = 0;
  while (std::getline(lines, line)) {
    ++line_no;
    const std::string stripped = trim(line);
    if (starts_with(stripped, "[ext_resource")) {
      const std::string type = attr_value(stripped, "type");
      const std::string res_path = attr_value(stripped, "path");
      if (type.empty()) {
        return "ext_resource is missing a type at line " + std::to_string(line_no);
      }
      if (rejected_type(type) || !allowed_resource_type(type)) {
        return "ext_resource type is not allowed: " + type;
      }
      fs::path resolved;
      const std::string path_error = resolve_ext_path(res_path, path, roots, resolved);
      if (!path_error.empty()) {
        return path_error;
      }
      if (ends_with_ci(res_path, ".gd") || ends_with_ci(res_path, ".gdc") ||
          ends_with_ci(res_path, ".cs") || ends_with_ci(res_path, ".scn")) {
        return "ext_resource path is not allowed: " + res_path;
      }
      if (type == "PackedScene" && !ends_with_ci(res_path, ".glb") && !ends_with_ci(res_path, ".gltf") &&
          !ends_with_ci(res_path, ".tscn")) {
        return "PackedScene must be a .glb, .gltf, or .tscn file";
      }
      if (!data_extension(res_path) && !nested_text_resource(res_path)) {
        return "ext_resource path is not an allowed data file: " + res_path;
      }
      const std::string nested = validate_nested(resolved, roots, visiting);
      if (!nested.empty()) {
        return nested;
      }
    } else if (starts_with(stripped, "[sub_resource")) {
      const std::string type = attr_value(stripped, "type");
      if (type.empty()) {
        return "sub_resource is missing a type at line " + std::to_string(line_no);
      }
      if (rejected_type(type) || !allowed_resource_type(type)) {
        return "sub_resource type is not allowed: " + type;
      }
    } else if (starts_with(stripped, "[node")) {
      const std::string type = attr_value(stripped, "type");
      if (!allowed_node_type(type)) {
        return "node type is not allowed: " + type;
      }
    } else if (starts_with(stripped, "script ") || starts_with(stripped, "script=") ||
               stripped.find("script =") != std::string::npos) {
      return "map scenes cannot attach scripts";
    }
  }
  return {};
}

}  // namespace

std::string validate_map_scene(const std::string& scene_path, const std::string& pack_root,
                               const std::string& shipped_root) {
  SceneRoots roots;
  roots.pack_root = pack_root;
  roots.shipped_root = shipped_root;
  std::unordered_set<std::string> visiting;
  return validate_scene_file(scene_path, roots, visiting, true);
}

std::string validate_pack_theme(const std::string& theme_path, const std::string& pack_root,
                                const std::string& shipped_root) {
  SceneRoots roots;
  roots.pack_root = pack_root;
  roots.shipped_root = shipped_root;
  std::unordered_set<std::string> visiting;
  if (!ends_with_ci(theme_path, ".tres")) {
    return "pack themes must be text .tres files";
  }
  return validate_scene_file(theme_path, roots, visiting, false);
}

}  // namespace hexcore
