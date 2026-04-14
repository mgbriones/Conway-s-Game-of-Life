

![alt text](game_of_life.jpeg)
# 🧬 Conway's Game of Life - C++20 Optimized

Este proyecto es una implementación de alto rendimiento del **Juego de la Vida de Conway**, refactorizada bajo los estándares de **C++20**. El enfoque principal fue la **eficiencia mecánica** (cache locality), la reducción de asignaciones dinámicas en el bucle principal y el uso de abstracciones modernas.

## 🧠 ¿Cómo funciona el Juego de la Vida?
El Juego de la Vida es un autómata celular diseñado por el matemático John Conway en 1970. Se define como un "juego de cero jugadores", lo que significa que su evolución está determinada por su estado inicial y no requiere intervención posterior.

### Las Reglas de Oro
La simulación ocurre en una rejilla bidimensional de celdas cuadradas, donde cada celda tiene dos estados posibles: viva o muerta. En cada paso de tiempo (generación), se aplican simultáneamente las siguientes reglas a cada celda basándose en sus 8 vecinos adyacentes:

1. Soledad: Una celda viva con menos de 2 vecinos vivos muere.

2. Supervivencia: Una celda viva con 2 o 3 vecinos vivos sigue viva en la próxima generación.

3. Sobrepoblación: Una celda viva con más de 3 vecinos vivos muere.

4. Reproducción: Una celda muerta con exactamente 3 vecinos vivos "nace" (pasa a estar viva).

## 🚀 ¿Qué se hizo? (Ingeniería de Software)

A diferencia de una implementación académica tradicional, este motor utiliza técnicas avanzadas para maximizar el uso del hardware:

* **Flat Memory Layout:** Se reemplazó el típico `std::vector<std::vector<int>>` por un vector plano (`std::vector<uint8_t>`). Esto garantiza que todas las celdas estén contiguas en la memoria RAM, optimizando los saltos de caché del CPU.
* **Zero-Allocation Evolution:** Implementamos un sistema de **Double Buffering**. El `MotorConway` reserva memoria una sola vez al inicio; durante la evolución, solo intercambia datos entre el tablero actual y un buffer pre-asignado, eliminando la latencia del gestor de memoria.
* **C++20 Abstractions:**
    * `std::span`: Para pasar vistas de los datos sin realizar copias.
    * `std::format`: Para un manejo de strings más eficiente y limpio.
    * `concepts`: Para asegurar la integridad de la interfaz de renderizado.
* **Flicker-Free Rendering:** El renderizador acumula el estado del tablero en un buffer de texto (`std::string::reserve`) antes de imprimirlo de un solo golpe, minimizando el parpadeo visual típico de la terminal.

---

## 📊 Análisis de Eficiencia y Memoria

### Complejidad Temporal
* **Evolución:** $O(F \times C)$ por generación, donde $F$ son filas y $C$ columnas. Al ser una matriz plana, el acceso es $O(1)$ con aritmética de punteros simple.
* **Renderizado:** $O(F \times C)$, optimizado mediante el pre-posicionamiento del cursor ANSI.

### Complejidad Espacial
* **Memoria Estática/Heap:** Utilizamos exactamente $2 \times (F \times C)$ bytes para los estados de las celdas. 
* **Optimización de tipos:** Al usar `uint8_t` en lugar de `int`, reducimos el consumo de memoria en un **75%** (de 4 bytes a 1 byte por celda), permitiendo que tableros más grandes quepan íntegramente en la caché L2/L3 del procesador.

---

## ⚠️ Problemas Conocidos y Limitaciones

1.  **Dependencia de Terminal:** El uso de secuencias de escape ANSI requiere una terminal moderna (Linux, macOS o Windows Terminal). En el CMD antiguo de Windows, los colores podrían no renderizarse correctamente.
2.  **Límite de Pantalla:** Si el número de filas/columnas excede el tamaño físico de la ventana de la terminal, el renderizado se romperá visualmente.
3.  **Monohilo:** Actualmente, la evolución ocurre en un solo núcleo. Para tableros masivos (ej. 10,000x10,000), se beneficiaría de una paralelización con `std::execution::par`.

---

## 🛠 Cómo correr el proyecto

### Prerrequisitos
* Un compilador compatible con **C++20** (GCC 11+, Clang 13+ o MSVC 2019 16.10+).

### Compilación (Consola)
Para compilar con **Clang**:

```bash
g++ -std=c++20 main.cpp -o game_of_life
```

### Ejecución
```bash
./game_of_life
```

Una vez iniciado, el programa solicitará las dimensiones del tablero y la cantidad de generaciones que deseas simular.

---

> **Nota del desarrollador:** Este proyecto no solo resuelve el autómata celular de Conway, sino que sirve como plantilla para entender cómo la estructura de los datos afecta directamente el rendimiento en sistemas de tiempo real.
