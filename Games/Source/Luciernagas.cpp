#include "Luciernagas.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

using namespace Luciernagas;

namespace {
  // Convierte textos UTF-8 con fromUtf8 para que salgan bien.
  sf::String Utf8(const std::string &text) { return sf::String::fromUtf8(text.begin(), text.end()); }

  // Estilo común de textos con tamaño, color y borde oscuro.
  void Style(sf::Text &text, unsigned size, sf::Color color) {
    text.setCharacterSize(size);
    text.setFillColor(color);
    text.setOutlineColor(TEXT_OUTLINE);
    text.setOutlineThickness(2.f);
  }

  // Cuadro de una hoja de sprites en una sola fila.
  SceneDocument::PixelRect Frame(int index, int width, int height) { return {index * width, 0, width, height}; }

  // Área de la cámara primaria, o la de diseño sin cámara.
  sf::FloatRect CameraArea(const DocumentWorld &world) {
    if (const DocumentWorld::Instance *camera = world.PrimaryCamera()) {
      if (const auto *lens = camera->object.Find<SceneDocument::Camera>()) {
        const sf::Vector2f size(static_cast<float>(lens->size[0]), static_cast<float>(lens->size[1]));
        return {camera->Position() - size / 2.f, size};
      }
    }
    return {{0.f, 0.f}, sf::Vector2f(gConfig.windowSize)};
  }

  // Dice si la caja choca con una caja sólida ajena.
  bool Blocked(const DocumentWorld &world, const DocumentWorld::Instance &self, const sf::FloatRect &box) {
    for (const auto &instance : world.Instances()) {
      const auto *collider = instance->object.Find<SceneDocument::Collider>();
      if (instance.get() == &self || instance->destroying || !collider || collider->trigger) {
        continue;
      }
      if (const std::optional<sf::FloatRect> other = instance->Box(); other && other->findIntersection(box)) {
        return true;
      }
    }
    return false;
  }

  // Caja actual de un objeto sin padre, antes de actualizar el mundo.
  std::optional<sf::FloatRect> BoxNow(const SceneDocument::Object &object) {
    const auto *collider = object.Find<SceneDocument::Collider>();
    if (!collider) {
      return std::nullopt;
    }
    const SceneDocument::Transform &t = object.transform;
    const sf::Vector2f scale(static_cast<float>(t.scale[0]), static_cast<float>(t.scale[1]));
    const sf::Vector2f corner(static_cast<float>(t.position[0] + collider->box[0] * t.scale[0]), static_cast<float>(t.position[1] + collider->box[1] * t.scale[1]));
    return sf::FloatRect(corner, {static_cast<float>(collider->box[2]) * scale.x, static_cast<float>(collider->box[3]) * scale.y});
  }

  // La caja dentro de un rectángulo, entera.
  bool Within(const sf::FloatRect &box, const sf::FloatRect &area) {
    return box.position.x >= area.position.x && box.position.y >= area.position.y && box.position.x + box.size.x <= area.position.x + area.size.x &&
           box.position.y + box.size.y <= area.position.y + area.size.y;
  }
} // namespace

bool Luciernagas::HasMarker(const DocumentWorld::Instance &instance, const std::string &kind) {
  const auto *marker = instance.object.Find<SceneDocument::Marker>();
  return marker && marker->kind == kind;
}

// El constructor registra los comportamientos, los niveles van en Start.
Game::Game(EngineContext &context) : DocumentScene(context, "Luciernagas", FIRST_LEVEL) {
  RegisterBehavior<Walker>(WALKER, WALKER_PARAMETERS);
  RegisterBehavior<Firefly>(FIREFLY, FIREFLY_PARAMETERS);
  RegisterBehavior<Thorns>(THORNS);
  RegisterBehavior<Lantern>(LANTERN, LANTERN_PARAMETERS);

  Style(hud, HUD_TEXT_SIZE, HUD_COLOR);
  Style(message, MESSAGE_TEXT_SIZE, MESSAGE_COLOR);
  hud.setPosition({HUD_MARGIN, HUD_MARGIN});
}

// Cada Start enlaza las acciones y empieza por el primer nivel.
void Game::Start() {
  ctx.cursor.SetVisible(false); // la escena no usa el ratón y la pausa lo muestra
  BindInputs();
  finished = false;
  messageTime = 0.f;
  total = 0;
  DocumentScene::Start();
}

// Start repone los bindings que borra el cambio de escena.
void Game::BindInputs() {
  ctx.input.Bind(MoveLeft, Input::Keyboard{sf::Keyboard::Scan::Left});
  ctx.input.Bind(MoveLeft, Input::Keyboard{sf::Keyboard::Scan::A});
  ctx.input.Bind(MoveLeft, Input::Axis{sf::Joystick::Axis::X, -STICK_THRESHOLD});

  ctx.input.Bind(MoveRight, Input::Keyboard{sf::Keyboard::Scan::Right});
  ctx.input.Bind(MoveRight, Input::Keyboard{sf::Keyboard::Scan::D});
  ctx.input.Bind(MoveRight, Input::Axis{sf::Joystick::Axis::X, STICK_THRESHOLD});

  ctx.input.Bind(MoveUp, Input::Keyboard{sf::Keyboard::Scan::Up});
  ctx.input.Bind(MoveUp, Input::Keyboard{sf::Keyboard::Scan::W});
  ctx.input.Bind(MoveUp, Input::Axis{sf::Joystick::Axis::Y, -STICK_THRESHOLD});

  ctx.input.Bind(MoveDown, Input::Keyboard{sf::Keyboard::Scan::Down});
  ctx.input.Bind(MoveDown, Input::Keyboard{sf::Keyboard::Scan::S});
  ctx.input.Bind(MoveDown, Input::Axis{sf::Joystick::Axis::Y, STICK_THRESHOLD});
}

// El jugador aparece en el marcador de inicio de cada nivel.
void Game::OnLevelStart() {
  if (const std::vector<DocumentWorld::Instance *> starts = World().FindByMarker(START_MARKER); !starts.empty()) {
    SpawnPrefab(PLAYER_PREFAB, starts.front()->Position());
  }
  total = Remaining();
  Refresh();
}

void Game::Update() {
  DocumentScene::Update();
  messageTime = std::max(0.f, messageTime - ctx.time.GetDeltaTime());
  Refresh();
}

// El nivel con su cámara y encima el marcador y el aviso.
void Game::Render() const {
  DocumentScene::Render();
  ctx.renderer.Draw(hud);
  if (messageTime > 0.f || finished) {
    ctx.renderer.Draw(message);
  }
}

void Game::Say(const std::string &text) {
  message.setString(Utf8(text));
  message.setOrigin(message.getLocalBounds().getCenter());
  message.setPosition(sf::Vector2f(gConfig.windowSize) / 2.f);
  messageTime = MESSAGE_SECONDS;
}

void Game::Finish() {
  finished = true;
  Say(END_TEXT);
}

int Game::Remaining() {
  const std::vector<DocumentWorld::Instance *> fireflies = World().FindByMarker(FIREFLY_MARKER);
  return static_cast<int>(std::ranges::count_if(fireflies, [](const DocumentWorld::Instance *firefly) { return !firefly->destroying; }));
}

void Game::Refresh() {
  char text[160];
  std::snprintf(text, sizeof(text), HUD_FORMAT.c_str(), Level().c_str(), total - Remaining(), total);
  hud.setString(Utf8(text));
}

Walker::Walker(DocumentScene &scene, const DocumentWorld::Params &params)
    : scene(scene), speed(static_cast<float>(std::get<double>(params.at("velocidad")))) {}

// Mueve al jugador eje a eje para deslizarse por las paredes.
void Walker::Update(DocumentWorld &world, DocumentWorld::Instance &self, float deltaTime) {
  const InputManager &input = scene.Context().input;
  sf::Vector2f direction;
  if (input.Pressed(MoveLeft)) {
    direction.x -= 1.f;
  }
  if (input.Pressed(MoveRight)) {
    direction.x += 1.f;
  }
  if (input.Pressed(MoveUp)) {
    direction.y -= 1.f;
  }
  if (input.Pressed(MoveDown)) {
    direction.y += 1.f;
  }
  auto *sprite = self.object.Find<SceneDocument::Sprite>();
  const std::optional<sf::FloatRect> start = BoxNow(self.object);
  if (direction == sf::Vector2f() || !start) {
    clock = 0.f;
    if (sprite) {
      sprite->rect = Frame(0, PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE);
    }
    return;
  }
  const sf::Vector2f step = direction.normalized() * speed * deltaTime;
  const sf::FloatRect area = CameraArea(world);
  sf::FloatRect box = *start;
  SceneDocument::Vector &position = self.object.transform.position;
  for (const sf::Vector2f axis : {sf::Vector2f(step.x, 0.f), sf::Vector2f(0.f, step.y)}) {
    const sf::FloatRect moved({box.position + axis, box.size});
    if (axis != sf::Vector2f() && Within(moved, area) && !Blocked(world, self, moved)) {
      box = moved;
      position[0] += axis.x;
      position[1] += axis.y;
    }
  }
  clock += deltaTime;
  if (sprite) {
    sprite->rect = Frame(1 + static_cast<int>(clock / STEP_SECONDS) % (PLAYER_FRAMES - 1), PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE);
  }
}

Firefly::Firefly(DocumentScene &, const DocumentWorld::Params &params)
    : radius(std::get<double>(params.at("radio"))), turns(std::get<double>(params.at("vueltas"))) {}

void Firefly::Start(DocumentWorld &, DocumentWorld::Instance &self) {
  home = self.object.transform.position;
  phase = std::fmod(self.Id() * 0.618, 1.0) * 2 * std::numbers::pi; // cada una empieza en otro punto del vaivén
}

// Un ocho tumbado alrededor de su sitio.
void Firefly::Update(DocumentWorld &, DocumentWorld::Instance &self, float deltaTime) {
  time += deltaTime;
  const double angle = 2 * std::numbers::pi * turns * time + phase;
  self.object.transform.position = {home[0] + radius * std::cos(angle), home[1] + radius * 0.5 * std::sin(2 * angle)};
}

void Firefly::OnTriggerEnter(DocumentWorld &world, DocumentWorld::Instance &self, DocumentWorld::Instance &other) {
  if (HasMarker(other, PLAYER_MARKER)) {
    world.Destroy(self.Id());
  }
}

Thorns::Thorns(DocumentScene &scene, const DocumentWorld::Params &) : game(static_cast<Game &>(scene)) {}

void Thorns::OnTriggerEnter(DocumentWorld &world, DocumentWorld::Instance &, DocumentWorld::Instance &other) {
  if (!HasMarker(other, PLAYER_MARKER)) {
    return;
  }
  if (const std::vector<DocumentWorld::Instance *> starts = world.FindByMarker(START_MARKER); !starts.empty()) {
    const sf::Vector2f start = starts.front()->Position();
    other.object.transform.position = {start.x, start.y};
    game.Say(THORNS_TEXT);
  }
}

Lantern::Lantern(DocumentScene &scene, const DocumentWorld::Params &params)
    : game(static_cast<Game &>(scene)), next(std::get<std::string>(params.at("siguiente"))) {}

// Se enciende al acabar las luciérnagas y lleva al jugador cercano.
void Lantern::Update(DocumentWorld &world, DocumentWorld::Instance &self, float) {
  if (!lit && game.Remaining() == 0) {
    lit = true;
    if (auto *sprite = self.object.Find<SceneDocument::Sprite>()) {
      sprite->rect = Frame(1, LANTERN_WIDTH, LANTERN_HEIGHT);
    }
    if (game.Total() > 0) {
      game.Say(LIT_TEXT);
    }
  }
  if (lit && playerInside && !used) {
    used = true;
    if (next.empty()) {
      game.Finish();
    } else {
      world.ChangeLevel(next);
    }
  }
}

void Lantern::OnTriggerEnter(DocumentWorld &, DocumentWorld::Instance &, DocumentWorld::Instance &other) {
  playerInside = playerInside || HasMarker(other, PLAYER_MARKER);
}

void Lantern::OnTriggerExit(DocumentWorld &, DocumentWorld::Instance &, DocumentWorld::Instance &other) {
  playerInside = playerInside && !HasMarker(other, PLAYER_MARKER);
}
