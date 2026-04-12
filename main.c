#include "raylib.h"
#include "raymath.h"

#define CAR_TOP_SPEED 200.0f
#define DRAG 0.98f

typedef struct Car {
    // Constatnt
    float mass;
    float enginePower;
    float wheelbase;
    float width;
    float length;

    // Variable
    Vector2 position;
    Vector2 velocity;      // world-space velocity
    float heading;         // radians
    float steerAngle;      // radians
    float throttle;      // 0.0 to 1.0
    float brake;         // 0.0 to 1.0
    float brakeAccel;    // deceleration from braking
    bool driveGear;
} Car;

void UpdateCar(Car *car, float delta);
void DrawCar(Car *car);

int main(void) 
{
    const int screenWidth = 1400;
    const int screenHeight = 800;

    InitWindow(screenWidth, screenHeight, "Car Simulator");

    SetTargetFPS(60);

    Car car = {0};
    car.mass = 1200.0f;
    car.enginePower = 100.0f * 5000; // the 800 is the conversion from hp to N
    car.width = 50.0f;
    car.length = 100.0f;
    car.wheelbase = car.length * 0.7f;
    car.position = (Vector2){screenWidth/2.0f, screenHeight/2.0f};
    car.velocity = (Vector2){0.0f, 0.0f};
    car.heading = 0.0f;
    car.steerAngle = 0.0f;
    car.throttle = 0.0f;
    car.brake = 0.0f;
    car.brakeAccel = 0.0f;
    car.driveGear = true;    

    while (!WindowShouldClose())
    {
        float deltaTime = GetFrameTime();

        UpdateCar(&car, deltaTime);

        // Quit if Q is pressed
        if (IsKeyDown(KEY_Q)) {
            CloseWindow();
            return 0;
        }

        if (IsKeyPressed(KEY_R) && car.throttle == 0.0f && car.brake == 0.0f) {
            car.driveGear = !car.driveGear;
        }

        BeginDrawing();
            ClearBackground(WHITE);

            DrawCar(&car);

            // === DRAWING === 
            DrawFPS(10, 20);

            // Throttle Bar
            Rectangle throttleBarBackground = {10, 40, 200, 20};
            Rectangle throttleBar = {10, 40, fabsf(car.throttle) * 200, 20};
            DrawRectangleRec(throttleBarBackground, GRAY);
            if (car.driveGear) DrawRectangleRec(throttleBar, GREEN);
            else DrawRectangleRec(throttleBar, RED);

            // Brake Bar
            Rectangle brakeBarBackground = {10, 70, 200, 20};
            Rectangle brakeBar = {10, 70, car.brake * 200, 20};
            DrawRectangleRec(brakeBarBackground, GRAY);
            DrawRectangleRec(brakeBar, RED);  
            
            // Steering Angle
            DrawText(TextFormat("Steer Angle: %.2f", car.steerAngle), 10, 100, 20, BLACK);
            // Heading
            DrawText(TextFormat("Heading: %.2f", car.heading * RAD2DEG), 10, 130, 20, BLACK);
            //Velocity
            DrawText(TextFormat("Velocity: %.2f", Vector2Length(car.velocity) / 4.5f), 220, 40, 20, BLACK);

            // Drive Gear in top right
            DrawText(car.driveGear ? "Drive" : "Reverse", screenWidth - 100, 10, 20, DARKGRAY);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}

void DrawCar(Car *car)
{
    // If the car feels like its drifting
    int steeringOffset = car->wheelbase/2; // Adjust this value to change the pivot point of the car body

    // === CAR BODY ===
    Rectangle body = { car->position.x, car->position.y, car->length, car->width };
    Vector2 origin = { car->length/2 - steeringOffset, car->width/2 };
    DrawRectanglePro(body, origin, car->heading * RAD2DEG, RED);

    // === WHEEL DIMENSIONS ===
    float wheelDiameter = (car->length) * 0.2f; // 40 
    float wheelWidth = (car->width) * 0.2f; // 20

    // === WHEEL OFFSETS (relative to car center) ===
    Vector2 FL = { +(car->wheelbase/2) + steeringOffset, -((car->width - wheelWidth)/2) };   // front-left
    Vector2 FR = { +(car->wheelbase/2) + steeringOffset, +((car->width - wheelWidth)/2) };   // front-right
    Vector2 RL = { -(car->wheelbase/2) + steeringOffset, -((car->width - wheelWidth)/2) };   // rear-left
    Vector2 RR = { -(car->wheelbase/2) + steeringOffset, +((car->width - wheelWidth)/2) };   // rear-right

    // === ROTATE OFFSETS BY CAR HEADING ===
    float c = cosf(car->heading);
    float s = sinf(car->heading);

    Vector2 FLw = { car->position.x + FL.x*c - FL.y*s,
                    car->position.y + FL.x*s + FL.y*c };

    Vector2 FRw = { car->position.x + FR.x*c - FR.y*s,
                    car->position.y + FR.x*s + FR.y*c };

    Vector2 RLw = { car->position.x + RL.x*c - RL.y*s,
                    car->position.y + RL.x*s + RL.y*c };

    Vector2 RRw = { car->position.x + RR.x*c - RR.y*s,
                    car->position.y + RR.x*s + RR.y*c };

    // === DRAW WHEELS ===
    Rectangle wheelRect = { 0, 0, wheelDiameter, wheelWidth };
    Vector2 wheelOrigin = { wheelDiameter/2, wheelWidth/2 };

    // Rear wheels (no steering)
    DrawRectanglePro((Rectangle){RLw.x, RLw.y, wheelDiameter, wheelWidth},
                     wheelOrigin, car->heading * RAD2DEG, BLACK);

    DrawRectanglePro((Rectangle){RRw.x, RRw.y, wheelDiameter, wheelWidth},
                     wheelOrigin, car->heading * RAD2DEG, BLACK);

    // Front wheels (steering applied)
    float frontWheelAngle = (car->heading + car->steerAngle) * RAD2DEG;

    DrawRectanglePro((Rectangle){FLw.x, FLw.y, wheelDiameter, wheelWidth},
                     wheelOrigin, frontWheelAngle, BLACK);

    DrawRectanglePro((Rectangle){FRw.x, FRw.y, wheelDiameter, wheelWidth},
                     wheelOrigin, frontWheelAngle, BLACK);

    // Local offset from pivot to geometric center (in car space)
    Vector2 centerOffsetLocal = { (float)steeringOffset, 0.0f };

    // Rotate that offset by heading into world space
    float cos = cosf(car->heading);
    float sin = sinf(car->heading);

    Vector2 centerOffsetWorld = {
        centerOffsetLocal.x * cos - centerOffsetLocal.y * sin,
        centerOffsetLocal.x * sin + centerOffsetLocal.y * cos
    };

    // True center of the car in world space
    Vector2 carCenter = {
        car->position.x + centerOffsetWorld.x,
        car->position.y + centerOffsetWorld.y
    };

    // Now draw the heading line from the *visual* center
    float lineLength = 250.0f;

    Vector2 lineEnd = {
        carCenter.x + cosf(car->heading) * lineLength,
        carCenter.y + sinf(car->heading) * lineLength
    };

    DrawLineV(carCenter, lineEnd, BLACK);
}

void UpdateCar(Car *car, float dt)
{
    // === GATHER INPUT ===
    if (IsKeyDown(KEY_W)) {
        if (car->driveGear) {
            car->throttle += 0.01f;
            if (car->throttle > 1.0f) car->throttle = 1.0f;
        } else {
            car->throttle -= 0.01f;
            if (car->throttle < -1.0f) car->throttle = -1.0f;
        } 
    }

    if (IsKeyDown(KEY_S)) {
            if (car->driveGear) {
                car->throttle -= 0.01f;
                if (car->throttle < 0.0f) car->throttle = 0.0f;
            } else {
                car->throttle += 0.01f;
                if (car->throttle > 0.0f) car->throttle = 0.0f;
            }
    }
    if (IsKeyDown(KEY_A)) {
        car->steerAngle -= 0.02f;
        if (car->steerAngle < -0.5f) car->steerAngle = -0.5f;
    }
    if (IsKeyDown(KEY_D)) {
        car->steerAngle += 0.02f;
        if (car->steerAngle > 0.5f) car->steerAngle = 0.5f;
    }

    if(IsKeyDown(KEY_SPACE)) {
        car->brakeAccel += 0.025f;
        car->brake += car->brakeAccel;
        if (car->brake > 1.0f) car->brake = 1.0f;
    } else {
        car->brake = 0.0f;
        car->brakeAccel = 0.0f;
    }

    // === SIMPLE CAR PHYSICS ===

    // Forward direction from heading
    Vector2 forward = { cosf(car->heading), sinf(car->heading) };
    float forwardSpeed = Vector2DotProduct(car->velocity, forward);
    float speed = fabsf(forwardSpeed);

    // --- ACCELERATION ---
    float engineForce = car->throttle * car->enginePower;
    float accel = engineForce / car->mass;
    float brakeForce = car->brake * 400.0f;

    // Apply acceleration
    car->velocity.x += forward.x * accel * dt;
    car->velocity.y += forward.y * accel * dt;

    // Apply braking opposite velocity
    if (speed > 0.1f) {
        float decel = brakeForce * dt;
        float newSpeed = speed - decel;
        if (newSpeed < 0) newSpeed = 0;

        float scale = newSpeed / speed;
        car->velocity.x *= scale;
        car->velocity.y *= scale;
    }

    // Align velocity with heading gradually (simulates tire grip)
    float alignStrength = 4.0f;
    // Compute sideways direction (perpendicular to forward)
    Vector2 right = { -forward.y, forward.x };

    // Compute lateral (sideways) velocity
    float lateralVel = Vector2DotProduct(car->velocity, right);

    // Remove some of that sideways velocity (rear grip)
    float rearGrip = 6.0f; // tune this higher for more grip
    lateralVel = Lerp(lateralVel, 0.0f, dt * rearGrip);

    // Rebuild velocity from forward + sideways components
    float newForward = Vector2DotProduct(car->velocity, forward);
    car->velocity = Vector2Add(
        Vector2Scale(forward, newForward),
        Vector2Scale(right, lateralVel)
    );

    // Apply drag
    car->velocity.x *= DRAG;
    car->velocity.y *= DRAG;

    // Update position
    car->position.x += car->velocity.x * dt;
    car->position.y += car->velocity.y * dt;

    // Update heading
    float yawRate = (forwardSpeed / car->wheelbase) * tanf(car->steerAngle);
    car->heading += yawRate * dt;
}