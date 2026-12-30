// SPDX-License-Identifier: Apache-2.0
#include "hexcore/procgen.hpp"

#include "hexcore/content.hpp"
#include "hexcore/error.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <set>
#include <sstream>
#include <utility>

namespace hexcore {
namespace {

// Self-contained SplitMix64 PRNG so a given seed produces bit-for-bit identical
// dungeons across all compilers and platforms.
struct SplitMix64 {
  std::uint64_t state = 0x9e3779b97f4a7c15ULL;

  explicit SplitMix64(std::uint64_t seed)
      : state(seed == 0 ? 0x9e3779b97f4a7c15ULL : seed) {}

  std::uint64_t next() {
    std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
  }

  int range(int lo, int hi) {
    if (hi <= lo) {
      return lo;
    }
    const std::uint64_t span = static_cast<std::uint64_t>(hi - lo) + 1ULL;
    return lo + static_cast<int>(next() % span);
  }

  bool chance(int numerator, int denominator) {
    if (denominator <= 0 || numerator <= 0) {
      return false;
    }
    if (numerator >= denominator) {
      return true;
    }
    return range(0, denominator - 1) < numerator;
  }
};

struct Rect {
  int x = 0;
  int y = 0;
  int w = 0;
  int h = 0;
};

struct EdgeCandidate {
  int a = 0;
  int b = 0;
  double dist = 0.0;
};

double room_distance(const DungeonRoom& a, const DungeonRoom& b) {
  const GridPos ca = a.center();
  const GridPos cb = b.center();
  const double dx = static_cast<double>(ca.x - cb.x);
  const double dy = static_cast<double>(ca.y - cb.y);
  return std::sqrt(dx * dx + dy * dy);
}

std::vector<int> bfs_distances(int start, const std::vector<std::vector<int>>& adj) {
  std::vector<int> dist(adj.size(), -1);
  if (start < 0 || static_cast<std::size_t>(start) >= adj.size()) {
    return dist;
  }
  std::queue<int> q;
  dist[static_cast<std::size_t>(start)] = 0;
  q.push(start);
  while (!q.empty()) {
    const int cur = q.front();
    q.pop();
    for (int nxt : adj[static_cast<std::size_t>(cur)]) {
      if (dist[static_cast<std::size_t>(nxt)] < 0) {
        dist[static_cast<std::size_t>(nxt)] = dist[static_cast<std::size_t>(cur)] + 1;
        q.push(nxt);
      }
    }
  }
  return dist;
}

std::string room_title_for(DungeonRoomRole role, int index) {
  static constexpr const char* kCombatNames[] = {
      "Guard Chamber",
      "Sunken Hall",
      "Ossuary Passage",
      "Crumbling Vault",
      "Watch Crypt",
      "Bone Gallery",
  };
  switch (role) {
    case DungeonRoomRole::Entry:
      return "Entry Chamber";
    case DungeonRoomRole::Treasure:
      return index % 2 == 0 ? "Reliquary Vault" : "Forgotten Cache";
    case DungeonRoomRole::Rest:
      return "Quiet Alcove";
    case DungeonRoomRole::Boss:
      return "Inner Sanctum";
    case DungeonRoomRole::Combat:
    default:
      return kCombatNames[static_cast<std::size_t>(index) % (sizeof(kCombatNames) / sizeof(kCombatNames[0]))];
  }
}

void carve_corridor_segment(GridMap& grid, GridPos from, GridPos to, int corridor_width,
                            std::vector<GridPos>& out_cells, std::set<GridPos>& seen) {
  const int min_x = std::min(from.x, to.x);
  const int max_x = std::max(from.x, to.x);
  const int min_y = std::min(from.y, to.y);
  const int max_y = std::max(from.y, to.y);
  const int half = corridor_width / 2;

  for (int y = min_y; y <= max_y; ++y) {
    for (int x = min_x; x <= max_x; ++x) {
      for (int dy = -half; dy < corridor_width - half; ++dy) {
        for (int dx = -half; dx < corridor_width - half; ++dx) {
          const GridPos p{x + dx, y + dy};
          if (p.x >= 1 && p.x < grid.width - 1 && p.y >= 1 && p.y < grid.height - 1) {
            grid.set_blocked(p, false);
            if (seen.insert(p).second) {
              out_cells.push_back(p);
            }
          }
        }
      }
    }
  }
}

}  // namespace

std::string dungeon_room_role_name(DungeonRoomRole role) {
  switch (role) {
    case DungeonRoomRole::Entry:
      return "entry";
    case DungeonRoomRole::Combat:
      return "combat";
    case DungeonRoomRole::Treasure:
      return "treasure";
    case DungeonRoomRole::Rest:
      return "rest";
    case DungeonRoomRole::Boss:
      return "boss";
  }
  return "combat";
}

std::uint64_t derive_procedural_seed(std::uint64_t world_seed, std::string_view room_id) {
  // FNV-1a 64-bit hash mixed with world_seed via SplitMix64.
  std::uint64_t h = 14695981039346656037ULL ^ world_seed;
  for (unsigned char c : room_id) {
    h ^= static_cast<std::uint64_t>(c);
    h *= 1099511628211ULL;
  }
  SplitMix64 mixer(h);
  const std::uint64_t out = mixer.next();
  return out == 0 ? 1ULL : out;
}

std::uint64_t resolve_procedural_seed(const ProceduralConfig& config,
                                      std::uint64_t world_seed,
                                      std::string_view room_id) {
  if (!config.seed.empty() && config.seed != "auto") {
    try {
      std::size_t consumed = 0;
      const unsigned long long parsed = std::stoull(config.seed, &consumed, 10);
      if (consumed == config.seed.size() && parsed != 0) {
        return static_cast<std::uint64_t>(parsed);
      }
    } catch (...) {
      // Fall through to hashing string seed deterministically.
    }
    return derive_procedural_seed(0x517cc1b727220a95ULL, config.seed);
  }
  return derive_procedural_seed(world_seed, room_id);
}

GeneratedDungeon generate_bsp_dungeon(
    const ProceduralConfig& config,
    std::uint64_t seed,
    const std::vector<ProceduralCreatureEntry>& creature_pool) {
  if (!config.generator.empty() && config.generator != "bsp") {
    throw Error("unsupported procedural generator: " + config.generator);
  }

  const int width = std::clamp(
      config.width > 0 ? config.width : (config.size > 0 ? config.size : 36), 16, 128);
  const int height = std::clamp(
      config.height > 0 ? config.height : (config.size > 0 ? config.size : 28), 16, 128);
  const int padding = std::clamp(config.padding, 1, 4);
  const int min_room = std::clamp(config.min_room_size, 4, std::min(width, height) / 2 - 2);
  const int max_room = std::clamp(config.max_room_size, min_room, std::min(width, height) - 4);
  const int target_rooms = std::clamp(config.room_count, 3, 16);
  const int corridor_width = std::clamp(config.corridor_width, 1, 3);
  const int extra_loops = std::clamp(config.extra_loops, 0, 8);

  SplitMix64 rng(seed);

  GeneratedDungeon out;
  out.seed = seed;
  out.width = width;
  out.height = height;
  out.grid.width = width;
  out.grid.height = height;
  const std::size_t cell_count =
      static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  out.grid.blocked.assign(cell_count, 1);  // solid stone until carved
  out.grid.difficult.assign(cell_count, 0);
  out.grid.elevation.assign(cell_count, 0);

  // 1. Recursive BSP partitioning inside a 1-cell solid outer border.
  const int min_leaf = min_room + padding;
  std::vector<Rect> leaves;
  leaves.push_back(Rect{1, 1, width - 2, height - 2});

  const int max_splits = target_rooms * 3;
  for (int iter = 0; iter < max_splits && static_cast<int>(leaves.size()) < target_rooms; ++iter) {
    // Pick the largest splittable leaf (with a slight random tie-break for variety).
    int best_idx = -1;
    int best_score = -1;
    for (int i = 0; i < static_cast<int>(leaves.size()); ++i) {
      const Rect& r = leaves[static_cast<std::size_t>(i)];
      const bool can_v = r.w >= min_leaf * 2;
      const bool can_h = r.h >= min_leaf * 2;
      if (!can_v && !can_h) {
        continue;
      }
      const int score = r.w * r.h + rng.range(0, 24);
      if (score > best_score) {
        best_score = score;
        best_idx = i;
      }
    }
    if (best_idx < 0) {
      break;
    }

    const Rect leaf = leaves[static_cast<std::size_t>(best_idx)];
    const bool can_v = leaf.w >= min_leaf * 2;
    const bool can_h = leaf.h >= min_leaf * 2;
    bool split_vertical = false;
    if (can_v && can_h) {
      if (leaf.w * 4 > leaf.h * 5) {
        split_vertical = true;
      } else if (leaf.h * 4 > leaf.w * 5) {
        split_vertical = false;
      } else {
        split_vertical = rng.chance(1, 2);
      }
    } else {
      split_vertical = can_v;
    }

    if (split_vertical) {
      const int lo = std::max(min_leaf, leaf.w * 35 / 100);
      const int hi = std::min(leaf.w - min_leaf, leaf.w * 65 / 100);
      const int split = (lo <= hi) ? rng.range(lo, hi) : rng.range(min_leaf, leaf.w - min_leaf);
      Rect left{leaf.x, leaf.y, split, leaf.h};
      Rect right{leaf.x + split, leaf.y, leaf.w - split, leaf.h};
      leaves[static_cast<std::size_t>(best_idx)] = left;
      leaves.push_back(right);
    } else {
      const int lo = std::max(min_leaf, leaf.h * 35 / 100);
      const int hi = std::min(leaf.h - min_leaf, leaf.h * 65 / 100);
      const int split = (lo <= hi) ? rng.range(lo, hi) : rng.range(min_leaf, leaf.h - min_leaf);
      Rect top{leaf.x, leaf.y, leaf.w, split};
      Rect bottom{leaf.x, leaf.y + split, leaf.w, leaf.h - split};
      leaves[static_cast<std::size_t>(best_idx)] = top;
      leaves.push_back(bottom);
    }
  }

  // 2. Carve one varied room inside each BSP leaf with padding.
  const int margin_lo = padding / 2;
  const int margin_hi = padding - margin_lo;
  for (int i = 0; i < static_cast<int>(leaves.size()); ++i) {
    const Rect& leaf = leaves[static_cast<std::size_t>(i)];
    const int avail_w = leaf.w - padding;
    const int avail_h = leaf.h - padding;
    if (avail_w < 3 || avail_h < 3) {
      continue;
    }
    const int rw_min = std::min(min_room, avail_w);
    const int rw_max = std::min(max_room, avail_w);
    const int rh_min = std::min(min_room, avail_h);
    const int rh_max = std::min(max_room, avail_h);

    const int rw = rng.range(rw_min, rw_max);
    const int rh = rng.range(rh_min, rh_max);
    const int extra_x = std::max(0, leaf.w - rw - margin_lo - margin_hi);
    const int extra_y = std::max(0, leaf.h - rh - margin_lo - margin_hi);
    const int rx = std::clamp(leaf.x + margin_lo + rng.range(0, extra_x), 1, width - rw - 1);
    const int ry = std::clamp(leaf.y + margin_lo + rng.range(0, extra_y), 1, height - rh - 1);

    DungeonRoom room;
    room.id = static_cast<int>(out.rooms.size());
    room.x = rx;
    room.y = ry;
    room.width = rw;
    room.height = rh;
    for (int y = ry; y < ry + rh; ++y) {
      for (int x = rx; x < rx + rw; ++x) {
        out.grid.set_blocked(GridPos{x, y}, false);
      }
    }
    out.rooms.push_back(std::move(room));
  }

  // Fallback: guarantee at least one room if dimensions were extreme.
  if (out.rooms.empty()) {
    DungeonRoom room;
    room.id = 0;
    room.x = 2;
    room.y = 2;
    room.width = std::max(4, width - 4);
    room.height = std::max(4, height - 4);
    for (int y = room.y; y < room.y + room.height; ++y) {
      for (int x = room.x; x < room.x + room.width; ++x) {
        out.grid.set_blocked(GridPos{x, y}, false);
      }
    }
    out.rooms.push_back(std::move(room));
  }

  // 3. Connect rooms with Prim's MST + up to extra_loops shortest loop edges.
  const int n = static_cast<int>(out.rooms.size());
  std::vector<std::vector<int>> adj(static_cast<std::size_t>(n));
  std::set<std::pair<int, int>> linked;

  auto add_edge = [&](int a, int b, bool is_loop) {
    const int lo = std::min(a, b);
    const int hi = std::max(a, b);
    if (lo == hi || !linked.insert({lo, hi}).second) {
      return;
    }
    adj[static_cast<std::size_t>(a)].push_back(b);
    adj[static_cast<std::size_t>(b)].push_back(a);

    DungeonCorridor corr;
    corr.from_room = lo;
    corr.to_room = hi;
    corr.is_loop = is_loop;

    const GridPos ca = out.rooms[static_cast<std::size_t>(lo)].center();
    const GridPos cb = out.rooms[static_cast<std::size_t>(hi)].center();
    std::set<GridPos> seen;
    if (rng.chance(1, 2)) {
      const GridPos elbow{cb.x, ca.y};
      carve_corridor_segment(out.grid, ca, elbow, corridor_width, corr.cells, seen);
      carve_corridor_segment(out.grid, elbow, cb, corridor_width, corr.cells, seen);
    } else {
      const GridPos elbow{ca.x, cb.y};
      carve_corridor_segment(out.grid, ca, elbow, corridor_width, corr.cells, seen);
      carve_corridor_segment(out.grid, elbow, cb, corridor_width, corr.cells, seen);
    }
    out.corridors.push_back(std::move(corr));
  };

  if (n > 1) {
    std::vector<bool> in_tree(static_cast<std::size_t>(n), false);
    in_tree[0] = true;
    for (int step = 1; step < n; ++step) {
      int best_u = -1;
      int best_v = -1;
      double best_d = std::numeric_limits<double>::max();
      for (int u = 0; u < n; ++u) {
        if (!in_tree[static_cast<std::size_t>(u)]) {
          continue;
        }
        for (int v = 0; v < n; ++v) {
          if (in_tree[static_cast<std::size_t>(v)]) {
            continue;
          }
          const double d = room_distance(out.rooms[static_cast<std::size_t>(u)],
                                         out.rooms[static_cast<std::size_t>(v)]);
          if (d < best_d) {
            best_d = d;
            best_u = u;
            best_v = v;
          }
        }
      }
      if (best_u >= 0 && best_v >= 0) {
        in_tree[static_cast<std::size_t>(best_v)] = true;
        add_edge(best_u, best_v, false);
      }
    }

    // Add extra loops connecting the nearest unconnected room pairs.
    if (extra_loops > 0 && n >= 3) {
      std::vector<EdgeCandidate> candidates;
      for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
          if (linked.count({i, j}) == 0) {
            candidates.push_back(EdgeCandidate{
                i, j,
                room_distance(out.rooms[static_cast<std::size_t>(i)],
                              out.rooms[static_cast<std::size_t>(j)])});
          }
        }
      }
      std::sort(candidates.begin(), candidates.end(),
                [](const EdgeCandidate& lhs, const EdgeCandidate& rhs) {
                  if (lhs.dist != rhs.dist) {
                    return lhs.dist < rhs.dist;
                  }
                  if (lhs.a != rhs.a) {
                    return lhs.a < rhs.a;
                  }
                  return lhs.b < rhs.b;
                });
      int added = 0;
      for (const EdgeCandidate& cand : candidates) {
        if (added >= extra_loops) {
          break;
        }
        add_edge(cand.a, cand.b, true);
        ++added;
      }
    }
  }

  // 4. Detect doorway threshold cells where corridors exit room perimeters.
  std::set<GridPos> doorway_set;
  for (const DungeonRoom& room : out.rooms) {
    // Check 1-cell ring just outside each room edge.
    auto check_threshold = [&](GridPos outside, GridPos inside) {
      if (!out.grid.in_bounds(outside) || out.grid.is_blocked(outside)) {
        return;
      }
      if (out.grid.is_blocked(inside)) {
        return;
      }
      // Make sure the outside cell isn't inside another room.
      for (const DungeonRoom& other : out.rooms) {
        if (other.id != room.id && other.contains(outside)) {
          return;
        }
      }
      // Keep doorway spaced at least 2 cells from already recorded doorways.
      for (const GridPos& existing : doorway_set) {
        if (chebyshev_squares(existing, outside) <= 1) {
          return;
        }
      }
      doorway_set.insert(outside);
    };
    for (int x = room.x; x < room.x + room.width; ++x) {
      check_threshold(GridPos{x, room.y - 1}, GridPos{x, room.y});
      check_threshold(GridPos{x, room.y + room.height}, GridPos{x, room.y + room.height - 1});
    }
    for (int y = room.y; y < room.y + room.height; ++y) {
      check_threshold(GridPos{room.x - 1, y}, GridPos{room.x, y});
      check_threshold(GridPos{room.x + room.width, y}, GridPos{room.x + room.width - 1, y});
    }
  }
  out.doorways.assign(doorway_set.begin(), doorway_set.end());

  // 5. Assign room roles (Entry, Boss, Treasure, Rest, Combat) using graph topology.
  int entry_idx = 0;
  for (int i = 1; i < n; ++i) {
    const GridPos ci = out.rooms[static_cast<std::size_t>(i)].center();
    const GridPos ce = out.rooms[static_cast<std::size_t>(entry_idx)].center();
    if (ci.x + ci.y < ce.x + ce.y) {
      entry_idx = i;
    }
  }

  const std::vector<int> dist_from_entry = bfs_distances(entry_idx, adj);
  int boss_idx = entry_idx;
  int max_dist = -1;
  double best_euclid = -1.0;
  for (int i = 0; i < n; ++i) {
    if (i == entry_idx) {
      continue;
    }
    const int d = dist_from_entry[static_cast<std::size_t>(i)];
    const double euclid = room_distance(out.rooms[static_cast<std::size_t>(entry_idx)],
                                        out.rooms[static_cast<std::size_t>(i)]);
    if (d > max_dist || (d == max_dist && euclid > best_euclid)) {
      max_dist = d;
      best_euclid = euclid;
      boss_idx = i;
    }
  }

  out.rooms[static_cast<std::size_t>(entry_idx)].role = DungeonRoomRole::Entry;
  if (boss_idx != entry_idx) {
    out.rooms[static_cast<std::size_t>(boss_idx)].role = DungeonRoomRole::Boss;
  }

  // Prefer a low-degree (side-pocket) room for Treasure.
  int treasure_idx = -1;
  int best_deg = std::numeric_limits<int>::max();
  int best_t_dist = -1;
  for (int i = 0; i < n; ++i) {
    if (i == entry_idx || i == boss_idx) {
      continue;
    }
    const int deg = static_cast<int>(adj[static_cast<std::size_t>(i)].size());
    const int d = dist_from_entry[static_cast<std::size_t>(i)];
    if (deg < best_deg || (deg == best_deg && d > best_t_dist)) {
      best_deg = deg;
      best_t_dist = d;
      treasure_idx = i;
    }
  }
  if (treasure_idx >= 0) {
    out.rooms[static_cast<std::size_t>(treasure_idx)].role = DungeonRoomRole::Treasure;
  }

  // If 5+ rooms, assign one mid-dungeon room as Rest (quiet alcove).
  int rest_idx = -1;
  if (n >= 5) {
    int best_diff = std::numeric_limits<int>::max();
    const int ideal_dist = std::max(1, max_dist / 2);
    for (int i = 0; i < n; ++i) {
      if (i == entry_idx || i == boss_idx || i == treasure_idx) {
        continue;
      }
      const int diff = std::abs(dist_from_entry[static_cast<std::size_t>(i)] - ideal_dist);
      if (diff < best_diff) {
        best_diff = diff;
        rest_idx = i;
      }
    }
    if (rest_idx >= 0) {
      out.rooms[static_cast<std::size_t>(rest_idx)].role = DungeonRoomRole::Rest;
    }
  }

  for (int i = 0; i < n; ++i) {
    DungeonRoom& r = out.rooms[static_cast<std::size_t>(i)];
    if (i != entry_idx && i != boss_idx && i != treasure_idx && i != rest_idx) {
      r.role = DungeonRoomRole::Combat;
    }
    r.name = room_title_for(r.role, i);
  }

  // 6. Entrance, return door cells (2+ cells away from entrance), and Boss exit.
  const DungeonRoom& entry_room = out.rooms[static_cast<std::size_t>(entry_idx)];
  out.entrance = entry_room.center();
  // Place return door cells along the north edge of the Entry room (or west edge if shallow)
  // and offset entrance 2 cells away so arrival never ping-pongs on the return trigger.
  if (entry_room.height >= 5) {
    const int mid_x = entry_room.x + entry_room.width / 2;
    out.return_door_cells = {{mid_x, entry_room.y}, {std::min(mid_x + 1, entry_room.x + entry_room.width - 1), entry_room.y}};
    out.entrance = GridPos{mid_x, std::min(entry_room.y + 2, entry_room.y + entry_room.height - 2)};
  } else {
    const int mid_y = entry_room.y + entry_room.height / 2;
    out.return_door_cells = {{entry_room.x, mid_y}, {entry_room.x, std::min(mid_y + 1, entry_room.y + entry_room.height - 1)}};
    out.entrance = GridPos{std::min(entry_room.x + 2, entry_room.x + entry_room.width - 2), mid_y};
  }

  const DungeonRoom& boss_room = out.rooms[static_cast<std::size_t>(boss_idx)];
  out.exit = boss_room.center();

  // Track occupied cells so enemies, containers, entrance, and return door never overlap.
  std::set<GridPos> occupied;
  occupied.insert(out.entrance);
  for (const auto& cell : out.return_door_cells) {
    occupied.insert(GridPos{cell.first, cell.second});
  }

  auto pick_free_cell = [&](const DungeonRoom& room) -> GridPos {
    const int x0 = room.x + (room.width >= 4 ? 1 : 0);
    const int x1 = room.x + room.width - 1 - (room.width >= 4 ? 1 : 0);
    const int y0 = room.y + (room.height >= 4 ? 1 : 0);
    const int y1 = room.y + room.height - 1 - (room.height >= 4 ? 1 : 0);
    for (int attempt = 0; attempt < 24; ++attempt) {
      const GridPos p{rng.range(x0, x1), rng.range(y0, y1)};
      if (!out.grid.is_blocked(p) && occupied.count(p) == 0) {
        occupied.insert(p);
        return p;
      }
    }
    for (int y = room.y; y < room.y + room.height; ++y) {
      for (int x = room.x; x < room.x + room.width; ++x) {
        const GridPos p{x, y};
        if (!out.grid.is_blocked(p) && occupied.count(p) == 0) {
          occupied.insert(p);
          return p;
        }
      }
    }
    return room.center();
  };

  // 7. Place enemies by XP budget across Combat and Boss rooms.
  std::vector<ProceduralCreatureEntry> regulars;
  std::vector<ProceduralCreatureEntry> bosses;
  for (const ProceduralCreatureEntry& entry : creature_pool) {
    if (entry.boss_candidate) {
      bosses.push_back(entry);
    } else {
      regulars.push_back(entry);
    }
  }
  if (bosses.empty() && !regulars.empty()) {
    auto it = std::max_element(regulars.begin(), regulars.end(),
                               [](const ProceduralCreatureEntry& a, const ProceduralCreatureEntry& b) {
                                 return a.xp < b.xp;
                               });
    bosses.push_back(*it);
  }
  if (regulars.empty() && !bosses.empty()) {
    regulars = bosses;
  }

  if (!regulars.empty() && config.xp_budget > 0) {
    std::vector<int> combat_rooms;
    for (const DungeonRoom& r : out.rooms) {
      if (r.role == DungeonRoomRole::Combat) {
        combat_rooms.push_back(r.id);
      }
    }

    const int boss_budget = combat_rooms.empty() ? config.xp_budget : (config.xp_budget * 40 / 100);
    const int combat_total = std::max(0, config.xp_budget - boss_budget);
    const int per_combat =
        combat_rooms.empty() ? 0 : std::max(25, combat_total / static_cast<int>(combat_rooms.size()));

    auto spawn_for_room = [&](const DungeonRoom& room, int budget, bool include_boss) {
      int remaining = budget;
      int local_idx = 0;
      const int max_in_room = std::clamp((room.width * room.height) / 10, 1, 5);

      if (include_boss && !bosses.empty()) {
        const ProceduralCreatureEntry& boss =
            bosses[static_cast<std::size_t>(rng.range(0, static_cast<int>(bosses.size()) - 1))];
        const GridPos pos = pick_free_cell(room);
        EncounterSpawn spawn;
        spawn.file = boss.file;
        spawn.instance_id = "proc-r" + std::to_string(room.id) + "-boss";
        spawn.x = pos.x;
        spawn.y = pos.y;
        out.enemies.push_back(std::move(spawn));
        remaining -= std::max(25, boss.xp);
        ++local_idx;
      }

      while (remaining > 0 && local_idx < max_in_room) {
        std::vector<const ProceduralCreatureEntry*> affordable;
        for (const ProceduralCreatureEntry& c : regulars) {
          if (std::max(10, c.xp) <= remaining) {
            affordable.push_back(&c);
          }
        }
        if (affordable.empty()) {
          if (local_idx == 0) {
            // Always place at least one creature in a combat room even if budget is tight.
            auto cheapest = std::min_element(
                regulars.begin(), regulars.end(),
                [](const ProceduralCreatureEntry& a, const ProceduralCreatureEntry& b) {
                  return a.xp < b.xp;
                });
            affordable.push_back(&(*cheapest));
          } else {
            break;
          }
        }
        const ProceduralCreatureEntry* chosen =
            affordable[static_cast<std::size_t>(rng.range(0, static_cast<int>(affordable.size()) - 1))];
        const GridPos pos = pick_free_cell(room);
        EncounterSpawn spawn;
        spawn.file = chosen->file;
        spawn.instance_id =
            "proc-r" + std::to_string(room.id) + "-e" + std::to_string(local_idx);
        spawn.x = pos.x;
        spawn.y = pos.y;
        out.enemies.push_back(std::move(spawn));
        remaining -= std::max(10, chosen->xp);
        ++local_idx;
      }
    };

    for (int rid : combat_rooms) {
      spawn_for_room(out.rooms[static_cast<std::size_t>(rid)], per_combat, false);
    }
    if (boss_idx != entry_idx) {
      spawn_for_room(out.rooms[static_cast<std::size_t>(boss_idx)], boss_budget, true);
    }
  }

  // 8. Place loot containers in Treasure and Boss rooms from loot_pool.
  if (!config.loot_pool.empty()) {
    for (const DungeonRoom& room : out.rooms) {
      if (room.role != DungeonRoomRole::Treasure && room.role != DungeonRoomRole::Boss) {
        continue;
      }
      const int chest_count = (room.role == DungeonRoomRole::Treasure && room.width * room.height >= 42) ? 2 : 1;
      for (int c = 0; c < chest_count; ++c) {
        const GridPos pos = pick_free_cell(room);
        EncounterContainer chest;
        chest.id = "proc-chest-r" + std::to_string(room.id) + "-" + std::to_string(c);
        chest.name = room.role == DungeonRoomRole::Boss ? "Sanctum Chest" : "Dungeon Chest";
        chest.loot_table = config.loot_pool[static_cast<std::size_t>(
            rng.range(0, static_cast<int>(config.loot_pool.size()) - 1))];
        chest.x = pos.x;
        chest.y = pos.y;
        out.containers.push_back(std::move(chest));
      }
    }
  }

  // 9. Place diegetic lights (torches / braziers) and sub-area HUD bounds.
  int light_idx = 0;
  for (const DungeonRoom& room : out.rooms) {
    SubAreaDef sa;
    sa.id = "proc_room_" + std::to_string(room.id);
    sa.name = room.name;
    sa.min_x = static_cast<float>(room.x) * 5.0f;
    sa.min_z = static_cast<float>(room.y) * 5.0f;
    sa.max_x = static_cast<float>(room.x + room.width) * 5.0f;
    sa.max_z = static_cast<float>(room.y + room.height) * 5.0f;
    sa.interior = true;
    sa.ambient = "darkness";
    out.sub_areas.push_back(std::move(sa));

    // Entry & Rest rooms get brighter warm braziers; combat/boss/treasure get moody torches.
    const bool warm_room =
        (room.role == DungeonRoomRole::Entry || room.role == DungeonRoomRole::Rest);
    EncounterLight light;
    light.id = "proc-light-" + std::to_string(light_idx++);
    light.kind = warm_room ? "brazier" : "torch";
    light.x = room.x + (warm_room ? room.width / 2 : 1);
    light.y = room.y + (warm_room ? room.height / 2 : 1);
    light.bright_feet = warm_room ? 20 : 15;
    light.dim_feet = warm_room ? 20 : 15;
    out.lights.push_back(std::move(light));

    if (room.width >= 7 || room.height >= 7) {
      EncounterLight second;
      second.id = "proc-light-" + std::to_string(light_idx++);
      second.kind = "torch";
      second.x = room.x + room.width - 2;
      second.y = room.y + room.height - 2;
      second.bright_feet = 15;
      second.dim_feet = 15;
      out.lights.push_back(std::move(second));
    }
  }

  return out;
}

void apply_generated_dungeon(EncounterDef& def, const GeneratedDungeon& dungeon) {
  def.width = dungeon.width;
  def.height = dungeon.height;
  def.ambient = AmbientLight::Darkness;

  def.blocked.clear();
  for (int y = 0; y < dungeon.height; ++y) {
    for (int x = 0; x < dungeon.width; ++x) {
      if (dungeon.grid.is_blocked(GridPos{x, y})) {
        def.blocked.emplace_back(x, y);
      }
    }
  }

  // Place party spawns around entrance on walkable cells.
  const std::pair<int, int> offsets[] = {{0, 0}, {1, 0}, {0, 1}, {-1, 0}, {0, -1}, {1, 1}};
  for (std::size_t i = 0; i < def.party.size(); ++i) {
    GridPos chosen = dungeon.entrance;
    for (const auto& [dx, dy] : offsets) {
      const GridPos cand{dungeon.entrance.x + dx, dungeon.entrance.y + dy};
      if (dungeon.grid.in_bounds(cand) && !dungeon.grid.is_blocked(cand)) {
        bool used = false;
        for (std::size_t j = 0; j < i; ++j) {
          if (def.party[j].x == cand.x && def.party[j].y == cand.y) {
            used = true;
            break;
          }
        }
        if (!used) {
          chosen = cand;
          break;
        }
      }
    }
    def.party[i].x = chosen.x;
    def.party[i].y = chosen.y;
  }

  def.enemies = dungeon.enemies;
  def.containers = dungeon.containers;
  def.lights = dungeon.lights;
  def.sub_areas = dungeon.sub_areas;
}

}  // namespace hexcore
