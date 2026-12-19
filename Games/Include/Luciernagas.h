#pragma once

#include "Types/LuciernagasTypes.h"

// Escena de Luciérnagas, recogerlas todas enciende el farol.
namespace Luciernagas {
  class Game : public DocumentScene {
  private:
    sf::Text hud{GetDefaultFont()}; // el nivel y las luciérnagas recogidas
    sf::Text message{GetDefaultFont()}; // el aviso del momento
    float messageTime = 0.f; // tiempo que le queda al aviso, 0 sin aviso
    int total = 0; // luciérnagas del nivel al empezar
    bool finished = false; // se encendió el último farol

  public:
    Game(EngineContext &context);

    // --- Ciclo de vida heredado de DocumentScene ---
    void Start() override;
    void Update() override;
    void Render() const override;

    void Say(const std::string &text); // aviso centrado durante unos segundos
    void Finish(); // el último farol termina el juego y lo avisa
    int Remaining(); // luciérnagas que quedan en el nivel
    int Total() const { return total; }
    bool Finished() const { return finished; }

  protected:
    void OnLevelStart() override; // crea al jugador en el inicio y cuenta las luciérnagas

  private:
    void BindInputs(); // enlaza las acciones a teclado y mando
    void Refresh(); // el texto del marcador
  };
} // namespace Luciernagas
