# Chloe's Racing Game 🏎️

A custom-built arcade racing simulation that challenges players to master high-speed driving across two distinct gameplay modes. Serving as a technical showcase, the game features a fully realized, pseudo-3D perspective projection engine inspired by 16-bit arcade classics.

![Main Menu](Resources/images/readme_main.png)

## 🏁 Features

* **Two Distinct Game Modes**: 
  * **Practice Mode (2D)**: A top-down training ground with a dynamic tracking camera and precise pixel-perfect collision detection.
  
    ![Practice Mode](Resources/images/readme_practice.png)
  * **Racing Mode (3D)**: An intense pseudo-3D simulation featuring a 5,000-segment track that physically warps toward the camera using mathematical perspective scaling.
  
    ![Racing Mode](Resources/images/readme_racing.png)
* **Realistic Drifting Physics**: Take corners at high speeds to trigger centrifugal momentum, pushing the car into lateral drifts that require counter-steering to recover traction.
* **Dynamic Hazards & AI**: Dodge 50 randomly generated obstacles and a grid of slow-moving AI enemy vehicles.
  
  ![Hazards and Obstacles](Resources/images/readme_obstacles.png)
* **Score & Progression**: Swerve to collect hundreds of gold coins scattered across the asphalt to increase your score while tracking your live ranking on the dynamic GPS minimap overlay.
* **Multi-Layered Parallax Background**: Experience a profound sense of depth with a sky, mountain, and hill background that scrolls seamlessly in response to your steering input.
* **State Serialization (Save/Load)**: Pause the action at any time to permanently save the exact state of the 3D world (coordinates, coins, active enemies, lives) to a JSON file and resume your race flawlessly at a later time.

## 🛠️ Under the Hood (Technical Mechanics)

* **Pseudo-3D Perspective Mathematics**: The 3D racing mode abandons traditional Z-buffer rendering for a mathematical projection algorithm. Every frame, the engine loops through thousands of `Line` structs, calculates the depth delta between the camera and the segment (`z_diff`), and applies a perspective divide (`scale = 0.84 / z_diff`) to map absolute 3D world coordinates into scaled 2D screen coordinates (`X, Y, W`).
* **The Painter's Algorithm & Curvature**: Track corners are generated procedurally by accumulating curvature inputs into an X-axis offset. The track is then rendered strictly back-to-front using low-level trapezoidal quadrilateral drawing to ensure perfectly overlapping asphalt and rumble strips.
* **Centrifugal Physics & Lerp Friction**: Drifting physics are mathematically simulated by calculating the angular difference between the road's true compass heading and the car's steering angle. This angle difference is multiplied by velocity to push the car laterally. To prevent endless spinning, the steering angle is continuously pulled back to center using linear interpolation (lerping), simulating tire friction.
* **Dynamic Memory Management**: Standard vectors (`std::vector`) were bypassed entirely in favor of a custom, generic `dynamic_array<T>` template class that manually handles heap memory allocation, capacity resizing, and element destruction for the track and entity data.
* **JSON State Serialization**: Game state persistence is achieved through dynamic JSON serialization. The application dynamically constructs and parses nested JSON trees encompassing primitive variables (coordinates, timers) and array entities (100+ coins, obstacles, enemy cars), allowing flawless saving and loading of the simulation state.
* **Dynamic Camera Viewport**: The 2D Practice Mode implements a framerate-independent camera that renders the entire world to an invisible, off-screen bitmap buffer. It then calculates a target offset vector clamped to the boundaries of the map and renders a zoomed viewport of the buffer directly to the player's screen.
* **Algorithmic GPS Minimap**: The top-down HUD minimap is not a static image. It is mathematically plotted during initialization by iterating through the 5,000 track segments, applying sine/cosine to the global angle, and strictly scaling the resulting point cloud into a 150x150 pixel overlay.

### 📐 System Architecture (UML)

The project utilizes strong object-oriented encapsulation, cleanly separating Game State Management, UI/HUD, 3D Entity Logic, and Camera Systems.

![UML Architecture Diagram](uml_diagram.png)

## 🎮 Controls

### Main Menu
* **P** - Play Practice Mode (2D)
* **R** - Play Racing Mode (3D)
* **C** - Continue Saved Game
* **ESC** - Quit

### Gameplay
* **W** - Accelerate
* **S** - Brake
* **A** - Steer Left
* **D** - Steer Right
* **Z / X** - Zoom In / Zoom Out (Practice Mode only)
* **ESC** - Pause, Save Game, and Return to Main Menu

## 🚀 Build and Run Instructions

This project relies on the **SplashKit** library. Ensure you have the SplashKit toolchain and a compatible C++ compiler (Clang/GCC) installed.

1. **Navigate to the Source Directory**: Open your terminal or command prompt and navigate to the project folder.
2. **Compile the Project**: 
   Compile the source code using the SplashKit wrapper.
   ```bash
   clang++ racing-game.cpp -o racing -l splashkit -Wall
   ```
3. **Run the Executable**:
    ```bash
    ./racing
    ```

## 🧪 Running Unit Tests

The game includes a comprehensive suite of unit tests built using the **Catch2** framework, validating the core math, state, and perspective projection logic.

1. **Compile the Tests**:
   Compile the test file alongside the Catch2 amalgamated source.
   ```bash
   clang++ racing-game-test.cpp catch_amalgamated.cpp -o test -l splashkit -Wall
   ```
2. **Run the Test Suite**:
   Execute the compiled test binary.
   ```bash
   ./test
   ```
