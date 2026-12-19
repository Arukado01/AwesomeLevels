#pragma once

#include "LuciernagasCapabilities.h"
#include "Scene/Document/DocumentScene.h"

#include <string>
#include <vector>

// Constantes de Luciérnagas, ajustables sin tocar la lógica.
namespace Luciernagas {
  // --- Niveles ---
  const std::string FIRST_LEVEL = "Prado"; // el primero, cada farol dice cuál sigue

  // --- Marcadores que el juego busca en cada nivel ---
  const std::string START_MARKER = "inicio"; // dónde aparece el jugador
  const std::string PLAYER_MARKER = "jugador"; // lo que distingue al jugador de los demás objetos sólidos
  const std::string FIREFLY_MARKER = "luciernaga"; // lo que hay que recoger
  const std::string THORNS_MARKER = "espinas"; // devuelve al jugador al inicio
  const std::string EXIT_MARKER = "salida"; // el farol que lleva al siguiente nivel
  const std::string PLAYER_PREFAB = "Jugador"; // prefab Jugador.json que se crea en el inicio

  // --- Jugador, comportamiento Caminante ---
  const double PLAYER_SPEED = 170; // velocidad por defecto, en píxeles por segundo
  const double PLAYER_MAX_SPEED = 600; // la mayor que acepta su parámetro
  const float STICK_THRESHOLD = 0.25f; // inclinación mínima del stick para moverse
  const int PLAYER_FRAME_SIZE = 32; // lado de cada cuadro de Jugador.png
  const int PLAYER_FRAMES = 4; // quieto, un paso, quieto más alto y el otro paso
  const float STEP_SECONDS = 0.12f; // lo que dura cada cuadro al andar

  // --- Luciérnagas, comportamiento Luciernaga ---
  const double FIREFLY_RADIUS = 6; // cuánto se mece alrededor de su sitio, en píxeles
  const double FIREFLY_MAX_RADIUS = 40; // el mayor vaivén que acepta su parámetro
  const double FIREFLY_SPEED = 0.35; // velocidad del vaivén, en vueltas por segundo
  const double FIREFLY_MAX_SPEED = 3; // la mayor que acepta su parámetro

  // --- Farol de salida, comportamiento Farol ---
  const int LANTERN_WIDTH = 48; // ancho de cada cuadro de Farol.png, apagado y encendido
  const int LANTERN_HEIGHT = 64; // alto de cada cuadro

  // --- Comportamientos y sus parámetros ---
  const std::string WALKER = "Caminante";
  const std::string FIREFLY = "Luciernaga";
  const std::string THORNS = "Espinas";
  const std::string LANTERN = "Farol";
  inline const std::vector<DocumentWorld::Parameter> WALKER_PARAMETERS = {{"velocidad", DocumentWorld::ParameterType::Number, PLAYER_SPEED, 0, PLAYER_MAX_SPEED}};
  inline const std::vector<DocumentWorld::Parameter> FIREFLY_PARAMETERS = {{"radio", DocumentWorld::ParameterType::Number, FIREFLY_RADIUS, 0, FIREFLY_MAX_RADIUS},
                                                                           {"vueltas", DocumentWorld::ParameterType::Number, FIREFLY_SPEED, 0, FIREFLY_MAX_SPEED}};
  inline const std::vector<DocumentWorld::Parameter> LANTERN_PARAMETERS = {{"siguiente", DocumentWorld::ParameterType::Text, std::string()}};

  // --- Textos ---
  const unsigned HUD_TEXT_SIZE = 20; // tamaño de letra del marcador
  const unsigned MESSAGE_TEXT_SIZE = 24; // tamaño de letra de los avisos
  const float HUD_MARGIN = 16.f; // distancia del marcador a la esquina
  const float MESSAGE_SECONDS = 2.5f; // lo que dura un aviso en pantalla
  const sf::Color HUD_COLOR(255, 240, 170); // el amarillo de las luciérnagas
  const sf::Color MESSAGE_COLOR(255, 255, 255);
  const sf::Color TEXT_OUTLINE(20, 24, 30); // borde de los textos, para leerlos sobre cualquier fondo
  const std::string HUD_FORMAT = "%s  ·  Luciérnagas: %d de %d"; // nivel, recogidas y total
  const std::string LIT_TEXT = "¡El farol se ha encendido!";
  const std::string THORNS_TEXT = "¡Ay, espinas! Vuelves al inicio.";
  const std::string END_TEXT = "¡Has encendido todos los faroles!\nPulsa M para volver al menú.";
} // namespace Luciernagas
