#version 410 core

out vec4 fColor;

void main()
{
    // Culoarea ploii (alb cu transparență ușoară dacă ai blend activat, sau gri deschis)
    fColor = vec4(0.8f, 0.8f, 0.9f, 1.0f); 
}