#include "catch_amalgamated.hpp"

#define TEST_MODE // Tells racing-game.cpp NOT to compile its main() function
#include "racing-game.cpp"

// ----------------------------------------------------------------------------
// Test Cases for GameTimer
// ----------------------------------------------------------------------------
TEST_CASE("GameTimer correctly calculates minutes, seconds, and time string", "[GameTimer]")
{
    GameTimer timer;
    
    // Initial state
    REQUIRE(timer.frames == 0);
    REQUIRE(timer.get_minutes() == 0);
    REQUIRE(timer.get_seconds() == 0);
    REQUIRE(timer.get_time_string() == "0m 0s");

    // Simulate 60 frames (1 second)
    for (int i = 0; i < 60; i++) {
        timer.tick();
    }
    REQUIRE(timer.frames == 60);
    REQUIRE(timer.get_minutes() == 0);
    REQUIRE(timer.get_seconds() == 1);
    REQUIRE(timer.get_time_string() == "0m 1s");

    // Simulate another 59 * 60 frames (Total 60 seconds = 1 minute)
    for (int i = 0; i < 3540; i++) {
        timer.tick();
    }
    REQUIRE(timer.frames == 3600);
    REQUIRE(timer.get_minutes() == 1);
    REQUIRE(timer.get_seconds() == 0);
    REQUIRE(timer.get_time_string() == "1m 0s");
    
    // Simulate another 90 frames (1.5 seconds)
    for (int i = 0; i < 90; i++) {
        timer.tick();
    }
    REQUIRE(timer.frames == 3690);
    REQUIRE(timer.get_minutes() == 1);
    REQUIRE(timer.get_seconds() == 1);
    REQUIRE(timer.get_time_string() == "1m 1s");
}

// ----------------------------------------------------------------------------
// Test Cases for Line Projection Math
// ----------------------------------------------------------------------------
TEST_CASE("Line::project accurately calculates 2D screen coordinates from 3D world", "[Line]")
{
    Line line;
    line.x = 0;
    line.y = 0;
    line.z = 200; // The line is 200 units away from the starting line (Z=0)
    
    // Assume camera is at origin (0,0,0) or a specific depth
    float camX = 0;
    float camY = 1500; // Camera height in 3D space
    float camZ = 0;
    
    line.project(camX, camY, camZ);
    
    // 1. Scale (Depth/Shrinking): distance is 200. scale = FOV / distance.
    float expected_scale = 0.84f / 200.0f;
    
    // 2. X (Horizontal): both track and camera are at x=0, mapping to screen center.
    float expected_X = 640.0f; 
    
    // 3. Y (Vertical): camera is at y=1500; height difference * scale shifts vertical pixel.
    float expected_Y = (1.0f - expected_scale * (0.0f - 1500.0f)) * 360.0f; // 360 = SCREEN_HEIGHT / 2
    
    // 4. Width: base 3D width is 6000. It shrinks visually based on the scale.
    float expected_W = expected_scale * 6000.0f * 640.0f; // 640 = half screen width
    
    // Catch2 Approx is used to compare floating point numbers safely
    REQUIRE(line.scale == Catch::Approx(expected_scale));
    REQUIRE(line.X == Catch::Approx(expected_X));
    REQUIRE(line.Y == Catch::Approx(expected_Y));
    REQUIRE(line.W == Catch::Approx(expected_W));
    
    SECTION("Camera drives past the segment") {
        camZ = 205; // Camera is now driving 5 units past the line
        line.project(camX, camY, camZ);
        
        // Boundary Edge-Case: Prevents divide-by-zero or drawing backwards.
        // Distance is safely clamped to a minimum of 0.1.
        float clamped_scale = 0.84f / 0.1f;
        REQUIRE(line.scale == Catch::Approx(clamped_scale));
    }
}



// ----------------------------------------------------------------------------
// Test Cases for Car Physics (2D)
// ----------------------------------------------------------------------------
TEST_CASE("Car 2D Physics and boundaries", "[Car]")
{
    // Important: Testing the Car class triggers load_bitmap in its constructor. 
    // SplashKit allows loading bitmaps without an open window as long as the file exists.
    Car car;
    
    SECTION("Default constructor initialises correctly") {
        REQUIRE(car.x == 800);
        REQUIRE(car.y == 530);
        REQUIRE(car.angle == 180);
        REQUIRE(car.throttle_on == false);
        REQUIRE(car.brake_on == false);
        REQUIRE(car.steer_left == false);
        REQUIRE(car.steer_right == false);
    }

    SECTION("Steering modifies angle") {
        car.steer_left = true;
        car.update(); // steer_left reduces angle by 1.5
        REQUIRE(car.angle == Catch::Approx(178.5));
        
        car.steer_left = false;
        car.steer_right = true;
        car.update(); // steer_right increases angle by 1.5
        car.update();
        REQUIRE(car.angle == Catch::Approx(181.5));
    }

    SECTION("Throttle modifies position based on angle") {
        car.angle = 0; // Pointing right (0 degrees)
        float start_x = car.x;
        float start_y = car.y;
        
        car.throttle_on = true; // Speed becomes 3.5
        car.update();
        
        // cos(0) = 1, sin(0) = 0
        REQUIRE(car.x == Catch::Approx(start_x + 3.5));
        REQUIRE(car.y == Catch::Approx(start_y));
    }
    
    SECTION("Braking modifies position backwards") {
        car.angle = 90; // Pointing down (90 degrees)
        float start_x = car.x;
        float start_y = car.y;
        
        car.brake_on = true; // Speed becomes -2.0
        car.update();
        
        // cos(90) = 0, sin(90) = 1
        REQUIRE(car.x == Catch::Approx(start_x));
        REQUIRE(car.y == Catch::Approx(start_y - 2.0));
    }
}

// ----------------------------------------------------------------------------
// Test Cases for PlayerStatus defaults
// ----------------------------------------------------------------------------
TEST_CASE("PlayerStatus default initialization and logic tracking", "[PlayerStatus]")
{
    PlayerStatus status;
    
    SECTION("Default values are set correctly") {
        REQUIRE(status.lives == 3);
        REQUIRE(status.was_on_grass == false);
    }
}
