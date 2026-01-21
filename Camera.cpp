//
//  Camera.cpp
//  OpenGL Project
//  
//  Implementarea camerei FPS (First Person Shooter)
//  Include: Navigare Mouse/Tastatură, Matematică Vectorială, Coliziuni AABB
//

#include "Camera.hpp"

namespace gps {

    // --------------------------------------------------------------------------------------
    // --- SECȚIUNEA 1: INIȚIALIZARE ---
    // --------------------------------------------------------------------------------------

    // Constructorul Camerei
    // Inițializează poziția și calculează vectorii de orientare (Față, Dreapta, Sus)
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;

        // 1. Calculăm direcția "înainte" (Front)
        // Vectorul care pleacă din poziția camerei spre țintă
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);

        // 2. Calculăm vectorul "dreapta" (Right)
        // Produs vectorial între Front și World Up (axa Y - 0,1,0). 
        // Asta ne dă un vector perpendicular pe planul format de privire și axa verticală.
        this->cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));

        // 3. Recalculăm vectorul "sus" (Up) local al camerei
        // Produs vectorial între Dreapta și Față. Asta asigură că sistemul de axe al camerei este ortogonal.
        this->cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));
    }

    // --------------------------------------------------------------------------------------
    // --- SECȚIUNEA 2: ROTIRE ȘI VIZUALIZARE ---
    // --------------------------------------------------------------------------------------

    // Returnează Matricea de Vizualizare (View Matrix)
    // Această matrice este trimisă la Shader pentru a muta toată lumea relativ la ochiul camerei.
    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    // Actualizează orientarea camerei bazat pe mișcarea mouse-ului
    // pitch = rotație pe axa X (sus-jos)
    // yaw   = rotație pe axa Y (stânga-dreapta)
    void Camera::rotate(float pitch, float yaw) {
        glm::vec3 front;

        // Matematica Euler Angles: Convertim unghiurile sferice în vector cartezian (x, y, z)
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

        this->cameraFrontDirection = glm::normalize(front);

        // După ce s-a schimbat direcția "înainte", trebuie să recalculăm "dreapta" și "sus"
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));
    }

    // --------------------------------------------------------------------------------------
    // --- SECȚIUNEA 3: SISTEMUL DE COLIZIUNI (HELPER FUNCTIONS) ---
    // --------------------------------------------------------------------------------------

    // Funcție internă (nu face parte din clasă, doar ajută la move)
    // Returnează TRUE dacă poziția "newPos" este invalidă (intri în zid sau ieși din hartă)
    bool checkCollision(glm::vec3 newPos) {

        // --- A. LIMITELE SCENEI (Granițele Lumii) ---
        // Verificăm dacă jucătorul încearcă să iasă din zona randată

        // Limite pe axa X (Lățime)
        if (newPos.x < -480.0f || newPos.x > 510.0f) {
            return true; // Coliziune cu marginea hărții X
        }

        // Limite pe axa Z (Adâncime)
        if (newPos.z < -525.0f || newPos.z > 470.0f) {
            return true; // Coliziune cu marginea hărții Z
        }

        // --- B. OBIECTE SOLIDE (Bounding Boxes) ---
        // Verificăm dacă suntem în interiorul unor cutii definite manual

        // 1. CASA
        // Coordonate determinate manual cu tasta Z
        bool inHouseX = (newPos.x >= -192.31f) && (newPos.x <= -75.12f);
        bool inHouseZ = (newPos.z >= -207.14f) && (newPos.z <= 31.05f);

        if (inHouseX && inHouseZ) {
            return true; // Coliziune detectată cu CASA
        }

        // Poți adăuga aici alte obiecte (Fântână, Gard, etc.)
        // Exemplu:
        // if ((newPos.x > 10 && newPos.x < 20) && (newPos.z > 5 && newPos.z < 15)) return true;

        return false; // Nicio coliziune, poziția este validă
    }

    // --------------------------------------------------------------------------------------
    // --- SECȚIUNEA 4: MIȘCARE ȘI POZIȚIONARE ---
    // --------------------------------------------------------------------------------------

    // Procesează mișcarea din tastatură (WASD)
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        // PASUL 1: Salvăm poziția curentă (backup)
        // Dacă noua poziție e invalidă, ne întoarcem aici.
        glm::vec3 originalPosition = cameraPosition;

        // PASUL 2: Calculăm noua poziție teoretică
        switch (direction) {
        case MOVE_FORWARD:
            cameraPosition += cameraFrontDirection * speed;
            break;
        case MOVE_BACKWARD:
            cameraPosition -= cameraFrontDirection * speed;
            break;
        case MOVE_RIGHT:
            cameraPosition += cameraRightDirection * speed;
            break;
        case MOVE_LEFT:
            cameraPosition -= cameraRightDirection * speed;
            break;
        }

        // PASUL 3: Verificări Fizice & Coliziuni

        // A. Gravitație / Sol
        // Nu lăsăm camera să intre sub pământ (y < 2.0f)
        if (cameraPosition.y < 2.0f) {
            cameraPosition.y = 2.0f;
        }

        // B. Obstacole
        // Dacă funcția checkCollision zice că am intrat într-un obiect...
        if (checkCollision(cameraPosition)) {
            // ...anulăm mișcarea resetând poziția la cea salvată
            cameraPosition = originalPosition;
        }
    }

    // Teleportează camera instantaneu (folosit pentru Turul Automat)
    void Camera::setPosition(glm::vec3 position, glm::vec3 target) {
        this->cameraPosition = position;
        this->cameraTarget = target;

        // Recalculăm toți vectorii pentru noua poziție
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        this->cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        this->cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));
    }

}