// Niveles y prefabs como los lee el juego, todos terminables.
#include "Luciernagas.h"
#include "TestSupport.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {
  namespace fs = std::filesystem;
  using namespace Luciernagas;
  using Doc = SceneDocument;

  const fs::path SCENES = fs::path("Content") / "Scenes" / "Luciernagas"; // corre en la carpeta de ejecución con su Content/
  constexpr float STEP = 4.f; // paso de la búsqueda del camino, en píxeles

  std::string ReadBytes(const fs::path &file) {
    std::ifstream in(file, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  }

  // Los documentos de una carpeta, por nombre, sin la papelera.
  std::vector<fs::path> Documents(const fs::path &folder) {
    std::vector<fs::path> files;
    for (const fs::directory_entry &entry : fs::directory_iterator(folder)) {
      if (entry.is_regular_file() && entry.path().extension() == ".json") {
        files.push_back(entry.path());
      }
    }
    std::ranges::sort(files);
    return files;
  }

  // Registra los comportamientos del juego vacíos, solo para cargar.
  void RegisterAll(DocumentWorld &world) {
    const auto idle = [](const DocumentWorld::Params &) { return std::make_unique<DocumentWorld::Behavior>(); };
    world.Register(WALKER, WALKER_PARAMETERS, idle);
    world.Register(FIREFLY, FIREFLY_PARAMETERS, idle);
    world.Register(THORNS, {}, idle);
    world.Register(LANTERN, LANTERN_PARAMETERS, idle);
  }

  // Documento leído como el juego, válido y estable al reescribirlo.
  std::optional<Doc> Read(const fs::path &file, bool prefab) {
    const std::string shown = file.generic_string();
    const std::string bytes = ReadBytes(file);
    Doc::ReadResult read = Doc::Parse(bytes, shown);
    EXPECT_TRUE(read.document.has_value());
    if (!read.document) {
      return std::nullopt;
    }
    DocumentWorld world;
    RegisterAll(world);
    Doc::Problems problems = world.Check(*read.document, shown);
    if (prefab) {
      Doc::Problems rules = DocumentWorld::CheckPrefab(*read.document, shown);
      problems.insert(problems.end(), rules.begin(), rules.end());
    }
    for (const Doc::Problem &problem : problems) {
      std::printf("  %s\n", Doc::Describe(problem).c_str());
    }
    EXPECT_TRUE(!Doc::HasErrors(problems));
    EXPECT_TRUE(read.document->name == file.stem().string());
    EXPECT_TRUE(read.document->ToText() == bytes); // se relee con los mismos bytes
    for (const Doc::Object &object : read.document->objects) {
      if (const auto *sprite = object.Find<Doc::Sprite>()) {
        EXPECT_TRUE(fs::is_regular_file(fs::path("Content") / "Textures" / sprite->texture));
      }
    }
    return std::move(read.document);
  }

  const DocumentWorld::Instance *OnlyMarker(DocumentWorld &world, const std::string &kind) {
    const std::vector<DocumentWorld::Instance *> found = world.FindByMarker(kind);
    EXPECT_TRUE(found.size() == 1);
    return found.empty() ? nullptr : found.front();
  }

  // Nivel al que lleva su farol.
  std::string NextLevel(const Doc &level) {
    for (const Doc::Object &object : level.objects) {
      const auto *marker = object.Find<Doc::Marker>();
      const auto *behavior = object.Find<Doc::Behavior>();
      if (marker && marker->kind == EXIT_MARKER && behavior && behavior->id == LANTERN) {
        const auto next = behavior->params.find("siguiente");
        return next == behavior->params.end() ? std::string() : std::get<std::string>(next->second);
      }
    }
    return {};
  }

  // Desde el inicio se llega a cada luciérnaga y al farol.
  void Playable(const Doc &level, const sf::FloatRect &feet) {
    DocumentWorld world;
    RegisterAll(world);
    Doc::Problems problems;
    EXPECT_TRUE(world.Load(level, level.name, problems));
    const DocumentWorld::Instance *start = OnlyMarker(world, START_MARKER);
    const DocumentWorld::Instance *exit = OnlyMarker(world, EXIT_MARKER);
    const DocumentWorld::Instance *camera = world.PrimaryCamera();
    EXPECT_TRUE(start && exit && camera);
    if (!start || !exit || !camera) {
      return;
    }
    const auto *lens = camera->object.Find<Doc::Camera>();
    const sf::Vector2f size(static_cast<float>(lens->size[0]), static_cast<float>(lens->size[1]));
    const sf::FloatRect area(camera->Position() - size / 2.f, size);
    std::vector<sf::FloatRect> walls;
    std::vector<sf::FloatRect> goals;
    for (const auto &instance : world.Instances()) {
      const auto *collider = instance->object.Find<Doc::Collider>();
      const std::optional<sf::FloatRect> box = instance->Box();
      if (!collider || !box) {
        continue;
      }
      if (!collider->trigger || HasMarker(*instance, THORNS_MARKER)) {
        walls.push_back(*box);
      } else if (HasMarker(*instance, FIREFLY_MARKER) || HasMarker(*instance, EXIT_MARKER)) {
        goals.push_back(*box);
      }
    }
    const auto boxAt = [&feet](sf::Vector2f at) { return sf::FloatRect(at + feet.position, feet.size); };
    const auto free = [&](sf::Vector2f at) {
      const sf::FloatRect box = boxAt(at);
      const bool inside = box.position.x >= area.position.x && box.position.y >= area.position.y &&
                          box.position.x + box.size.x <= area.position.x + area.size.x && box.position.y + box.size.y <= area.position.y + area.size.y;
      return inside && std::ranges::none_of(walls, [&box](const sf::FloatRect &wall) { return wall.findIntersection(box).has_value(); });
    };
    const sf::Vector2f origin = start->Position();
    EXPECT_TRUE(free(origin));
    std::set<std::pair<int, int>> seen{{0, 0}};
    std::deque<std::pair<int, int>> queue{{0, 0}};
    std::vector<bool> reached(goals.size(), false);
    while (!queue.empty()) {
      const auto [i, j] = queue.front();
      queue.pop_front();
      const sf::FloatRect box = boxAt(origin + sf::Vector2f(i * STEP, j * STEP));
      for (std::size_t g = 0; g < goals.size(); ++g) {
        reached[g] = reached[g] || goals[g].findIntersection(box).has_value();
      }
      for (const auto &[di, dj] : {std::pair{1, 0}, std::pair{-1, 0}, std::pair{0, 1}, std::pair{0, -1}}) {
        const std::pair<int, int> next{i + di, j + dj};
        if (!seen.contains(next) && free(origin + sf::Vector2f(next.first * STEP, next.second * STEP))) {
          seen.insert(next);
          queue.push_back(next);
        }
      }
    }
    const auto missing = std::ranges::count(reached, false);
    std::printf("%s: %zu luciérnagas y su farol, %td sin alcanzar; %zu posiciones libres\n", level.name.c_str(), goals.size() - 1, missing, seen.size());
    EXPECT_TRUE(missing == 0);
  }
} // namespace

int main() {
  if (std::getenv("AE_TEST_FORCE_FAIL")) {
    EXPECT_TRUE(false); // la prueba negativa comprueba que un fallo se ve
  }
  // Prefabs válidos, con una sola raíz y sin cámara primaria.
  std::map<std::string, Doc> prefabs;
  for (const fs::path &file : Documents(SCENES / "Prefabs")) {
    if (std::optional<Doc> prefab = Read(file, true)) {
      prefabs.emplace(prefab->name, std::move(*prefab));
    }
  }
  EXPECT_TRUE(prefabs.contains(PLAYER_PREFAB));
  sf::FloatRect feet;
  if (const auto found = prefabs.find(PLAYER_PREFAB); found != prefabs.end()) {
    const auto *collider = found->second.objects.front().Find<Doc::Collider>();
    EXPECT_TRUE(collider && !collider->trigger && found->second.objects.front().Find<Doc::Marker>()->kind == PLAYER_MARKER);
    if (collider) {
      feet = sf::FloatRect({static_cast<float>(collider->box[0]), static_cast<float>(collider->box[1])},
                           {static_cast<float>(collider->box[2]), static_cast<float>(collider->box[3])});
    }
  }

  // Los faroles encadenan todos los niveles sin repetir hasta el final.
  std::map<std::string, Doc> levels;
  for (const fs::path &file : Documents(SCENES)) {
    if (std::optional<Doc> level = Read(file, false)) {
      levels.emplace(level->name, std::move(*level));
    }
  }
  std::vector<std::string> chain;
  for (std::string at = FIRST_LEVEL; !at.empty() && levels.contains(at) && std::ranges::find(chain, at) == chain.end(); at = NextLevel(levels.at(at))) {
    chain.push_back(at);
  }
  std::printf("niveles: %zu; cadena:", levels.size());
  for (const std::string &name : chain) {
    std::printf(" %s", name.c_str());
  }
  std::printf("\n");
  EXPECT_TRUE(chain.size() == levels.size() && !chain.empty() && NextLevel(levels.at(chain.back())).empty());

  // Cada nivel se puede terminar.
  for (const auto &[name, level] : levels) {
    Playable(level, feet);
  }

  // La fuente del juego tiene cada carácter de sus textos.
  int absent = 0;
  for (const std::string &text : {HUD_FORMAT, LIT_TEXT, THORNS_TEXT, END_TEXT}) {
    const sf::String wide = sf::String::fromUtf8(text.begin(), text.end());
    for (const char32_t character : wide) {
      if (character >= U' ' && !GetDefaultFont().hasGlyph(character)) {
        std::printf("  sin glifo: U+%04X\n", static_cast<unsigned>(character));
        ++absent;
      }
    }
  }
  EXPECT_TRUE(absent == 0);
  return TestSupport::Result();
}
