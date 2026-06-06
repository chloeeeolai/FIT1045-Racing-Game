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

## 🛠️ Technical Highlights

* **Custom Memory Management**: Uses a custom-built, generic `dynamic_array<T>` template class to manage heap memory allocation for the 5,000 track segments without relying on standard library vectors.
* **Pseudo-3D Projection**: Mathematical rendering loop utilizing the Painter's Algorithm and field-of-view scaling to draw 2D quadrilaterals that simulate a 3D environment.
* **Object-Oriented Architecture**: Cleanly separates Game State Management, UI/HUD, 3D Entity Logic, and Camera Systems.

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
