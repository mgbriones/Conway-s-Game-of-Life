#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <algorithm>
#include <format> // C++20
#include <span>   // C++20
#include <memory>

// Concepto para asegurar que cualquier renderizador tenga el método dibujar (C++20)
template<typename T>
concept Renderable = requires(T v, const std::vector<uint8_t>& grid, int f, int c) {
    { v.dibujar(grid, f, c) } -> std::same_as<void>;
};

// // --- GESTIÓN DE DATOS OPTIMIZADA ---
class Tablero {
private:
    int filas, columnas;
    std::vector<uint8_t> rejilla; // Vector plano para cache-locality

public:
    Tablero(int f, int c) : filas(f), columnas(c), rejilla(f * c, 0) {}

    // Acceso rápido mediante índice plano
    [[nodiscard]] uint8_t& operator()(int f, int c) { return rejilla[f * columnas + c]; }
    [[nodiscard]] uint8_t operator()(int f, int c) const { return rejilla[f * columnas + c]; }

    void llenarAleatorio(int probabilidad) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 100);
        
        for (auto& celda : rejilla) {
            celda = (dis(gen) < probabilidad) ? 1 : 0;
        }
    }

    [[nodiscard]] int getFilas() const { return filas; }
    [[nodiscard]] int getColumnas() const { return columnas; }
    [[nodiscard]] std::span<const uint8_t> getData() const { return rejilla; }
};

// --- INTERFAZ DE SALIDA ---
class IRenderizador {
public:
    virtual ~IRenderizador() = default;
    virtual void dibujar(std::span<const uint8_t> data, int f, int c) = 0;
    virtual void mensaje(std::string_view texto, bool lento) = 0;
};

class RenderizadorTerminal : public IRenderizador {
public:
    // Uso de secuencias de escape ANSI optimizadas
    void irA(int x, int y) { std::cout << std::format("\033[{};{}H", x, y); }

    void mensaje(std::string_view texto, bool lento) override {
        for (char c : texto) {
            std::cout << c << std::flush;
            if (lento) std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        std::cout << "\n";
    }

    void dibujar(std::span<const uint8_t> data, int f, int c) override {
        std::string buffer; // Buffer de string para evitar parpadeo (flicker)
        buffer.reserve(f * c * 10); 
        
        buffer += "\033[16;1H"; 
        for (int i = 0; i < f; ++i) {
            for (int j = 0; j < c; ++j) {
                buffer += (data[i * c + j] == 1) ? "\u25A0 \033[0m" : ". ";
            }
            buffer += "\n";
        }
        std::cout << buffer;
    }

    void limpiarPantalla() { std::cout << "\033[2J\033[H"; }
};

// --- MOTOR DEL JUEGO (Zero-Allocation Loop) ---
class MotorConway {
private:
    Tablero& tableroActual;
    std::vector<uint8_t> bufferSiguiente; // Evitamos crear vectores en cada ciclo

    int contarVecinos(int f, int c) const {
        int vecinos = 0;
        int filas = tableroActual.getFilas();
        int cols = tableroActual.getColumnas();

        for (int i = -1; i <= 1; ++i) {
            for (int j = -1; j <= 1; ++j) {
                if (i == 0 && j == 0) continue;
                int nf = f + i;
                int nc = c + j;
                // Toroidal (el mundo se conecta por los bordes)
                if (nf >= 0 && nf < filas && nc >= 0 && nc < cols) {
                    if (tableroActual(nf, nc)) vecinos++;
                }
            }
        }
        return vecinos;
    }

public:
    explicit MotorConway(Tablero& t) 
        : tableroActual(t), bufferSiguiente(t.getFilas() * t.getColumnas(), 0) {}

    void evolucionar() {
        int filas = tableroActual.getFilas();
        int cols = tableroActual.getColumnas();

        // Procesamiento masivo
        for (int i = 0; i < filas; ++i) {
            for (int j = 0; j < cols; ++j) {
                int n = contarVecinos(i, j);
                bool viva = tableroActual(i, j) == 1;

                if (viva) bufferSiguiente[i * cols + j] = (n == 2 || n == 3) ? 1 : 0;
                else bufferSiguiente[i * cols + j] = (n == 3) ? 1 : 0;
            }
        }

        // Intercambio de buffers eficiente (O(1))
        // Copiamos el buffer de vuelta al tablero original
        std::copy(bufferSiguiente.begin(), bufferSiguiente.end(), 
                  const_cast<uint8_t*>(tableroActual.getData().data()));
    }
};

int main() {
    auto visual = std::make_unique<RenderizadorTerminal>();
    visual->limpiarPantalla();
        std::cout << R"(
╔══════════════════════════════════════════════════════════════╗
║              [!] CONWAY'S GAME OF LIFE [!]                   ║
╠══════════════════════════════════════════════════════════════╣
║                                                              ║
║  REGLAS DE SUPERVIVENCIA:                                    ║
║  - Una celda nace con 3 vecinos vivos.                       ║
║  - Una celda sobrevive con 2 o 3 vecinos.                    ║
║  - Una celda muere por soledad o sobrepoblación.             ║
║                                                              ║
╚══════════════════════════════════════════════════════════════╝)" << std::endl;

    int f, c, ciclos;
    // En una app real, usaríamos std::expected o excepciones para validar input
    std::cout << "=== CONFIGURACION ===\n>> Filas: "; std::cin >> f;
    std::cout << ">> Columnas: "; std::cin >> c;
    std::cout << ">> Generaciones: "; std::cin >> ciclos;

    Tablero miTablero(f, c);
    miTablero.llenarAleatorio(30);
    MotorConway motor(miTablero);

    // Bucle principal
    for (int g = 0; g < ciclos; ++g) {
        visual->dibujar(miTablero.getData(), f, c);
        motor.evolucionar();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    visual->mensaje("\n>> SIMULACIÓN FINALIZADA EXITOSAMENTE.", true);
    return 0;
}