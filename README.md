# 🌲 OpenGL Night Forest Simulation

![OpenGL](https://img.shields.io/badge/OpenGL-4.1-green.svg)
![C++](https://img.shields.io/badge/Language-C%2B%2B-blue.svg)
![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey.svg)
![License](https://img.shields.io/badge/License-MIT-orange.svg)

> An immersive 3D graphics simulation of a forest environment at night, built from scratch using C++ and the OpenGL 4.1 Core Profile. The project demonstrates advanced rendering techniques including dynamic lighting, shadow mapping, atmospheric effects, and collision detection.

---

## 📸 Preview

![Project Screenshot](https://via.placeholder.com/800x400?text=Insert+Gameplay+Screenshot+Here)

---

## 🚀 Project Overview

Developed as a final project for the **Graphical Processing Systems** course, this application serves as a minimalist graphics engine capable of rendering complex scenes (imported from Blender).

Unlike static scene viewers, this application offers a "First Person" exploration experience, allowing the user to navigate a dense forest, interact with weather systems, and utilize a dynamic flashlight to illuminate the environment.

---

## ✨ Key Features

### 💡 Advanced Lighting (Phong Model)
- **Directional Light:** Simulates moonlight/sunlight, projecting dynamic shadows across the entire map.
- **Point Lights:** Localized light sources (e.g., red beacon) with physically based attenuation.
- **High-Power Spotlight:** A custom implementation of a tactical flashlight. I modified the standard attenuation formula to use extremely low quadratic factors, allowing the beam to penetrate deep into the forest darkness.

### 🌑 Dynamic Shadows
- **Shadow Mapping:** Implemented using a two-pass rendering system (Depth Map Pass & Scene Render Pass).
- **PCF (Percentage Closer Filtering):** Optimized shadow edges by sampling neighboring texels, resulting in soft, realistic shadows instead of jagged, pixelated edges.

### 🌧️ Atmospheric & Weather Effects
- **Rain Particle System:** Procedural generation of 50,000 rain particles animated on the CPU. The system includes wind simulation (X-axis offset) and cyclic resetting upon ground contact.
- **Volumetric Fog:** Distance-based fog calculated in the Fragment Shader using an exponential decay function, adding depth and atmosphere to the scene.
- **Skybox:** High-resolution cubemap rendering for a seamless night sky.

### 🎥 Camera & Navigation
- **FPS Camera:** Full freedom of movement (WASD + Mouse Look).
- **Cinematic Tour:** An automated "Drone Mode" that flies the camera along a calculated elliptical path around the scene boundaries, focusing on the center.
- **Collision System (AABB):** A custom **Axis-Aligned Bounding Box** system that prevents the camera from clipping through buildings (e.g., the house) or exiting the map boundaries.

---

## 🎮 Controls

| Key | Action |
| :--- | :--- |
| **W, A, S, D** | Move Camera (Forward, Left, Back, Right) |
| **Mouse** | Look around (Pitch / Yaw) |
| **F** | 🔦 Toggle Flashlight (Spotlight) |
| **4** | 🌧️ Toggle Rain |
| **5** | 🌫️ Toggle Fog |
| **6** | 🚁 Toggle Cinematic Tour (Auto-pilot) |
| **M** | 🛠️ Debug: View Shadow Depth Map |
| **1, 2, 3** | Rendering Modes: Wireframe, Points, Solid |
| **J, L** | Rotate the Directional Light (Sun/Moon) around the scene |
| **ESC** | Exit Application |

---

## 🛠️ Tech Stack

* **Language:** C++
* **Graphics API:** OpenGL 4.1 Core Profile
* **Windowing:** GLFW
* **Extensions:** GLEW
* **Math:** GLM (OpenGL Mathematics)
* **Asset Loading:** TinyObjLoader (Models), stb_image (Textures)

---

## 🧩 Technical Implementation Details

### 1. Collision Detection (AABB)
To maintain high performance in a scene with thousands of polygons, I avoided per-triangle collision. Instead, I implemented a geometric boundary check:

```cpp
bool checkCollision(glm::vec3 newPos) {
    // Check map boundaries
    if (newPos.x < -480.0f || newPos.x > 510.0f) return true;
    
    // Check House Bounding Box
    bool inHouseX = (newPos.x >= -192.31f) && (newPos.x <= -75.12f);
    bool inHouseZ = (newPos.z >= -207.14f) && (newPos.z <= 31.05f);
    
    if (inHouseX && inHouseZ) return true;
    
    return false;
}
```

### 2. Spotlight Optimization
Standard OpenGL spotlights fade too quickly. To simulate a powerful searchlight in a dark forest, I adjusted the attenuation in the Fragment Shader:

```glsl
// Extremely low coefficients allow light to travel hundreds of units
float att = 1.0 / (1.0f + 0.002f * distance + 0.00005f * (distance * distance));
```

### 3. Rain Rendering
Rain is rendered using `GL_LINES`. Positions are updated in a `std::vector` on the CPU and sent to the GPU via `glBufferSubData`. Wind is simulated by adding a slight X-axis drift to the falling Y-axis movement.

---

## 📥 Build & Run

Clone the repository:

```bash
git clone https://github.com/your-username/OpenGL-NightForest.git
```

Open Project:
- Open the `.sln` file in **Visual Studio 2019/2022**.

Check Dependencies:
- Ensure **GLEW**, **GLFW**, and **GLM** are correctly linked in the project properties.

Run:
- Select **Release** or **Debug (x64)** configuration and run the application.

---

## 🔜 Future Improvements

- [ ] Add 3D Spatial Audio (OpenAL) for rain and footsteps.
- [ ] Implement "Terrain Following" so the camera automatically adjusts to ground height.
- [ ] Add animated models (e.g., wind turbines or animals).
- [ ] Support for multiple point light sources.

---

## 📜 License

This project is licensed under the **MIT License** – see the `LICENSE` file for details.

---

Project created by **Francesco Maxim**
