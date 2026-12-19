// Dibuja las texturas de Luciérnagas siempre igual, o las comprueba.
#include <SFML/Graphics/Image.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <numbers>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {
  namespace fs = std::filesystem;
  using sf::Color;

  // Paleta de jardín nocturno con la luz amarilla de las luciérnagas.
  const Color OUTLINE(16, 22, 28);
  const Color SHADOW(0, 0, 0, 70);
  const Color GRASS[3] = {Color(28, 52, 42), Color(33, 60, 47), Color(38, 68, 52)};
  const Color TUFT(56, 94, 64);
  const Color TUFT_DARK(22, 42, 34);
  const Color LEAF_DARK(22, 66, 46);
  const Color LEAF(34, 92, 60);
  const Color LEAF_LIGHT(58, 126, 80);
  const Color BARK_DARK(58, 40, 30);
  const Color BARK(86, 60, 42);
  const Color BARK_LIGHT(114, 84, 58);
  const Color WATER_DEEP(24, 48, 88);
  const Color WATER(32, 66, 116);
  const Color WATER_LIGHT(78, 128, 178);
  const Color STONE_DARK(70, 74, 84);
  const Color STONE(102, 106, 118);
  const Color STONE_LIGHT(142, 146, 156);
  const Color DIRT_DARK(68, 56, 44);
  const Color DIRT(86, 72, 56);
  const Color DIRT_LIGHT(108, 92, 72);
  const Color THORN_DARK(52, 28, 50);
  const Color THORN(86, 48, 78);
  const Color THORN_TIP(222, 204, 216);
  const Color GLOW(255, 232, 130);
  const Color GLOW_CORE(255, 252, 222);
  const Color CLOAK_DARK(46, 54, 104);
  const Color CLOAK(64, 76, 140);
  const Color CLOAK_LIGHT(88, 102, 170);
  const Color SKIN(236, 196, 160);
  const Color BOOT(60, 42, 34);
  const Color IRON(40, 44, 52);
  const Color IRON_LIGHT(76, 82, 94);
  const Color GLASS_OFF(44, 52, 70);
  const Color FLOWER_PINK(232, 140, 182);
  const Color FLOWER_BLUE(130, 160, 236);
  const Color FLOWER_CENTER(250, 226, 120);

  // Ruido determinista entre 0 y 1 por punto y semilla.
  double Noise(int x, int y, int seed) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + static_cast<std::uint32_t>(seed) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<double>(h & 0xFFFFu) / 65535.0;
  }

  // Lienzo con las operaciones de dibujo que usa el arte.
  class Canvas {
  public:
    Canvas(unsigned width, unsigned height) : image_({width, height}, Color::Transparent) {}

    int Width() const { return static_cast<int>(image_.getSize().x); }
    int Height() const { return static_cast<int>(image_.getSize().y); }
    const sf::Image &Image() const { return image_; }

    Color Get(int x, int y) const { return Inside(x, y) ? image_.getPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}) : Color::Transparent; }

    void Set(int x, int y, Color color) {
      if (Inside(x, y)) {
        image_.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}, color);
      }
    }

    // Mezcla el color según su alfa para sombras y halos.
    void Blend(int x, int y, Color color) {
      if (!Inside(x, y) || color.a == 0) {
        return;
      }
      const Color under = Get(x, y);
      const double a = color.a / 255.0;
      const double b = under.a / 255.0;
      const double out = a + b * (1 - a);
      const auto mix = [&](std::uint8_t top, std::uint8_t bottom) {
        return static_cast<std::uint8_t>(std::lround((top * a + bottom * b * (1 - a)) / out));
      };
      Set(x, y, Color(mix(color.r, under.r), mix(color.g, under.g), mix(color.b, under.b), static_cast<std::uint8_t>(std::lround(out * 255))));
    }

    void Rect(int x, int y, int width, int height, Color color) {
      for (int j = y; j < y + height; ++j) {
        for (int i = x; i < x + width; ++i) {
          Set(i, j, color);
        }
      }
    }

    // Pinta la elipse, mezclando en vez de sustituir con blend.
    void Ellipse(double cx, double cy, double rx, double ry, Color color, bool blend = false) {
      for (int j = static_cast<int>(std::floor(cy - ry)); j <= static_cast<int>(std::ceil(cy + ry)); ++j) {
        for (int i = static_cast<int>(std::floor(cx - rx)); i <= static_cast<int>(std::ceil(cx + rx)); ++i) {
          const double dx = (i + 0.5 - cx) / rx;
          const double dy = (j + 0.5 - cy) / ry;
          if (dx * dx + dy * dy <= 1.0) {
            blend ? Blend(i, j, color) : Set(i, j, color);
          }
        }
      }
    }

    void Disc(double cx, double cy, double r, Color color, bool blend = false) { Ellipse(cx, cy, r, r, color, blend); }

    // Halo de luz que se apaga hacia el borde.
    void Halo(double cx, double cy, double r, Color color, int alpha) {
      for (int j = static_cast<int>(std::floor(cy - r)); j <= static_cast<int>(std::ceil(cy + r)); ++j) {
        for (int i = static_cast<int>(std::floor(cx - r)); i <= static_cast<int>(std::ceil(cx + r)); ++i) {
          const double d = std::hypot(i + 0.5 - cx, j + 0.5 - cy) / r;
          if (d < 1.0) {
            Blend(i, j, Color(color.r, color.g, color.b, static_cast<std::uint8_t>(std::lround(alpha * (1 - d) * (1 - d)))));
          }
        }
      }
    }

    // Línea de un píxel entre dos puntos con Bresenham.
    void Line(int x0, int y0, int x1, int y1, Color color) {
      const int dx = std::abs(x1 - x0);
      const int dy = -std::abs(y1 - y0);
      const int sx = x0 < x1 ? 1 : -1;
      const int sy = y0 < y1 ? 1 : -1;
      for (int err = dx + dy;;) {
        Set(x0, y0, color);
        if (x0 == x1 && y0 == y1) {
          break;
        }
        const int e2 = 2 * err;
        if (e2 >= dy) {
          err += dy;
          x0 += sx;
        }
        if (e2 <= dx) {
          err += dx;
          y0 += sy;
        }
      }
    }

    // Contorno oscuro alrededor de los píxeles opacos del rectángulo.
    void Outline(Color color, int x = 0, int y = 0, int width = -1, int height = -1) {
      width = width < 0 ? Width() : width;
      height = height < 0 ? Height() : height;
      std::vector<std::pair<int, int>> edge;
      for (int j = y; j < y + height; ++j) {
        for (int i = x; i < x + width; ++i) {
          if (Get(i, j).a >= 200) {
            continue;
          }
          const auto solid = [&](int a, int b) { return a >= x && b >= y && a < x + width && b < y + height && Get(a, b).a >= 200; };
          if (solid(i - 1, j) || solid(i + 1, j) || solid(i, j - 1) || solid(i, j + 1)) {
            edge.emplace_back(i, j);
          }
        }
      }
      for (const auto &[i, j] : edge) {
        Set(i, j, color);
      }
    }

  private:
    sf::Image image_;

    bool Inside(int x, int y) const { return x >= 0 && y >= 0 && x < Width() && y < Height(); }
  };

  // Césped con manchas, matas y alguna flor diminuta.
  Canvas Garden() {
    Canvas canvas(800, 800);
    for (int y = 0; y < 800; ++y) {
      for (int x = 0; x < 800; ++x) {
        const double n = Noise(x / 4, y / 4, 1);
        canvas.Set(x, y, GRASS[n < 0.45 ? 0 : n < 0.85 ? 1 : 2]);
      }
    }
    for (int i = 0; i < 900; ++i) {
      const int x = static_cast<int>(Noise(i, 0, 2) * 796) + 2;
      const int y = static_cast<int>(Noise(i, 1, 3) * 796) + 2;
      canvas.Set(x, y + 1, TUFT_DARK);
      for (const auto &[dx, dy] : std::vector<std::pair<int, int>>{{0, 0}, {-1, -1}, {1, -1}, {0, -1}, {-2, -2}, {2, -2}}) {
        canvas.Set(x + dx, y + dy, TUFT);
      }
    }
    const Color dots[3] = {Color(150, 122, 200), Color(200, 150, 190), Color(236, 226, 170)};
    for (int i = 0; i < 140; ++i) {
      const int x = static_cast<int>(Noise(i, 2, 4) * 798) + 1;
      const int y = static_cast<int>(Noise(i, 3, 5) * 798) + 1;
      canvas.Set(x, y, dots[i % 3]);
    }
    return canvas;
  }

  // Camino de tierra con guijarros, de 32 × 32.
  Canvas Path() {
    Canvas canvas(32, 32);
    for (int y = 0; y < 32; ++y) {
      for (int x = 0; x < 32; ++x) {
        const double n = Noise(x / 2, y / 2, 11);
        canvas.Set(x, y, n < 0.3 ? DIRT_DARK : n < 0.8 ? DIRT : DIRT_LIGHT);
      }
    }
    for (int i = 0; i < 9; ++i) {
      const int x = static_cast<int>(Noise(i, 0, 12) * 28) + 2;
      const int y = static_cast<int>(Noise(i, 1, 13) * 28) + 2;
      canvas.Rect(x, y, 2, 2, STONE);
      canvas.Set(x, y, STONE_LIGHT);
      canvas.Set(x + 1, y + 2, DIRT_DARK);
    }
    return canvas;
  }

  // Arbusto de 48 × 48 con sombra, es un obstáculo.
  Canvas Bush() {
    Canvas canvas(48, 48);
    canvas.Ellipse(24, 42, 18, 5, SHADOW, true);
    for (const auto &[x, y, r] : std::vector<std::tuple<double, double, double>>{{24, 28, 15}, {13, 31, 10}, {35, 31, 10}, {24, 17, 11}, {16, 22, 8}, {32, 22, 8}}) {
      canvas.Disc(x, y, r, LEAF_DARK);
    }
    for (const auto &[x, y, r] : std::vector<std::tuple<double, double, double>>{{21, 24, 9}, {12, 28, 5}, {22, 15, 6}, {31, 21, 5}}) {
      canvas.Disc(x, y, r, LEAF);
    }
    for (int y = 4; y < 44; ++y) {
      for (int x = 4; x < 44; ++x) {
        if (canvas.Get(x, y) == LEAF && Noise(x, y, 21) > 0.82) {
          canvas.Set(x, y, LEAF_LIGHT);
        }
      }
    }
    canvas.Outline(OUTLINE);
    return canvas;
  }

  // Tronco de 32 × 32, lo único del árbol que choca.
  Canvas Trunk() {
    Canvas canvas(32, 32);
    canvas.Ellipse(16, 28, 12, 3.5, SHADOW, true);
    canvas.Rect(12, 2, 8, 25, BARK);
    canvas.Rect(12, 2, 2, 25, BARK_LIGHT);
    canvas.Rect(18, 2, 2, 25, BARK_DARK);
    for (const auto &[x0, x1] : std::vector<std::pair<int, int>>{{11, 7}, {20, 24}, {14, 12}, {18, 21}}) {
      canvas.Line(x0, 24, x1, 28, BARK_DARK);
      canvas.Line(x0, 25, x1, 29, BARK);
    }
    for (int y = 6; y < 24; y += 5) {
      canvas.Set(15 + (y / 5) % 2, y, BARK_DARK);
    }
    canvas.Outline(OUTLINE);
    return canvas;
  }

  // Copa de 96 × 96 en una capa delante del jugador.
  Canvas Crown() {
    Canvas canvas(96, 96);
    for (const auto &[x, y, r] : std::vector<std::tuple<double, double, double>>{
             {48, 50, 32}, {26, 56, 20}, {70, 56, 20}, {48, 26, 22}, {30, 34, 18}, {66, 34, 18}, {40, 70, 16}, {58, 70, 16}}) {
      canvas.Disc(x, y, r, LEAF_DARK);
    }
    for (const auto &[x, y, r] : std::vector<std::tuple<double, double, double>>{{42, 40, 20}, {28, 48, 11}, {46, 22, 13}, {62, 34, 10}, {34, 62, 9}}) {
      canvas.Disc(x, y, r, LEAF);
    }
    for (int y = 2; y < 94; ++y) {
      for (int x = 2; x < 94; ++x) {
        const Color at = canvas.Get(x, y);
        if (at == LEAF && Noise(x, y, 31) > 0.8) {
          canvas.Set(x, y, LEAF_LIGHT);
        } else if (at == LEAF_DARK && Noise(x, y, 32) > 0.9) {
          canvas.Set(x, y, LEAF);
        }
      }
    }
    canvas.Outline(OUTLINE);
    return canvas;
  }

  // Agua de 64 × 64 que encaja con sus vecinas.
  Canvas Water() {
    Canvas canvas(64, 64);
    const double tau = 2 * std::numbers::pi;
    for (int y = 0; y < 64; ++y) {
      for (int x = 0; x < 64; ++x) {
        const double wave = std::sin(tau * (x / 64.0 * 2 + y / 64.0)) + std::sin(tau * (y / 64.0 * 3 - x / 64.0));
        const double deep = std::sin(tau * (x / 64.0 + y / 64.0 * 2)) * std::cos(tau * (y / 64.0 - x / 64.0 * 2));
        Color color = deep > 0.35 ? WATER_DEEP : WATER;
        if (wave > 1.55 && (x + y) % 3 != 0) {
          color = WATER_LIGHT;
        }
        canvas.Set(x, y, color);
      }
    }
    return canvas;
  }

  // Zarzas de 32 × 32 que devuelven al jugador al inicio.
  Canvas Thorns() {
    Canvas canvas(32, 32);
    canvas.Ellipse(16, 27, 13, 3.5, SHADOW, true);
    const std::vector<std::tuple<int, int, int, int>> stems = {{16, 28, 6, 8}, {16, 28, 26, 9}, {14, 28, 10, 3}, {18, 28, 22, 4}, {16, 28, 16, 5}, {15, 28, 3, 18}, {17, 28, 29, 19}};
    for (const auto &[x0, y0, x1, y1] : stems) {
      canvas.Line(x0, y0, x1, y1, THORN_DARK);
      canvas.Line(x0 + 1, y0, x1 + 1, y1, THORN);
    }
    for (const auto &[x0, y0, x1, y1] : stems) {
      for (int k = 1; k < 4; ++k) {
        const int x = x0 + (x1 - x0) * k / 4;
        const int y = y0 + (y1 - y0) * k / 4;
        canvas.Set(x - 1, y - 1, THORN_TIP);
        canvas.Set(x + 2, y - 1, THORN_TIP);
      }
      canvas.Set(x1, y1 - 1, THORN_TIP);
    }
    canvas.Outline(OUTLINE);
    return canvas;
  }

  // Piedra de 32 × 24 iluminada desde arriba, es un obstáculo.
  Canvas Stone() {
    Canvas canvas(32, 24);
    canvas.Ellipse(16, 20, 14, 3.5, SHADOW, true);
    canvas.Ellipse(16, 12, 13, 9, STONE);
    canvas.Ellipse(12.5, 9, 8, 5, STONE_LIGHT);
    for (int y = 0; y < 24; ++y) {
      for (int x = 0; x < 32; ++x) {
        const double dx = (x + 0.5 - 16) / 13;
        const double dy = (y + 0.5 - 12) / 9;
        if (dx * dx + dy * dy <= 1.0 && dx + dy > 0.7) {
          canvas.Set(x, y, STONE_DARK);
        }
      }
    }
    canvas.Line(17, 6, 20, 10, STONE_DARK);
    canvas.Line(20, 10, 19, 14, STONE_DARK);
    canvas.Outline(OUTLINE);
    return canvas;
  }

  // Dos flores de 16 × 16, rosa y azul, de adorno.
  Canvas Flowers() {
    Canvas canvas(32, 16);
    for (int frame = 0; frame < 2; ++frame) {
      const int ox = frame * 16;
      const Color petal = frame == 0 ? FLOWER_PINK : FLOWER_BLUE;
      canvas.Line(ox + 8, 9, ox + 8, 14, TUFT);
      canvas.Set(ox + 7, 12, TUFT);
      canvas.Set(ox + 9, 11, TUFT);
      for (const auto &[dx, dy] : std::vector<std::pair<int, int>>{{0, -3}, {-3, 0}, {3, 0}, {0, 3}, {-2, -2}, {2, -2}, {-2, 2}, {2, 2}}) {
        canvas.Disc(ox + 8.5 + dx, 6.5 + dy, 1.6, petal);
      }
      canvas.Disc(ox + 8.5, 6.5, 1.6, FLOWER_CENTER);
      canvas.Outline(OUTLINE, ox, 0, 16, 16);
    }
    return canvas;
  }

  // Luciérnaga en cuatro cuadros de 32 × 32 con halo que late.
  Canvas Firefly() {
    Canvas canvas(128, 32);
    const double radius[4] = {9, 11.5, 14, 11.5};
    for (int frame = 0; frame < 4; ++frame) {
      const double cx = frame * 32 + 16;
      canvas.Halo(cx, 16, radius[frame], GLOW, 215);
      canvas.Disc(cx, 16, 3.2, GLOW);
      if (frame % 2 == 1) {
        canvas.Rect(static_cast<int>(cx) - 5, 11, 3, 2, Color(225, 235, 245, 220));
        canvas.Rect(static_cast<int>(cx) + 2, 11, 3, 2, Color(225, 235, 245, 220));
      }
      canvas.Disc(cx, 16, 2, GLOW_CORE);
    }
    return canvas;
  }

  // Jugador con farolillo en cuatro cuadros de 32 × 32.
  Canvas Player() {
    Canvas canvas(128, 32);
    for (int frame = 0; frame < 4; ++frame) {
      const int ox = frame * 32;
      const int bob = frame == 2 ? -1 : 0;
      const int stride = frame == 1 ? 1 : frame == 3 ? -1 : 0;
      canvas.Ellipse(ox + 16, 28.5, 7, 2, SHADOW, true);
      canvas.Rect(ox + 12 + stride, 24, 3, 4, BOOT);
      canvas.Rect(ox + 17 - stride, 24, 3, 4, BOOT);
      for (int y = 14; y < 25; ++y) {
        const int half = 4 + (y - 14) / 3;
        canvas.Rect(ox + 16 - half, y + bob, half * 2, 1, CLOAK);
        canvas.Set(ox + 16 - half, y + bob, CLOAK_LIGHT);
        canvas.Set(ox + 15 + half, y + bob, CLOAK_DARK);
      }
      canvas.Disc(ox + 16, 9.5 + bob, 6, CLOAK_DARK);
      canvas.Disc(ox + 16, 10.5 + bob, 4.2, SKIN);
      canvas.Set(ox + 14, 10 + bob, OUTLINE);
      canvas.Set(ox + 17, 10 + bob, OUTLINE);
      canvas.Line(ox + 22, 15 + bob, ox + 22, 18 + bob, IRON);
      canvas.Rect(ox + 21, 18 + bob, 3, 3, GLOW);
      canvas.Set(ox + 22, 19 + bob, GLOW_CORE);
      canvas.Outline(OUTLINE, ox, 0, 32, 32);
      canvas.Halo(ox + 22.5, 19.5 + bob, 7, GLOW, 110);
    }
    return canvas;
  }

  // Farol de salida de 48 × 64, apagado y encendido.
  Canvas Lantern() {
    Canvas canvas(96, 64);
    for (int frame = 0; frame < 2; ++frame) {
      const int ox = frame * 48;
      canvas.Ellipse(ox + 24, 61, 12, 3, SHADOW, true);
      canvas.Rect(ox + 22, 22, 4, 38, IRON);
      canvas.Rect(ox + 22, 22, 1, 38, IRON_LIGHT);
      canvas.Rect(ox + 18, 57, 12, 4, IRON);
      canvas.Rect(ox + 16, 8, 16, 14, IRON);
      canvas.Rect(ox + 18, 10, 12, 10, frame == 0 ? GLASS_OFF : GLOW);
      if (frame == 0) {
        canvas.Line(ox + 19, 11, ox + 21, 11, Color(90, 100, 124));
      } else {
        canvas.Rect(ox + 21, 12, 6, 6, GLOW_CORE);
      }
      canvas.Line(ox + 24, 10, ox + 24, 19, IRON);
      for (int k = 0; k < 4; ++k) {
        canvas.Rect(ox + 18 + k, 7 - k, 12 - k * 2, 1, IRON);
      }
      canvas.Rect(ox + 23, 2, 2, 2, IRON_LIGHT);
      canvas.Outline(OUTLINE, ox, 0, 48, 64);
      if (frame == 1) {
        canvas.Halo(ox + 24, 15, 22, GLOW, 120);
      }
    }
    return canvas;
  }

  struct Art {
    const char *file;
    std::function<Canvas()> draw;
  };

  const std::vector<Art> ART = {
      {"Jardin.png", Garden}, {"Sendero.png", Path}, {"Arbusto.png", Bush}, {"Tronco.png", Trunk}, {"Copa.png", Crown}, {"Agua.png", Water},
      {"Espinas.png", Thorns}, {"Piedra.png", Stone}, {"Flores.png", Flowers}, {"Luciernaga.png", Firefly}, {"Jugador.png", Player}, {"Farol.png", Lantern},
  };

  // Mismo tamaño y mismos canales en cada píxel.
  bool SamePixels(const sf::Image &a, const sf::Image &b) {
    if (a.getSize() != b.getSize()) {
      return false;
    }
    const std::size_t bytes = static_cast<std::size_t>(a.getSize().x) * a.getSize().y * 4;
    return std::equal(a.getPixelsPtr(), a.getPixelsPtr() + bytes, b.getPixelsPtr());
  }
} // namespace

int main(int argc, char **argv) {
  bool check = false;
  fs::path root = fs::current_path();
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--check") {
      check = true;
    } else if (arg == "--root" && i + 1 < argc) {
      root = argv[++i];
    } else {
      std::fprintf(stderr, "usage: luciernagas_art [--check] [--root <project root>]\n");
      return 1;
    }
  }
  const fs::path folder = root / "Content" / "Textures" / "Luciernagas";
  int differences = 0;
  for (const Art &art : ART) {
    const Canvas canvas = art.draw();
    const fs::path file = folder / art.file;
    if (check) {
      sf::Image saved;
      if (!saved.loadFromFile(file) || !SamePixels(saved, canvas.Image())) {
        std::printf("%s: differs from what the drawing rules produce\n", art.file);
        ++differences;
      }
      continue;
    }
    fs::create_directories(folder);
    if (!canvas.Image().saveToFile(file)) {
      std::fprintf(stderr, "%s: could not be written\n", file.string().c_str());
      return 1;
    }
    std::printf("%s: %d x %d\n", art.file, canvas.Width(), canvas.Height());
  }
  if (check) {
    std::printf("%zu textures checked, %d differ\n", ART.size(), differences);
  }
  return differences == 0 ? 0 : 1;
}
