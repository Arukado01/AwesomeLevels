#pragma once

#include "Config/LuciernagasConfig.h"

namespace Luciernagas {
  class Game;

  // Acciones lógicas que Start enlaza a teclado y mando.
  enum Action {
    MoveLeft,
    MoveRight,
    MoveUp,
    MoveDown
  };

  // Se mueve con las acciones y lo paran las cajas sólidas.
  class Walker : public DocumentWorld::Behavior {
  private:
    DocumentScene &scene; // da acceso a ctx y al nivel
    float speed; // parámetro "velocidad", en píxeles por segundo
    float clock = 0.f; // tiempo andando, para elegir el cuadro

  public:
    Walker(DocumentScene &scene, const DocumentWorld::Params &params);

    void Update(DocumentWorld &world, DocumentWorld::Instance &self, float deltaTime) override;
  };

  // Se mece en su sitio y desaparece al tocarla el jugador.
  class Firefly : public DocumentWorld::Behavior {
  private:
    double radius; // parámetro "radio", cuánto se aleja de su sitio
    double turns; // parámetro "vueltas", vueltas por segundo
    double phase = 0; // inicio del vaivén, distinto en cada una
    double time = 0;
    SceneDocument::Vector home{}; // su sitio en el nivel

  public:
    Firefly(DocumentScene &scene, const DocumentWorld::Params &params);

    void Start(DocumentWorld &world, DocumentWorld::Instance &self) override;
    void Update(DocumentWorld &world, DocumentWorld::Instance &self, float deltaTime) override;
    void OnTriggerEnter(DocumentWorld &world, DocumentWorld::Instance &self, DocumentWorld::Instance &other) override;
  };

  // Devuelven al jugador al marcador de inicio del nivel.
  class Thorns : public DocumentWorld::Behavior {
  private:
    Game &game; // para avisar en pantalla

  public:
    Thorns(DocumentScene &scene, const DocumentWorld::Params &params);

    void OnTriggerEnter(DocumentWorld &world, DocumentWorld::Instance &self, DocumentWorld::Instance &other) override;
  };

  // Se enciende sin luciérnagas y lleva al siguiente nivel o al final.
  class Lantern : public DocumentWorld::Behavior {
  private:
    Game &game; // para avisar en pantalla y terminar
    std::string next; // parámetro "siguiente", nivel al que lleva o vacío
    bool lit = false;
    bool playerInside = false; // jugador junto al farol, cuenta si se enciende así
    bool used = false; // ya llevó al jugador, no repite

  public:
    Lantern(DocumentScene &scene, const DocumentWorld::Params &params);

    void Update(DocumentWorld &world, DocumentWorld::Instance &self, float deltaTime) override;
    void OnTriggerEnter(DocumentWorld &world, DocumentWorld::Instance &self, DocumentWorld::Instance &other) override;
    void OnTriggerExit(DocumentWorld &world, DocumentWorld::Instance &self, DocumentWorld::Instance &other) override;
  };

  // Dice si un objeto tiene un marcador de ese tipo.
  bool HasMarker(const DocumentWorld::Instance &instance, const std::string &kind);
} // namespace Luciernagas
