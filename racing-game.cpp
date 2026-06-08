#include "splashkit.h"
#include "utilities.h"
#include "dynamic-array.h"
#include <fstream>
#include <vector>

const int SCREEN_WIDTH = 1280;
const int SCREEN_HEIGHT = 720;
const float PI = 3.14159265;
const float DEG2RAD = PI / 180;
const int start_x = 800;
const int start_y = 530;

/**
 * Represents the current global state of the application.
 * Controls whether the player is in the main menu, 2D practice mode, or 3D racing mode.
 */
enum game_state
{
    MAIN_MENU,
    PRACTICE_MODE,
    RACING_MODE
};

/**
 * Represents the player's vehicle in the 2D Practice Mode.
 * Handles Cartesian physics, steering logic, rendering, and boundary clamping.
 */
class Car
{
public:
    bitmap sprite_car; // car bitmap image
    float x;
    float y;
    float angle; // degrees; 0 = right, 90 = down, 180 = left, 270 = up

    float move_speed;
    float reverse_speed;
    float turn_rate; // how many degrees the car rotates per second while holding A and D

    bool throttle_on;
    bool brake_on;
    bool steer_left;
    bool steer_right;

    /**
     * Constructor for the Car class.
     * Initializes the car at the starting position facing left (180 degrees).
     */
    Car()
    {
        x = start_x;
        y = start_y;
        angle = 180;
        // move_speed = 220;
        // reverse_speed = 110;
        // turn_rate = 90;
        throttle_on = false;
        brake_on = false;
        steer_left = false;
        steer_right = false;
        sprite_car = load_bitmap("car", "racing_car_new.png");
    }

    /**
     * Handles player input for the car controls.
     * Checks for acceleration (W), braking (S), and steering (A/D).
     */
    void handle_input()
    {
        throttle_on = key_down(W_KEY);
        brake_on = key_down(S_KEY);
        steer_left = key_down(A_KEY);
        steer_right = key_down(D_KEY);
    }

    /**
     * Updates the car's physics and position based on the current input state.
     * Handles steering, speed calculation, and clamps the car within the screen bounds.
     */
    void update()
    {
        if (steer_left)
        {
            angle -= 1.5; // degrees per frame
        }
        if (steer_right)
        {
            angle += 1.5; // degrees per frame
        }
        float rad = angle * DEG2RAD;

        float speed = 0;
        if (throttle_on)
        {
            speed = 3.5; // pixels per frame
        }
        if (brake_on)
        {
            speed = -2; // pixels per frame
        }

        x += std::cos(rad) * speed; // how much to move in x (cos(0)=1;cos(180)=-1, gives the correct proportion for any angle)
        y += std::sin(rad) * speed; // how much to move in y (sin(90)=1, sin(270)=-1)

        if (x < 0)
        {
            x = 0 + bitmap_width(sprite_car) / 6;
        }
        if (x > SCREEN_WIDTH)
        {
            x = SCREEN_WIDTH - bitmap_width(sprite_car) / 6;
        }
        if (y < 0)
        {
            y = 0 + bitmap_width(sprite_car) / 6;
        }
        if (y > SCREEN_HEIGHT)
        {
            y = SCREEN_HEIGHT - bitmap_height(sprite_car) / 6;
        }
    }

    /**
     * Draws the car sprite onto a given bitmap buffer.
     * 
     * @param map The bitmap buffer to draw the car onto.
     */
    void draw(bitmap map)
    {
        draw_bitmap_on_bitmap(map, sprite_car, x, y, option_rotate_bmp(angle));
    }
};

/**
 * Manages the player's health and track collisions for the 2D Practice Mode.
 * Tracks remaining lives and evaluates pixel-perfect collisions against the track mask.
 */
class PlayerStatus
{
public:
    int lives;
    bool was_on_grass;

    /**
     * Constructor for PlayerStatus.
     * Initializes the player with 3 lives.
     */
    PlayerStatus()
    {
        lives = 3;
        was_on_grass = false;
    }

    /**
     * Updates the player's status based on their position on the track.
     * Checks for collisions with the grass and reduces lives if necessary.
     * 
     * @param track_mask The collision mask bitmap for the track.
     * @param center_x The x coordinate of the car's center.
     * @param center_y The y coordinate of the car's center.
     */
    void update(bitmap track_mask, double center_x, double center_y)
    {
        bool is_on_grass = bitmap_point_collision(track_mask, 0, 0, center_x, center_y);
        if (is_on_grass && !was_on_grass)
        {
            if (lives > 0)
            {
                lives--;
            }
        }
        was_on_grass = is_on_grass;
    }

    /**
     * Draws the Heads-Up Display (HUD) including remaining lives and instructions.
     * Displays the game over screen if lives run out.
     */
    void draw_hud()
    {
        fill_rectangle(COLOR_DARK_RED, 10, 10, 160, 30);
        draw_text("LIVES: " + std::to_string(lives), COLOR_WHITE, "PressStart2P-Regular.ttf", 12, 20, 20);
        draw_text("Press 'Z' to zoom; Press 'X' to view the full map", COLOR_WHITE, "PressStart2P-Regular.ttf", 8, 20, 700);

        if (lives <= 0)
        {
            fill_rectangle(COLOR_BLACK, SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2 + -50, 350, 100);
            draw_text("GAME OVER!", COLOR_RED, "PressStart2P-Regular.ttf", 30, SCREEN_WIDTH / 2 - 115, SCREEN_HEIGHT / 2 - 15);
            draw_text("Press ESC to exit", COLOR_GREEN, "PressStart2P-Regular.ttf", 10, SCREEN_WIDTH / 2 - 80, SCREEN_HEIGHT / 2 + 25);
        }
    }
};

/**
 * A dynamic 2D camera system for Practice Mode.
 * Responsible for rendering an off-screen buffer to the main display,
 * handling zoom factors, and calculating boundary-clamped viewport offsets.
 */
class Camera
{
public:
    double zoom_factor;

    /**
     * Constructor for Camera.
     * Initializes the camera with a default zoom factor of 1.0 (no zoom).
     */
    Camera()
    {
        zoom_factor = 1.0;
    }

    /**
     * Handles input to toggle the camera zoom level.
     * Z zooms in (2.0x), X zooms out (1.0x).
     */
    void handle_input()
    {
        if (key_typed(Z_KEY))
        {
            zoom_factor = 2.0;
        }
        if (key_typed(X_KEY))
        {
            zoom_factor = 1.0;
        }
    }

    /**
     * Draws the off-screen buffer to the main window, applying zoom and centering if active.
     * 
     * @param buffer The off-screen bitmap containing the rendered game world.
     * @param focus_x The x coordinate to focus the camera on.
     * @param focus_y The y coordinate to focus the camera on.
     */
    void draw_to_screen(bitmap buffer, double focus_x, double focus_y)
    {
        if (zoom_factor == 1.0)
        {
            draw_bitmap(buffer, 0, 0); // Normal view
        }
        else // Zoomed view: calculate the shifted position so the focus stays centered
        {
            // This calculated the coordinates of the car at the zoomed-in image
            // (center of the screen) + (how far left/right the car is from the center * zoom factor (map_stretched))
            double scaled_x = (SCREEN_WIDTH / 2) + (focus_x - (SCREEN_WIDTH / 2)) * zoom_factor;
            double scaled_y = (SCREEN_HEIGHT / 2) + (focus_y - (SCREEN_HEIGHT / 2)) * zoom_factor;

            // Shift the entire map so the car is forced into the center of the window
            // This calculated how many pixels the map needs to slide left/right
            // (center of the screen) - (coordinates of car)
            double offset_x = (SCREEN_WIDTH / 2) - scaled_x;
            double offset_y = (SCREEN_HEIGHT / 2) - scaled_y;

            // Clamped the camera so it stops moving at the map borders
            // (half of the width of the zoomed map) - (half of width of the screen) = maximum sliding distance
            double max_offset_x = ((SCREEN_WIDTH * zoom_factor) / 2.0) - (SCREEN_WIDTH / 2);
            double min_offset_x = -max_offset_x;

            double max_offset_y = ((SCREEN_HEIGHT * zoom_factor) / 2.0) - (SCREEN_HEIGHT / 2);
            double min_offset_y = -max_offset_y;

            if (offset_x > max_offset_x)
            {
                offset_x = max_offset_x;
            }
            if (offset_x < min_offset_x)
            {
                offset_x = min_offset_x;
            }

            if (offset_y > max_offset_y)
            {
                offset_y = max_offset_y;
            }
            if (offset_y < min_offset_y)
            {
                offset_y = min_offset_y;
            }

            draw_bitmap(buffer, offset_x, offset_y, option_scale_bmp(zoom_factor, zoom_factor));
        }
    }
};

/**
 * A frame-based timer utility used to track elapsed game time.
 * Converts frame counts (at 60 FPS) into readable minutes and seconds.
 */
struct GameTimer
{
    int frames = 0;
    /**
     * Advances the timer by one frame.
     * Should be called every frame while the game is active.
     */
    void tick()
    {
        frames++; // Call this every frame
    }
    /**
     * Calculates the elapsed minutes based on the total frames at 60 FPS.
     * 
     * @return The number of elapsed minutes.
     */
    int get_minutes()
    {
        return (frames / 60) / 60;
    }
    /**
     * Calculates the elapsed seconds based on the total frames at 60 FPS.
     * 
     * @return The number of elapsed seconds (0-59).
     */
    int get_seconds()
    {
        return (frames / 60) % 60;
    }
    
    /**
     * Formats the elapsed time as a readable string.
     * 
     * @return The formatted time string (e.g., "1m 30s").
     */
    std::string get_time_string()
    {
        return std::to_string(get_minutes()) + "m " + std::to_string(get_seconds()) + "s";
    }
};

/**
 * Encapsulates the entire 2D Top-Down Practice Mode.
 * Manages the player's car, the camera viewport, off-screen rendering buffers,
 * and mask-based collision logic.
 */
class PracticeGame
{
public:
    Car *player_car;
    PlayerStatus status;
    Camera game_camera;
    bitmap background;
    bitmap track_mask;
    bitmap buffer;

    double center_x;
    double center_y;

    /**
     * Constructor for PracticeGame.
     * Initializes the player's car, loads the track background and collision mask, and creates an off-screen buffer.
     */
    PracticeGame()
    {
        player_car = new Car();
        background = load_bitmap("racing", "racing_background.png");
        track_mask = load_bitmap("track_mask", "track_mask.png");      // Grass is solid, track is transparent
        buffer = create_bitmap("buffer", SCREEN_WIDTH, SCREEN_HEIGHT); // Create an off-screen buffer to draw the game before zooming
    }

    /**
     * Destructor for PracticeGame.
     * Frees the off-screen buffer and deletes the player's car.
     */
    ~PracticeGame()
    {
        free_bitmap(buffer);
        delete player_car;
    }

    /**
     * Handles input for both the camera and the player's car in Practice Mode.
     */
    void handle_input()
    {
        game_camera.handle_input();
        player_car->handle_input();
    }

    /**
     * Updates the game state for Practice Mode.
     * Updates car physics, calculates the car's center, and checks for grass collisions.
     */
    void update()
    {
        player_car->update();
        // Top-left corner + width of car/2 = center of car
        center_x = player_car->x + bitmap_width(player_car->sprite_car) / 2;
        center_y = player_car->y + bitmap_height(player_car->sprite_car) / 2;
        // Check if the car touches the grass
        status.update(track_mask, center_x, center_y);
    }

    /**
     * Renders the Practice Mode game.
     * Draws the background and car to an off-screen buffer, then renders the buffer to the screen with camera zoom.
     */
    void draw()
    {
        // Clear the off-screen buffer
        clear_bitmap(buffer, COLOR_WHITE);

        // Draw everything to the off-screen buffer first
        draw_bitmap_on_bitmap(buffer, background, 0, 0);
        player_car->draw(buffer);

        clear_screen(COLOR_BLACK);
        game_camera.draw_to_screen(buffer, center_x, center_y);
        // Draw header
        status.draw_hud();
    }
};

// RACING MODE
/**
 * Represents a single horizontal segment of the 3D track.
 * Stores absolute 3D world coordinates and calculates the perspective 
 * projection to map those coordinates onto the 2D screen.
 */
struct Line
{
    float x, y, z; // 3D world coordinates of road(x: how left/right the road is in 3D; y: always 0 (flat road); z: the depth (how far down the road))
    float X, Y, W; // 2D screen coordinates (X: exact horizontal pixel coordinate; Y: exact vertical pixel coordinates; W: width of the road at this coordinate)

    float curve;        // determines how sharp a corner is at this specific line
    float scale;        // perspective multiplier; further object: tiny scale; closer object: large scale
    float global_angle; // direction the track is pointing (used to draw minimap)

    Line()
    {
        curve = x = y = z = global_angle = 0;
    }

    /**
     * Calculates the 2D screen projection of this 3D track line based on the camera's position.
     * 
     * @param camX The camera's X position (horizontal offset).
     * @param camY The camera's Y position (height).
     * @param camZ The camera's Z position (depth).
     */
    void project(float camX, float camY, float camZ)
    {
        float z_different = z - camZ; // how far away this track segment (z) is from the camera (cam_z)

        // If camera drives past this segment, z_different becomes zero/ negative (prevents divide by 0)
        if (z_different <= 0.1)
        {
            z_different = 0.1;
        }

        // scale = distance to screen (0.84 through 2 * atan(1.0 / 0.84 translates to 100-degree field of view) / depth
        scale = 0.84 / z_different; // If distance is huge (far): small scale (road shrinks); if distance is small (nearer): bigger scale

        // scale * diff between road's x and camera's x * middle of the window
        X = (1.0 + scale * (x - camX)) * SCREEN_WIDTH / 2;

        // 1 - because y = 0 is top of the screen, y = 600 is bottom
        Y = (1.0 - scale * (y - camY)) * SCREEN_HEIGHT / 2;

        // width of the road * 6000 (base width of road in 3D)
        W = scale * 6000 * SCREEN_WIDTH / 2;
    }
};

/**
 * Represents a collectible gold coin in the 3D Racing Mode.
 * Stores its absolute depth and lateral offset on the track.
 */
struct Reward3D
{
    float z; // how far down the track is
    float x_offset; // whether it is on the left/right/center of the track
    bool active; // true if it hasn't been collected yet
};

/**
 * Represents a stationary hazard in the 3D Racing Mode (e.g., rocks, cones).
 * Stores its depth, lateral placement, and the specific variant type to render.
 */
struct Obstacle3D
{
    float z; // how far down the track is
    float x_offset; // whether it is on the left/right/center of the track
    bool active; // true if it hasn't been collided yet
    int type; // A number (0 to 4) telling the game which of the 5 images to draw
};

/**
 * Represents an AI-controlled opponent vehicle in the 3D Racing Mode.
 * Stores its depth, offset, forward movement speed, and sprite variant.
 */
struct EnemyCar3D
{
    float z; // how far down the track is
    float x_offset; // whether it is on the left/right/center of the track
    float speed;  // how fast the enemy moves forward down the track every frame
    bool active; // if true, draw the enemy; if false, "destroy" the enemy
    int type; // A number (0 or 1) to decide which png to draw
};

/**
 * A basic 2D coordinate structure used exclusively for plotting the GPS minimap.
 */
struct MapPoint
{
    float x;
    float y;
};

/**
 * Draws a 4-sided road segment using two triangles.
 * 
 * @param c The color to fill the shape with.
 * @param x1 The center X coordinate of the bottom line.
 * @param y1 The Y coordinate of the bottom line.
 * @param w1 The half-width of the bottom line.
 * @param x2 The center X coordinate of the top line.
 * @param y2 The Y coordinate of the top line.
 * @param w2 The half-width of the top line.
 */
void draw_quadrilateral(color c, float x1, float y1, float w1, float x2, float y2, float w2)
{
    // bottom-left, top-left, top-right
    fill_triangle(c, (x1 - w1), y1, (x2 - w2), y2, (x2 + w2), y2);
    // bottom-left, top-right, bottom-right
    fill_triangle(c, (x1 - w1), y1, (x2 + w2), y2, (x1 + w1), y1);
}

const int TOTAL_NO_OF_LINES = 5000; // 30000
const int TOTAL_NO_OF_COINS = 250;
const int TOTAL_NO_OF_OBSTACLES = 50;
const int TOTAL_NO_OF_ENEMIES = 10;

/**
 * Manages the main racing gameplay, including physics, input, rendering, and game state.
 */
class RacingGame
{
    dynamic_array<Line> lines;
    GameTimer timer;

    int pos; // player's z-axis depth (tracks how many units driven)
    double player_x; // player's x-axis postion (tracks how far left/right steered from the centre)
    double speed; // how fast pos is increasing every frame
    double player_angle; // Which direction the car's nose is pointing
    int lives;
    int invincibility_timer; // Prevents from instantly losing all lives when touching grass
    bool was_on_grass; // Tracks if the car was already on the grass last frame
    bitmap car_body_sprite;
    bitmap car_sprite; // steerling wheel
    bitmap bg_sprite_1; // the background sprite
    bitmap bg_sprite_2;

    Reward3D rewards[TOTAL_NO_OF_COINS];
    int score;

    Obstacle3D obstacles[TOTAL_NO_OF_OBSTACLES]; // Spawn 50 obstacles across the track
    bitmap obstacle_sprites[5];  // Store the 5 different images in memory

    EnemyCar3D enemies[10]; // Array of 10 enemies
    bitmap enemy_sprites[2]; // Two enemy sprites

    MapPoint minimap[5000]; // array of 5000 (cause got 5000 lines) x and y coordinates
    double map_min_x, map_max_x, map_min_y, map_max_y; // to know the boundaries of the map
    double map_scale; // tiny multiplier decimal as zoom level; to shrink the entire map into a 150 x 150 pixel box

public:
    /**
     * Constructor for RacingGame.
     * Initializes track lines, generates coins, obstacles, and enemy cars, and loads sprites.
     */
    RacingGame()
    {
        float current_global_angle = 0; // Start pointing straight
        for (int i = 0; i < TOTAL_NO_OF_LINES; i++)
        {
            Line line;
            line.z = i * 200; // spaces each line 200 units apart in the 3D world
            int track_section = i % 3000;

            if (track_section > 300 && track_section < 600)
            {
                line.curve = 0.5; // lines between 300-600 get a slight right curve
            }

            if (track_section > 800 && track_section < 1000)
            {
                line.curve = -1.0; // lines between 800-1000 get a sharp left curve
            }

            if (track_section > 1200 && track_section < 1400)
            {
                line.curve = 0.5; // lines between 300-600 get a slight right curve
            }

            if (track_section > 2000 && track_section < 2500)
            {
                line.curve = -1.0; // lines between 800-1000 get a sharp left curve
            }

            // Calculate the actual compass heading of the track
            line.global_angle = current_global_angle;
            current_global_angle += line.curve * 0.015;
            lines.add(line);

            // Construct minimap: trace the track path
            if (i == 0) // starts at (0,0)
            {
                minimap[i].x = 0;
                minimap[i].y = 0;
            }
            else
            {
                // Move forward 1 unit in the direction of the current global angle
                minimap[i].x = minimap[i-1].x + std::sin(current_global_angle); // calculate the left/right of the road
                minimap[i].y = minimap[i-1].y - std::cos(current_global_angle); // minus cause y-axis is upside down; calc the up/down
            }
        }

        // Calculate the bounding box of the minimap to zoom it perfectly
        map_min_x = map_max_x = map_min_y = map_max_y = 0; // set to 0 before start scanning
        for (int i = 0; i < TOTAL_NO_OF_LINES; i++) // visit all 5000 points created above
        {
            if (minimap[i].x < map_min_x) map_min_x = minimap[i].x; // if current point'x is lower than the min, update the minimum
            if (minimap[i].x > map_max_x) map_max_x = minimap[i].x; // if current point'x is higher than the max, update the maximum
            if (minimap[i].y < map_min_y) map_min_y = minimap[i].y;
            if (minimap[i].y > map_max_y) map_max_y = minimap[i].y;
        }
        float map_width = map_max_x - map_min_x; // calculate the exact mathematical width of the entire track
        float map_height = map_max_y - map_min_y; // calculate the exact mathematical height of the entire track
        // Scale it down to fit inside a 130-pixel wide box
        map_scale = 130 / (map_width > map_height ? map_width : map_height);

        // generate coins
        score = 0;
        for (int i = 0; i < TOTAL_NO_OF_COINS; i++) // randomly spawn 1000 coins across 30000 line track
        {
            // rnd() generates random decimal (0-1); coin spawns between line 100 (doesnt instantly spawn at line 0) and 500 lines bef the end (doesnt spawn off track)
            rewards[i].z = (rnd() * (TOTAL_NO_OF_LINES - 500) + 100) * 200; // * 200 (every track is 200 units)
            // rand() * 12000 gives between 0 - 12000; randomly scatter them on the left (-6000) or right (+6000) of the track
            rewards[i].x_offset = (rnd() * 12000) - 6000;
            rewards[i].active = true; // true: hasnt been collected yet
        }

        if (has_bitmap("car_body")) // ensure the image is not load into memory twice
        {
            car_body_sprite = bitmap_named("car_body");
        }
        else
        {
            car_body_sprite = load_bitmap("car_body", "Resources/images/racing_car.png");
        }
        if (has_bitmap("steerling"))
        {
            car_sprite = bitmap_named("steerling");
        }
        else
        {
            car_sprite = load_bitmap("steerling", "Resources/images/steerling.png");
        }

        if (has_bitmap("bg_view"))
        {
            bg_sprite_1 = bitmap_named("bg_view");
        }
        else
        {
            bg_sprite_1 = load_bitmap("bg_view", "Resources/images/racing_view_2.png");
        }

        if (has_bitmap("bg_view_2"))
        {
            bg_sprite_2 = bitmap_named("bg_view_2");
        }
        else
        {
            bg_sprite_2 = load_bitmap("bg_view_2", "Resources/images/racing_view.png");
        }

        player_x = pos = speed = player_angle = 0;
        lives = 50; // 5
        invincibility_timer = 0;
        was_on_grass = false;

        // Initialise obstacles
        // Load the 5 Obstacle Images
        obstacle_sprites[0] = load_bitmap("obs_rock", "Resources/images/rock_1.png");
        obstacle_sprites[1] = load_bitmap("obs_cone", "Resources/images/cone_1.png");
        obstacle_sprites[2] = load_bitmap("obs_bomb", "Resources/images/bomb_1.png");
        obstacle_sprites[3] = load_bitmap("obs_block", "Resources/images/block_1.png");
        obstacle_sprites[4] = load_bitmap("obs_sign", "Resources/images/sign_1.png");
        // Randomly spawn 50 obstacles
        for (int i = 0; i < TOTAL_NO_OF_OBSTACLES; i++)
        {
            obstacles[i].z = (rnd() * (TOTAL_NO_OF_LINES - 500) + 100) * 200; // dont draw past end/ instantly; * 200 cuz every line is 200 units
            obstacles[i].x_offset = (rnd() * 12000) - 6000; // left/right of the track
            obstacles[i].active = true; // if crashed, set to false
            obstacles[i].type = rnd() * 5; // Pick a random number between 0 and 4
        }

        // Initialise enemies
        if (has_bitmap("enemy_1")) 
        {
            enemy_sprites[0] = bitmap_named("enemy_1");
        }
        else 
        {
            enemy_sprites[0] = load_bitmap("enemy_1", "Resources/images/enemy_1.png");
        }
        
        if (has_bitmap("enemy_2")) 
        {
            enemy_sprites[1] = bitmap_named("enemy_2");
        }
        else 
        {
            enemy_sprites[1] = load_bitmap("enemy_2", "Resources/images/enemy_2.png");
        }
        
        for (int i = 0; i < TOTAL_NO_OF_ENEMIES; i++)
        {
            // Arrange them in a structured 2-column grid spaced 1000 units apart
            enemies[i].z = 1000 + (i / 2) * 1000; // 1000 + (1/2)(integer division, throws away decimals)*1000 e.g. row1 (enemies 0 & 1) = 1000; row2(enemies 2&3) = 2000
            
            // Alternate between left and right lane, leaving the center clear
            if (i % 2 == 0)
                enemies[i].x_offset = -3000; // Left lane
            else
                enemies[i].x_offset = 3000;  // Right lane

            enemies[i].speed = 100 + (rnd() * 300); // Very slow, 100-400
            enemies[i].active = true;
            enemies[i].type = rnd() * 2; 
        }
    }

    void handle_input()
    {
        if (key_down(W_KEY))
            speed += 100;
        if (key_down(S_KEY))
            speed -= 100;
        if (key_down(D_KEY))
            player_angle += 0.025;
        if (key_down(A_KEY))
            player_angle -= 0.025;
    }

private:
    /**
     * Updates the player's car steering, drifting, and speed based on user input and road curves.
     */
    void update_car_movement()
    {
        int start_pos = pos / 200; // lines are spaced 200 units, to know which line is currently at
        // Calculates the difference between where the car is pointing and where the road is pointing
        float angle_diff = player_angle - lines[start_pos].global_angle;
        // Sliding the car
        player_x += angle_diff * speed * 3.0;
        // Auto-align: Slowly straighten the steering wheel out so it wont spin in circles
        // keeps 98.5% of the current steering angle; 1.5% of the road's perfect angle
        player_angle = player_angle * 0.985f + lines[start_pos].global_angle * 0.015;

        // frictions and limits: multiply by 0.95 means car coasts to a stop when let go of W
        speed *= 0.95;
        if (speed < 0)
        {
            speed = 0; // Prevents reversing
        }
        if (speed > 2500)
        {
            speed = 2500; // Cap max speed at 2500
        }

        pos += (int)speed; // Move the player forward by adding speed to pos (z-axis depth)
    }

    /**
     * Checks if the player's car has collided with any active coins to increase the score.
     */
    void check_reward_collection()
    {
        // Reward collection
        for (int i = 0; i < TOTAL_NO_OF_COINS; i++)
        {
            if (rewards[i].active)
            {
                // If the car's depth (pos) is very close to the coin's depth (z)
                if (std::abs(pos - rewards[i].z) < 500)
                {
                    // If the car's steering (player_x) is close to the coin's width
                    if (std::abs(player_x - rewards[i].x_offset) < 1500)
                    {
                        rewards[i].active = false; // "Collect" the coin
                        score += 100;              // Add points
                    }
                }
            }
        }
    }

    /**
     * Checks for collisions between the player's car and track obstacles.
     */
    void check_obstacle_collision()
    {
        // Obstacle collision
        for (int i = 0; i < TOTAL_NO_OF_OBSTACLES; i++)
        {
            if (obstacles[i].active)
            {
                // Calculate distance down the track (dz) and horizontal distance (dx)
                float dz = obstacles[i].z - pos; // obstacle's depth position - player's current depth position
                float dx = obstacles[i].x_offset - player_x; // obstacle's horizontal placement - player's horizontal position
                // obstacle in front of player & within 400 units & horizontal distance < 1500
                if (dz > 0 && dz < 400 && std::abs(dx) < 1500) 
                {
                    speed = 0; // stop the car
                    if (invincibility_timer == 0) // Only lose a life if not currently flashing
                    {
                        lives--;
                        invincibility_timer = 60; // 1 second of invulnerability after a crash
                    }
                    obstacles[i].active = false; // Destroy the obstacle so it doesn't hit the car twice
                }
            }
        }
    }

    /**
     * Updates the AI logic for enemy cars to move them forward and handles collisions with the player.
     */
    void update_enemy_physics()
    {
        // Enemy car physics and collision
        for (int i = 0; i < TOTAL_NO_OF_ENEMIES; i++)
        {
            if (enemies[i].active)
            {
                enemies[i].z += enemies[i].speed; // Move the enemy forward
                float dz = enemies[i].z - pos; // Calc the distance between enemey and player's car
                float dx = enemies[i].x_offset - player_x; // Calc the horizontal gap (left/right) between the enemy and player's car
                if (dz > 0 && dz < 500 && std::abs(dx) < 2000) // if collides
                {
                    speed = enemies[i].speed; // car slowed down
                    if (invincibility_timer == 0) // checks if car is currently flashing from previous crash
                    {
                        lives--; // lose 1 life
                        invincibility_timer = 60; // 1 second of invulnerability
                    }
                }
            }
        }
    }

    /**
     * Checks if the player's car has left the track and hit the grass, slowing it down.
     */
    void check_grass_collision()
    {
        // Grass collision logic
        if (invincibility_timer > 0)
        {
            invincibility_timer--;
        }
        // Because the road is perfectly centered, if X offset is greater than the road's width (6000), means hit the grass
        bool is_on_grass = std::abs(player_x) > 6000;

        if (is_on_grass)
        {
            if (speed > 200)
                speed -= 200; // The mud slows the car down
            // Only lose a life if the car wasnt already on the grass, and the invincibility is over
            if (!was_on_grass && invincibility_timer == 0)
            {
                lives--;
                invincibility_timer = 60; // 1 second of invincibility
            }
        }
        was_on_grass = is_on_grass; // Save the state for the next frame
    }

public:
    /**
     * Main physics loop that sequentially updates movement, collisions, and the game timer.
     */
    void update_physics()
    {
        update_car_movement();
        check_reward_collection();
        check_obstacle_collision();
        update_enemy_physics();
        check_grass_collision();

        if (lives > 0 && pos < (TOTAL_NO_OF_LINES * 200 - 1))
        {
            timer.tick(); // Tells the struct to count 1 frame
        }
    }

    /**
     * Renders the moving sky, distant mountains, and closer hills for the 3D background illusion.
     */
    void draw_background()
    {
        // Calculate how many pixels the bg should slide based on player_angle(steering angle) * 2000 to be visible
        int bgOffset = -(player_angle * 2000); 
        clear_screen(COLOR_BLACK);
        bitmap active_bg; // Pick the background based on race progress
        if (pos < (TOTAL_NO_OF_LINES * 200) / 2) 
        {
            active_bg = bg_sprite_1; // First half of the race
        } 
        else 
        {
            active_bg = bg_sprite_2; // Second half of the race
        }

        int skyW = bitmap_width(active_bg); // how many pixels wide the sky image is (to stitch the second copy of the image)
        // calc where to start draw the sky
        int skyX = (bgOffset / 4) % skyW; // /4 so moves at 25% speed (further shld move slower); % is resetting the image position steer too far
        if (skyX > 0) skyX -= skyW; // bg loops endlessly
        if (skyX < -skyW) skyX += skyW; // bg loops endlessly
        // Draw multiple copies of the active sky
        draw_bitmap(active_bg, skyX, 0);
        draw_bitmap(active_bg, skyX + skyW, 0);
        if (skyX + 2 * skyW < SCREEN_WIDTH) // just in case 2 is not enough when the screen stretched
        {
            draw_bitmap(active_bg, skyX + 2 * skyW, 0);
        }
        // Distant mountains (Moves medium speed: Divide by 2, means move at 50% speed, faster than sky, slower than close hills)
        int mountainOffset = (bgOffset / 2) % (SCREEN_WIDTH);
        if (mountainOffset < 0) 
        {
            mountainOffset += SCREEN_WIDTH; // mountains loop endlessly
        }
        for (int i = -1; i <= 2; i++) // draws 4 massive grey triangles; start at -1 so first mountain is drawn slightly off-screen to the left
        {
            fill_triangle(COLOR_GRAY,
                          mountainOffset + i * 400, SCREEN_HEIGHT / 2,
                          mountainOffset + i * 400 + 200, SCREEN_HEIGHT / 2 - 150,
                          mountainOffset + i * 400 + 400, SCREEN_HEIGHT / 2);
        }
        // Closer hills (Moves fastest: 100% speed)
        int hillOffset = (bgOffset) % (SCREEN_WIDTH);
        if (hillOffset < 0) 
        {
            hillOffset += SCREEN_WIDTH; // loop endlessly
        }
        for (int i = -1; i <= 3; i++) // draw 5 smaller dark green triangles; placed tighter together
        {
            fill_triangle(COLOR_DARK_GREEN,
                          hillOffset + i * 300, SCREEN_HEIGHT / 2,
                          hillOffset + i * 300 + 150, SCREEN_HEIGHT / 2 - 80,
                          hillOffset + i * 300 + 300, SCREEN_HEIGHT / 2);
        }
        // Bottom half: Flat Grass
        fill_rectangle(COLOR_GREEN, 0, SCREEN_HEIGHT / 2, SCREEN_WIDTH, SCREEN_HEIGHT / 2);
    }

private:
    /**
     * Paints the grass, red/white rumble strips, and grey asphalt for a single track segment.
     * 
     * @param n The index of the track segment being drawn.
     * @param p The previous Line on the track.
     * @param l The current Line on the track to draw.
     */
    void draw_track_segment(int n, Line &p, Line &l)
    {
        // (n/3) groups the lines into chunks of three; % 2: checks if chunk is even or odd
        color grass = ((n / 3) % 2) ? COLOR_GREEN : COLOR_DARK_GREEN;
        color rumble = ((n / 3) % 2) ? COLOR_WHITE : COLOR_RED;
        color road = ((n / 3) % 2) ? COLOR_LIGHT_GRAY : COLOR_GRAY;

        draw_quadrilateral(grass, SCREEN_WIDTH / 2, p.Y, SCREEN_WIDTH, SCREEN_WIDTH / 2, l.Y, SCREEN_WIDTH);
        draw_quadrilateral(rumble, p.X, p.Y, p.W * 1.2, l.X, l.Y, l.W * 1.2);
        draw_quadrilateral(road, p.X, p.Y, p.W, l.X, l.Y, l.W);
    }

    /**
     * Draws the gold coins if they are on the currently rendered track segment.
     * 
     * @param n The index of the track segment.
     * @param l The current Line object.
     */
    void draw_coins_for_segment(int n, Line &l)
    {
        // Draw coins and score
        for (int i = 0; i < TOTAL_NO_OF_COINS; i++)
        {
            if (rewards[i].active)
            {
                // Only draw the coin if it belongs to the exact track line we are currently painting
                int coin_seg = (int)(rewards[i].z / 200.0f);
                if (coin_seg == n)
                {
                    // center of the road + (x_offset * l.scale) to create perspective (things far away appeard closer to the center of the screen)
                    float rX = l.X + (rewards[i].x_offset * l.scale * SCREEN_WIDTH / 2);
                    float rY = l.Y;
                    float rSize = l.scale * 1000 * SCREEN_WIDTH / 2; // how big the coin should be on the screen; scale it down as it gets further away
                    if (rSize > 0.5)                                 // Draw a shiny gold coin using circles!
                    {
                        // draw big dark gold circle and smaller bright yellow circle
                        fill_ellipse(COLOR_GOLD, rX - rSize / 2, rY - rSize, rSize, rSize);
                        fill_ellipse(COLOR_YELLOW, rX - rSize / 2 + rSize * 0.1f, rY - rSize + rSize * 0.1f, rSize * 0.8f, rSize * 0.8f);
                    }
                }
            }
        }
    }

    /**
     * Draws the obstacles (rocks, cones, spills) if they are on the current track segment.
     * 
     * @param n The index of the track segment.
     * @param l The current Line object.
     */
    void draw_obstacles_for_segment(int n, Line &l)
    {
        // Draw Obstacles
        for (int i = 0; i < TOTAL_NO_OF_OBSTACLES; i++)
        {
            if (obstacles[i].active)
            {
                // Only draw the obstacle if it belongs to the exact track line that are currently painting
                int obs_seg = (int)(obstacles[i].z / 200); // one line is 200 units
                if (obs_seg == n)
                {
                    float oX = l.X + (obstacles[i].x_offset * l.scale * SCREEN_WIDTH / 2); // 2D x coordinate; center point of the track + obstacle's relative placement
                    float oY = l.Y; // 2D y coordinate
                    
                    // Grab the specific image (rock, cone, or spill) based on the random type
                    bitmap active_img = obstacle_sprites[obstacles[i].type];
                    
                    // Scale the size based on how far away it is
                    float scale_factor = l.scale * 1000; // baseline size = 150
                    float img_w = bitmap_width(active_img) * scale_factor; // final width of the obstacle
                    float img_h = bitmap_height(active_img) * scale_factor; // final height of the obstacle
                    
                    if (img_w > 1) // Only draw if it's large enough to be seen, if too far nonid draw
                    {
                        // SplashKit scales around the center of the original image.
                        // To position the scaled image with its bottom-center at (oX, oY), 
                        // we must offset the original unscaled image correctly:
                        float orig_w = bitmap_width(active_img);
                        float orig_h = bitmap_height(active_img);
                        float draw_x = oX - orig_w / 2;
                        float draw_y = oY - (img_h / 2) - (orig_h / 2);
                        draw_bitmap(active_img, draw_x, draw_y, option_scale_bmp(scale_factor, scale_factor));
                    }
                }
            }
        }
    }

    /**
     * Draws the enemy cars if they are on the current track segment.
     * 
     * @param n The index of the track segment.
     * @param l The current Line object.
     */
    void draw_enemies_for_segment(int n, Line &l)
    {
        // Draw Enemies
        for (int i = 0; i < TOTAL_NO_OF_ENEMIES; i++)
        {
            if (enemies[i].active)
            {
                int enemy_seg = (int)(enemies[i].z / 200); // checks if player's car is the same segment as the enemy car
                if (enemy_seg == n) // if same segment
                {
                    float oX = l.X + (enemies[i].x_offset * l.scale * SCREEN_WIDTH / 2); // calc 2d x coordinate: center of road + enemy's x offset * scale (further closer to center)
                    float oY = l.Y; // y-coordinate: on the track line
                    bitmap active_img = enemy_sprites[enemies[i].type]; // draw the correct png
                    
                    // Match exactly with how the obstacles are scaled
                    float scale_factor = l.scale * 1000; // calc how much to shrink the enemy car
                    float img_w = bitmap_width(active_img) * scale_factor; // calc final width after shrunk
                    float img_h = bitmap_height(active_img) * scale_factor; // calc final height after shrunk
                    
                    if (img_w > 1) // if too away then less than 1 pixel (nonid draw)
                    {
                        float orig_w = bitmap_width(active_img); // the original width
                        float orig_h = bitmap_height(active_img); // the original height
                        float draw_x = oX - orig_w / 2.0f; // calc where to place the top-left corner of the image so the car appears centered at oX
                        float draw_y = oY - (img_h / 2.0f) - (orig_h / 2.0f); // calc where to place the top-left corner of the image so the car's wheels touch the ground
                        draw_bitmap(active_img, draw_x, draw_y, option_scale_bmp(scale_factor, scale_factor));
                    }
                }
            }
        }
    }

    /**
     * Renders the player's car and steering wheel on the UI layer (bottom center).
     * Handles the blinking invincibility animation.
     */
    void draw_ui_car()
    {
        bool draw_car = true;
        // If timer is active, blink on and off every 5 frames
        if (invincibility_timer > 0 && (invincibility_timer / 5) % 2 == 0)
        {
            draw_car = false;
        }

        if (draw_car)
        {
            // Draw car body first (locked to bottom center)
            int bodyX = SCREEN_WIDTH / 2 - bitmap_width(car_body_sprite) / 2;
            int bodyY = SCREEN_HEIGHT - bitmap_height(car_body_sprite);
            draw_bitmap(car_body_sprite, bodyX, bodyY);
            // Draw steering wheel on top
            float car_angle = 0;

            // Only turn the wheel when a or d is pressed
            if (key_down(A_KEY))
                car_angle = -45; // rotate left
            if (key_down(D_KEY))
                car_angle = 45; // rotate right
            // Shift the steering wheel slightly left/right based on angle for added immersion
            int carX = (SCREEN_WIDTH / 2 - bitmap_width(car_sprite) / 2) + (car_angle * 1.5f);
            int carY = SCREEN_HEIGHT - bitmap_height(car_sprite) + 20;
            draw_bitmap(car_sprite, carX, carY, option_rotate_bmp(car_angle));
        }
    }

    /**
     * Calculates the player's current rank by checking how many active enemies are ahead.
     * 
     * @return The player's current placement rank (1 to TOTAL_NO_OF_ENEMIES + 1).
     */
    int get_rank()
    {
        // Calculate Live Rank
        int rank = 1; // default 1st place
        for (int i = 0; i < TOTAL_NO_OF_ENEMIES; i++)
        {
            if (enemies[i].active && enemies[i].z > pos) rank++; // if enemy is active and depth ahead of player's car. rank +1
        }
        return rank;
    }

    /**
     * Returns the appropriate suffix (st, nd, rd, th) for a given rank number.
     * 
     * @param rank The rank number.
     * @return The string suffix.
     */
    std::string get_rank_suffix(int rank)
    {
        if (rank == 1) 
        {
            return "st";
        }
        if (rank == 2) 
        {
            return "nd";
        }
        if (rank == 3) 
        {
            return "rd";
        }
        return "th";
    }

    /**
     * Draws the "YOU WIN" or "GAME OVER" screens when the race ends or lives run out.
     * 
     * @param rank The player's final rank.
     * @param suffix The suffix for the rank (e.g., "st", "nd").
     */
    void draw_end_screens(int rank, std::string suffix)
    {
        if (pos >= TOTAL_NO_OF_LINES * 200 - 1)
        {
            // lock the camera at the finishing line
            pos = TOTAL_NO_OF_LINES * 200 - 1;
            speed = 0;
            // Draw a black box in the center of the screen
            fill_rectangle(COLOR_BLACK, SCREEN_WIDTH / 2 - 200, SCREEN_HEIGHT / 2 - 75, 400, 200);

            // Draw the victory text!
            draw_text("YOU WIN!", COLOR_GREEN, "PressStart2P-Regular.ttf", 40, SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2 - 40);
            draw_text("FINAL TIME: " + timer.get_time_string(), COLOR_YELLOW, "PressStart2P-Regular.ttf", 15, SCREEN_WIDTH / 2 - 120, SCREEN_HEIGHT / 2 + 20);
            draw_text("YOUR SCORE: " + std::to_string(score), COLOR_YELLOW, "PressStart2P-Regular.ttf", 15, SCREEN_WIDTH / 2 - 120, SCREEN_HEIGHT / 2 + 50);
            draw_text("PLACEMENT: " + std::to_string(rank) + suffix, COLOR_YELLOW, "PressStart2P-Regular.ttf", 15, SCREEN_WIDTH / 2 - 110, SCREEN_HEIGHT / 2 + 80);
            draw_text("Press ESC to exit", COLOR_WHITE, "PressStart2P-Regular.ttf", 12, SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT / 2 + 110);
        }

        // Draw "Game Over" if run out of lives
        if (lives <= 0)
        {
            fill_rectangle(COLOR_BLACK, SCREEN_WIDTH / 2 - 200, SCREEN_HEIGHT / 2 - 50, 400, 120);
            draw_text("GAME OVER!", COLOR_RED, "PressStart2P-Regular.ttf", 40, SCREEN_WIDTH / 2 - 160, SCREEN_HEIGHT / 2 - 15);
            draw_text("Press ESC to exit", COLOR_WHITE, "PressStart2P-Regular.ttf", 12, SCREEN_WIDTH / 2 - 95, SCREEN_HEIGHT / 2 + 45);
        }
    }

    /**
     * Draws the Heads-Up Display (HUD) showing rank, lives, speed, score, and time.
     * 
     * @param rank The player's current rank.
     * @param suffix The suffix for the rank.
     */
    void draw_hud(int rank, std::string suffix)
    {
        fill_rectangle(COLOR_DARK_RED, 20, 20, 240, 130);

        // Draw the text inside the box
        draw_text(std::to_string(rank) + suffix + " Place", COLOR_YELLOW, "PressStart2P-Regular.ttf", 15, 30, 35);
        draw_text("LIVES: " + std::to_string(lives), COLOR_WHITE, "PressStart2P-Regular.ttf", 12, 30, 60);
        draw_text("SPEED: " + std::to_string((int)(speed / 100)) + " MPH", COLOR_WHITE, "PressStart2P-Regular.ttf", 12, 30, 80);
        draw_text("SCORE: " + std::to_string(score), COLOR_WHITE, "PressStart2P-Regular.ttf", 12, 30, 100);
        draw_text("TIME: " + timer.get_time_string(), COLOR_WHITE, "PressStart2P-Regular.ttf", 12, 30, 120);
    }

    /**
     * Renders a top-down GPS minimap in the top right corner.
     * Plots the track, finish line, enemies, and the player.
     * 
     * @param start_pos The current segment index the player is on.
     */
    void draw_minimap(int start_pos)
    {
        // Draw the minimap GPS
        int map_x = SCREEN_WIDTH - 160; // top-right corner
        int map_y = 10;
        
        // Draw the background GPS box
        fill_rectangle(COLOR_BLACK, map_x, map_y, 150, 150);
        draw_rectangle(COLOR_WHITE, map_x, map_y, 150, 150); // Outline
        
        // Draw the entire track shape
        for (int i = 0; i < TOTAL_NO_OF_LINES; i += 10) // Draw every 10th line to save performance
        {
            // + 10 as padding; (furthest left edge sits exactly at 0); * map_scale: shrinks down the map
            float draw_x = map_x + 60 + (minimap[i].x - map_min_x) * map_scale; 
            float draw_y = map_y + 10 + (minimap[i].y - map_min_y) * map_scale;
            fill_rectangle(COLOR_DARK_GRAY, draw_x, draw_y, 2, 2); // represents the track
        }
        
        // Draw the Finish Line (Red dot)
        float end_x = map_x + 60 + (minimap[TOTAL_NO_OF_LINES - 1].x - map_min_x) * map_scale;
        float end_y = map_y + 10 + (minimap[TOTAL_NO_OF_LINES - 1].y - map_min_y) * map_scale;
        fill_ellipse(COLOR_RED, end_x - 3, end_y - 3, 6, 6);
        
        // Draw the Enemies (Orange dots)
        for (int i = 0; i < TOTAL_NO_OF_ENEMIES; i++)
        {
            if (enemies[i].active)
            {
                int enemy_pos = (int)(enemies[i].z / 200); // divide by 200 to calc which track line the enemy is currently on
                if (enemy_pos >= 0 && enemy_pos < TOTAL_NO_OF_LINES) // make sure didnt drive past the finish line
                {
                    float ex = map_x + 60 + (minimap[enemy_pos].x - map_min_x) * map_scale; // calc x-coordinate for the dot: substract by map minimum x + 60 for frame
                    float ey = map_y + 10 + (minimap[enemy_pos].y - map_min_y) * map_scale; // calc y-coordinate for the dot: substract by map minimum y + 10 for frame
                    fill_ellipse(COLOR_ORANGE, ex - 2, ey - 2, 5, 5); // Draw dot
                }
            }
        }

        // Draw the Player (Yellow dot)
        float px = map_x + 60 + (minimap[start_pos].x - map_min_x) * map_scale; // start_pos: where the car currently sitting on
        float py = map_y + 10 + (minimap[start_pos].y - map_min_y) * map_scale;
        fill_ellipse(COLOR_YELLOW, px - 3, py - 3, 6, 6);
    }

public:
    /**
     * Main rendering loop for Racing Mode.
     * Calls background rendering, 3D track projection, UI drawing, and minimap rendering.
     */
    void draw()
    {
        int start_pos = pos / 200;

        draw_background();

        if (lives <= 0)
        {
            speed = 0; // Game over freeze
        }

        float camera_h = 1500;
        float x = 0, dx = 0;

        int end_pos = start_pos + 300;
        if (end_pos > TOTAL_NO_OF_LINES)
        {
            end_pos = TOTAL_NO_OF_LINES;
        }

        for (int n = start_pos; n < end_pos; n++)
        {
            Line &l = lines[n];
            l.project(player_x - x, camera_h, pos);
            x += dx;
            dx += l.curve;
        }

        for (int n = end_pos - 1; n > start_pos; n--)
        {
            Line &l = lines[n];
            Line &p = lines[n - 1];

            if (p.Y >= SCREEN_HEIGHT)
                continue;

            draw_track_segment(n, p, l);
            draw_coins_for_segment(n, l);
            draw_obstacles_for_segment(n, l);
            draw_enemies_for_segment(n, l);
        }

        draw_ui_car();

        int rank = get_rank();
        std::string suffix = get_rank_suffix(rank);

        draw_hud(rank, suffix);
        draw_minimap(start_pos);
        draw_end_screens(rank, suffix);
    }

    /**
     * Saves the current game state to a JSON file (savegame.json).
     * Persists the player's position, lives, score, and the state of all enemies/obstacles.
     */
    void save_game()
    {
        json save_data = create_json();
        
        // 1. Save Player State into a nested object
        json player_data = create_json();
        json_set_number(player_data, "pos", pos);
        json_set_number(player_data, "player_x", player_x);
        json_set_number(player_data, "player_angle", player_angle);
        json_set_number(player_data, "lives", lives);
        json_set_number(player_data, "score", score);
        json_set_number(player_data, "speed", speed);
        json_set_number(player_data, "timer", timer.frames);
        json_set_object(save_data, "player", player_data);
        
        // 2. Save World State (Coins and Obstacles) into arrays
        json world_data = create_json();
        
        // Create an array of JSON objects for the coins
        std::vector<json> rewards_array;
        for (int i = 0; i < TOTAL_NO_OF_COINS; i++)
        {
            json r = create_json();
            json_set_number(r, "z", rewards[i].z);
            json_set_number(r, "x_offset", rewards[i].x_offset);
            json_set_bool(r, "active", rewards[i].active);
            rewards_array.push_back(r);
        }
        json_set_array(world_data, "rewards", rewards_array);
        
        // Create an array of JSON objects for the obstacles
        std::vector<json> obstacles_array;
        for (int i = 0; i < TOTAL_NO_OF_OBSTACLES; i++)
        {
            json o = create_json();
            json_set_number(o, "z", obstacles[i].z);
            json_set_number(o, "x_offset", obstacles[i].x_offset);
            json_set_number(o, "type", obstacles[i].type);
            json_set_bool(o, "active", obstacles[i].active);
            obstacles_array.push_back(o);
        }
        json_set_array(world_data, "obstacles", obstacles_array);
        
        json_set_object(save_data, "world", world_data);
        // Save everything to the file
        json_to_file(save_data, "savegame.json");
        free_json(save_data); // Free the root memory
    }

    /**
     * Loads a previously saved game state from savegame.json.
     * Restores player stats and the world state (coins and obstacles).
     */
    void load_game()
    {
        std::ifstream file("Resources/json/savegame.json");
        if (file.good())
        {
            json save_data = json_from_file("savegame.json");
            
            // 1. Extract Player State
            if (json_has_key(save_data, "player"))
            {
                json player_data = json_read_object(save_data, "player");
                pos = json_read_number_as_int(player_data, "pos");
                player_x = json_read_number_as_double(player_data, "player_x");
                player_angle = json_read_number_as_double(player_data, "player_angle");
                lives = json_read_number_as_int(player_data, "lives");
                score = json_read_number_as_int(player_data, "score");
                speed = json_read_number_as_double(player_data, "speed");
                timer.frames = json_read_number_as_int(player_data, "timer");
                free_json(player_data);
            }
            // 2. Extract World State (Coins and Obstacles)
            if (json_has_key(save_data, "world"))
            {
                json world_data = json_read_object(save_data, "world");
                
                // Read the coins array
                std::vector<json> rewards_array;
                json_read_array(world_data, "rewards", rewards_array);
                for (int i = 0; i < TOTAL_NO_OF_COINS && i < rewards_array.size(); i++)
                {
                    rewards[i].z = json_read_number(rewards_array[i], "z");
                    rewards[i].x_offset = json_read_number(rewards_array[i], "x_offset");
                    rewards[i].active = json_read_bool(rewards_array[i], "active");
                    free_json(rewards_array[i]);
                }
                
                // Read the obstacles array
                std::vector<json> obstacles_array;
                json_read_array(world_data, "obstacles", obstacles_array);
                for (int i = 0; i < TOTAL_NO_OF_OBSTACLES && i < obstacles_array.size(); i++)
                {
                    obstacles[i].z = json_read_number(obstacles_array[i], "z");
                    obstacles[i].x_offset = json_read_number(obstacles_array[i], "x_offset");
                    obstacles[i].type = json_read_number_as_int(obstacles_array[i], "type");
                    obstacles[i].active = json_read_bool(obstacles_array[i], "active");
                    free_json(obstacles_array[i]);
                }
                
                free_json(world_data);
            }
            
            free_json(save_data);
        }
    }
};

/**
 * Handles the logic and rendering for the Main Menu state.
 * Transitions to Practice or Racing mode based on player input.
 * 
 * @param state Reference to the global game state.
 * @param practice Pointer to the PracticeGame instance.
 * @param racing Pointer to the RacingGame instance.
 */
void handle_main_menu(game_state &state, PracticeGame *&practice, RacingGame *&racing)
{
    clear_screen(COLOR_BLACK);
    bitmap background = load_bitmap("main_background", "main_background_2.png");
    draw_bitmap(background, 0, 0);

    // Title
    fill_rectangle(COLOR_GREEN, SCREEN_WIDTH / 2 - 400, 80, 800, 80);
    draw_text("CHLOE'S RACING GAME", COLOR_BLACK, "PressStart2P-Regular.ttf", 30, SCREEN_WIDTH / 2 - 290, 105);

    // Options
    draw_text("Press 'P' for Practice Mode (2D)", COLOR_WHITE, "PressStart2P-Regular.ttf", 15, SCREEN_WIDTH / 2 - 225, 300);
    draw_text("Press 'R' for Racing Mode (3D)", COLOR_WHITE, "PressStart2P-Regular.ttf", 15, SCREEN_WIDTH / 2 - 195, 360);
    draw_text("Press 'C' to Continue Saved Game", COLOR_YELLOW, "PressStart2P-Regular.ttf", 15, SCREEN_WIDTH / 2 - 225, 420);
    draw_text("Press 'ESC' to Quit", COLOR_GREEN, "PressStart2P-Regular.ttf", 15, SCREEN_WIDTH / 2 - 135, 540);

    if (key_typed(P_KEY))
    {
        state = PRACTICE_MODE;
        practice = new PracticeGame();
    }
    else if (key_typed(R_KEY))
    {
        state = RACING_MODE;
        racing = new RacingGame();
    }
    else if (key_typed(ESCAPE_KEY))
    {
        return; // Exit game
    }
    std::ifstream save_file("Resources/json/savegame.json");
    if (key_typed(C_KEY) && save_file.good())
    {
        state = RACING_MODE;
        racing = new RacingGame();
        racing->load_game(); 
    }
}

/**
 * Wrapper to update and draw the Practice Mode.
 * Returns to the Main Menu if the player hits ESC.
 * 
 * @param state Reference to the global game state.
 * @param practice Pointer to the PracticeGame instance.
 */
void handle_practice_mode(game_state &state, PracticeGame *&practice)
{
    practice->handle_input();
    practice->update();
    practice->draw();

    if (key_typed(ESCAPE_KEY))
    {
        delete practice;
        practice = nullptr;
        state = MAIN_MENU;
    }
}

/**
 * Wrapper to update and draw the Racing Mode.
 * Returns to the Main Menu and saves the game if the player hits ESC.
 * 
 * @param state Reference to the global game state.
 * @param racing Pointer to the RacingGame instance.
 */
void handle_racing_mode(game_state &state, RacingGame *&racing)
{
    racing->handle_input();
    racing->update_physics();
    racing->draw();
    if (key_typed(ESCAPE_KEY))
    {
        racing->save_game();
        delete racing;
        racing = nullptr;
        state = MAIN_MENU;
    }
}

/**
 * The main entry point of the application.
 * Initializes the game window, sets up the game loop, and handles state transitions.
 */
// Prevents compiling the game's main() function when running tests (if not defined)
// Defining TEST_MODE in the test file ignores this block, avoiding "multiple definition" errors.
#ifndef TEST_MODE
int main()
{
    open_window("Chloe's Racing Game", SCREEN_WIDTH, SCREEN_HEIGHT);

    game_state state = MAIN_MENU;
    PracticeGame *practice = nullptr;
    RacingGame *racing = nullptr;

    while (!quit_requested())
    {
        process_events();

        // Global Hard Quit (CTRL + C)
        if ((key_down(LEFT_CTRL_KEY) || key_down(RIGHT_CTRL_KEY)) && (key_typed(C_KEY)))
        {
            break;
        }

        switch (state)
        {
        case MAIN_MENU:
            handle_main_menu(state, practice, racing);
            break;
        case PRACTICE_MODE:
            handle_practice_mode(state, practice);
            break;
        case RACING_MODE:
            handle_racing_mode(state, racing);
            break;
        }
        refresh_screen(60);
    }
}
#endif
