#include <iostream>
#include <cmath>
#include <sys/ioctl.h>
#include <unistd.h>
#include <vector>
#include <chrono>
#include <thread>

const float sizeMultiplier = 0.5f;

const float thetaSpacing = 0.07;
const float phiSpacing = 0.02;

const float R1 = 1;
const float R2 = 2;
const float K2 = 5;
const float pi = 3.14159265f;

std::vector<std::vector<char>> renderFrame(float a, float b, float K1, int screenWidth, int screenHeight);

int main() {
    // Get terminal size
    struct winsize ws;
    int screenWidth = 80;
    int screenHeight = 24;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        screenWidth = ws.ws_col;
        screenHeight = ws.ws_row;
    }

    float K1 = screenWidth * K2 * 3 / (8 * (R1 + R2)) * sizeMultiplier;

    float a = 0.0f, b = 0.0f;

    while (true) {
        auto output = renderFrame(a, b, K1, screenWidth, screenHeight);

        // Move cursor to top-left
        std::cout << "\x1b[H";

        // Print the frame
        for (int y = 0; y < screenHeight; y++) {
            for (int x = 0; x < screenWidth; x++) {
                std::cout << output[y][x];
            }
            std::cout << '\n';
        }

        std::cout.flush();

        a += 0.04f;
        b += 0.02f;

        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    return 0;
}

std::vector<std::vector<char>> renderFrame(float a, float b, float K1, int screenWidth, int screenHeight) {
    float cosA = cos(a), sinA = sin(a);
    float cosB = cos(b), sinB = sin(b);

    std::vector<std::vector<char>> output(screenHeight, std::vector<char>(screenWidth, ' '));
    std::vector<std::vector<float>> zBuffer(screenHeight, std::vector<float>(screenWidth, 0.0f));

    for (float theta = 0; theta < 2 * pi; theta += thetaSpacing) {
        float cosTheta = cos(theta), sinTheta = sin(theta);
        for (float phi = 0; phi < 2 * pi; phi += phiSpacing) {
            float cosPhi = cos(phi), sinPhi = sin(phi);

            float circleX = R2 + R1 * cosTheta;
            float circleY = R1 * sinTheta;

            float x = circleX * (cosB * cosPhi + sinA * sinB * sinPhi) - circleY * cosA * sinB;
            float y = circleX * (sinB * cosPhi - sinA * cosB * sinPhi) + circleY * cosA * cosB;
            float z = K2 + cosA * circleX * sinPhi + circleY * sinA;
            float ooz = 1 / z;

            int xp = static_cast<int>(screenWidth / 2 + K1 * ooz * x);
            int yp = static_cast<int>(screenHeight / 2 - K1 * ooz * y);

            float L = cosPhi * cosTheta * sinB - cosA * cosTheta * sinPhi - sinA * sinTheta + cosB * (cosA * sinTheta - cosTheta * sinA * sinPhi);
            if (L > 0 && yp >= 0 && yp < screenHeight && xp >= 0 && xp < screenWidth) {
                if (ooz > zBuffer[yp][xp]) {
                    zBuffer[yp][xp] = ooz;
                    int luminanceIndex = static_cast<int>(L * 8);
                    if (luminanceIndex > 11) luminanceIndex = 11;
                    output[yp][xp] = ".,-~:;=!*#$@"[luminanceIndex];
                }
            }
        }
    }

    return output;
}
