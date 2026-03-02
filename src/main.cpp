// ===================================================================
// Includes
// -------------------------------------------------------------------

#include "SFML/Graphics.hpp"

#include <vector>
#include <random>
#include <chrono>
#include <cmath>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <math.h>
#include <deque>
#include <numbers>
#include <omp.h>

// ===================================================================
// Structs
// -------------------------------------------------------------------

struct Camera {

    float distance  = 80.0f;
    float azimuth   = 0.5f;
    float elevation = 0.3f;

    void rotate(
        float const da,
        float const de
        ) {

        azimuth += da;

        // Wrap azimuth to avoid huge values (keeps numbers stable)
        float const two_pi = 2.0f * std::numbers::pi;
             if (azimuth >= two_pi) azimuth = std::fmod(azimuth,          two_pi);
        else if (azimuth <  0.0f  ) azimuth = std::fmod(azimuth + two_pi, two_pi);

        // Clamp elevation
        elevation = std::max(-1.2f, std::min(1.2f, elevation + de));
    }

    void zoom(
        float const delta
        ) {

        distance = std::max(30.0f, std::min(200.0f, distance + delta));
    }

    sf::Vector2f project(
        sf::Vector3f const& world,
        sf::Vector2u const& winSize
        ) const {

        // Centre the attractor
        sf::Vector3f const centered = { world.x, world.y, world.z - 25.0f };

        // Rotate Y (azimuth)
        float const cosA = std::cos(azimuth);
        float const sinA = std::sin(azimuth);
        float const x1   =  centered.x * cosA + centered.z * sinA;
        float const z1   = -centered.x * sinA + centered.z * cosA;

        // Rotate X (elevation)
        float const cosE = std::cos(elevation);
        float const sinE = std::sin(elevation);
        float const y1   = centered.y * cosE - z1 * sinE;
        float const z2   = centered.y * sinE + z1 * cosE;

        // For perspective scale inversely with distance
        float const perspective = 500.0f / (distance + z2 * 0.5f);
        float const sx          = winSize.x * 0.5f + x1 * perspective;
        float const sy          = winSize.y * 0.5f - y1 * perspective;

        return { sx, sy };
    }
};

// ===================================================================
// Global helper functions
// -------------------------------------------------------------------

// -------------------------------------------------------------------
sf::Vector3f lorenz(
    sf::Vector3f const& point,
    float        const  sigma,
    float        const  rho,
    float        const  beta
    ) {

    return {
        sigma * (point.y - point.x),
        point.x * (rho - point.z) - point.y,
        point.x * point.y - beta * point.z
        };
}

// -------------------------------------------------------------------
sf::Vector3f rk4(
    sf::Vector3f const& point,
    float        const  dt,
    float        const  sigma,
    float        const  rho,
    float        const  beta
    ) {

    sf::Vector3f const k1 = lorenz(point,           sigma, rho, beta) * dt;
    sf::Vector3f const k2 = lorenz(point + k1*0.5f, sigma, rho, beta) * dt;
    sf::Vector3f const k3 = lorenz(point + k2*0.5f, sigma, rho, beta) * dt;
    sf::Vector3f const k4 = lorenz(point + k3,      sigma, rho, beta) * dt;

    return point + (k1 + k2*2.0f + k3*2.0f + k4) * (1.0f/6.0f);
}

// -------------------------------------------------------------------
sf::Color hsv_to_color(
    float       h, // Hue
    float const s, // Saturation
    float const v  // Value
    ) {

    h = fmodf(h, 360.0f);

    if (h < 0) h += 360.f;

    float const c = v * s;
    float const x = c * (1 - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f));
    float const m = v - c;

    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;

         if (h < 60.0f ) { r = c;    g = x;    b = 0.0f; }
    else if (h < 120.0f) { r = x;    g = c;    b = 0.0f; }
    else if (h < 180.0f) { r = 0.0f; g = c;    b = x;    }
    else if (h < 240.0f) { r = 0.0f; g = x;    b = c;    }
    else if (h < 300.0f) { r = x;    g = 0.0f; b = c;    }
    else                 { r = c;    g = 0.0f; b = x;    }

    return sf::Color(
        static_cast<uint8_t>((r + m) * 255.f),
        static_cast<uint8_t>((g + m) * 255.f),
        static_cast<uint8_t>((b + m) * 255.f)
    );
}

// ===================================================================
// Main
// -------------------------------------------------------------------

// -------------------------------------------------------------------
int main() {

    sf::RenderWindow window(
        sf::VideoMode::getFullscreenModes()[5],
        "Lorenz Simulation",
        sf::State::Windowed
        );

    Camera camera;

    // Lorenz params
    float const dt    = 0.008f;
    float const sigma = 10.0f;
    float const rho   = 28.0f;
    float const beta  = 8.0f/3.0f;

    // Create many points which will be starting points for circles
    std::size_t const n      = 500; // number of circles
    float       const radius = 4.0f;
    std::vector<sf::Vector3f> points;
    points.reserve(n);
    std::vector<sf::CircleShape> circles;
    circles.reserve(n);

    // Second set of points
    std::vector<sf::Vector3f> points2;
    points2.reserve(n);
    std::vector<sf::CircleShape> circles2;
    circles2.reserve(n);

    // For trails, store world space positions (so trails move with the camera)
    std::size_t const max_trail_len = 400u; // max vertices per trail
    std::vector<std::deque<sf::Vector3f>> trails;
    trails.reserve(n);
    std::vector<std::deque<sf::Vector3f>> trails2;
    trails2.reserve(n);

    // Base starting point and small jitter so they separate
    sf::Vector3f                          base = {1.0f, 1.0f, 1.0f};
    std::mt19937                          rng{std::random_device{}()};
    std::uniform_real_distribution<float> jitter(-0.02f, 0.02f);

    for (std::size_t i = 0u; i < n; ++i) {
        // Slightly different initial conditions
        sf::Vector3f const point = {
            base.x + jitter(rng),
            base.y + jitter(rng),
            base.z + jitter(rng)
            };

        points.push_back(point);

        // Scond set, tiny perturbation on x
        sf::Vector3f const point2 = { point.x + 0.01f, point.y, point.z };

        points.push_back(point);
        points2.push_back(point2);

        // Circle and color: first set cyan
        sf::CircleShape c(radius);
        c.setOrigin({radius, radius});
        c.setFillColor(sf::Color::Cyan);
        circles.push_back(c);

        // Circle and color: second set orange (RGB: 255,165,0)
        sf::CircleShape c2(radius);
        c2.setOrigin({radius, radius});
        c2.setFillColor(sf::Color(255,165,0));
        circles2.push_back(c2);

        // empty trails for both sets
        trails.emplace_back();
        trails2.emplace_back();
    }

    // Mouse state
    bool mouse_pressed = false;
    sf::Vector2i last_mouse{};

    while (window.isOpen()) {

        while (std::optional const event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>()) { window.close(); }

            // Mouse camera
            if (auto* button = event->getIf<sf::Event::MouseButtonPressed>()) {

                if (button->button == sf::Mouse::Button::Left) {

                    mouse_pressed = true;
                    last_mouse    = sf::Mouse::getPosition(window);
                }
            }

            if (auto* button = event->getIf<sf::Event::MouseButtonReleased>()) {

                if (button->button == sf::Mouse::Button::Left) { mouse_pressed = false; }
            }

            if (auto* move = event->getIf<sf::Event::MouseMoved>()) {

                if (mouse_pressed) {

                    sf::Vector2i const cur   = sf::Mouse::getPosition(window);
                    sf::Vector2i const delta = cur - last_mouse;

                    camera.rotate(delta.x * 0.0025f, delta.y * 0.0025f);
                    last_mouse = cur;
                }
            }

            if (auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {

                camera.zoom(-wheel->delta * 5.0f);
            }
        }

        // Integrate each point using multiprocessing
        #pragma omp parallel for
        for (std::size_t i = 0; i < n; ++i) {

            points [i] = rk4(points [i], dt, sigma, rho, beta); // integrate first set
            points2[i] = rk4(points2[i], dt, sigma, rho, beta); // integrate second (perturbed) set
        }

        // Update trails and set circle position
        for (std::size_t i = 0; i < n; ++i) {

            // First set
            trails[i].push_back(points[i]);
            if (trails[i].size() > max_trail_len) { trails[i].pop_front(); }

            sf::Vector2f pos = camera.project(points[i], window.getSize());
            circles[i].setPosition(pos);

            // Second set
            trails2[i].push_back(points2[i]);
            if (trails2[i].size() > max_trail_len) { trails2[i].pop_front(); }

            sf::Vector2f pos2 = camera.project(points2[i], window.getSize());
            circles2[i].setPosition(pos2);
        }

        // Clear window before drawing
        window.clear(sf::Color::Black);

        // Draw trails for first set
        for (std::size_t i = 0; i < n; ++i) {

            auto const& dq = trails[i];
            if (dq.size() < 2) { continue; }

            sf::VertexArray va(sf::PrimitiveType::LineStrip, dq.size());
            sf::Color   const base_color = circles[i].getFillColor();
            std::size_t const len        = dq.size();

            for (std::size_t j = 0; j < len; ++j) {

                float   const t     = static_cast<float>(j) / static_cast<float>(len - 1);
                uint8_t const alpha = static_cast<uint8_t>(20 + t * (220 - 20));

                va[j].position = camera.project(dq[j], window.getSize());
                va[j].color    = sf::Color(base_color.r, base_color.g, base_color.b, alpha);
            }

            window.draw(va);
        }

        // draw trails for second set (orange)
        for (std::size_t i = 0; i < n; ++i) {

            auto const& dq = trails2[i];
            if (dq.size() < 2) { continue; }

            sf::VertexArray   va(sf::PrimitiveType::LineStrip, dq.size());
            sf::Color   const base_color = circles2[i].getFillColor();
            std::size_t const len        = dq.size();

            for (std::size_t j = 0; j < len; ++j) {

                float   const t     = static_cast<float>(j) / static_cast<float>(len - 1);
                uint8_t const alpha = static_cast<uint8_t>(20 + t * (220 - 20));

                va[j].position = camera.project(dq[j], window.getSize());
                va[j].color    = sf::Color(base_color.r, base_color.g, base_color.b, alpha);
            }

            window.draw(va);
        }

        // Display drawn objects
        window.display();
    }

    return 0;
}