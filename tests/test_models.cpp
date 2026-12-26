// SPDX-License-Identifier: Apache-2.0
#include "test_harness.hpp"

#include "hexcore/models.hpp"

#include <string>

#ifndef HEXCORE_SOURCE_DIR
#define HEXCORE_SOURCE_DIR "."
#endif

void test_models() {
  using namespace hexcore;

  const std::string root = HEXCORE_SOURCE_DIR;
  const ModelCatalog catalog =
      load_model_catalog(root + "/data/srd51", root + "/schemas/v1");

  int extras = 0;
  for (const auto& [id, base] : catalog.bases) {
    if (!extras_model_id(catalog, base)) {
      continue;
    }
    ++extras;
    const std::string fallback = model_id_fallback(catalog, base.id);
    CHECK(!fallback.empty());
    CHECK(find_model_base(catalog, fallback) != nullptr);
    const ModelBase* resolved = resolve_available_base(catalog, base.id);
    CHECK(resolved != nullptr);
    if (resolved != nullptr && !model_asset_exists(catalog, base.path)) {
      CHECK(resolved->id == fallback || resolved->path.find("/extras/") == std::string::npos);
    }
  }
  CHECK(extras >= 5);
  CHECK_EQ(model_id_fallback(catalog, "druid"), "mage");
  CHECK_EQ(find_model_base(catalog, "druid")->path, "druid");

  ClassDef druid;
  druid.model = "druid";
  resolve_class_model(druid, catalog);
  CHECK(druid.model.rfind("res://assets/", 0) == 0);
}
