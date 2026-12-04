// =============================================================================
//  VERTEX SHADER: runs once for every vertex (corner) of the quad.
//  Its job: take the vertex position from the VBO and output where it lands
//  on screen (gl_Position, in "clip space" where the screen is -1..+1).
// =============================================================================
#version 330 core

// Inputs that come from the VBO. "location = 0/1" matches the numbers we pass
// to glVertexAttribPointer / glEnableVertexAttribArray in SpriteRenderer.cpp.
layout (location = 0) in vec2 aPos;   // corner position, unit quad -0.5..+0.5
layout (location = 1) in vec2 aUV;    // texture coordinate, 0..1

// Uniforms are values we set from C++ that stay the same for the whole draw.
uniform mat4 uModel;       // object -> world   (position, rotation, size)
uniform mat4 uView;        // world  -> camera  (moves the world opposite to the camera)
uniform mat4 uProjection;  // camera -> clip    (orthographic: world units -> -1..+1)
uniform vec2 uUVScale;     // >1 makes the texture repeat (used for the ground)

// Output passed (and interpolated across the triangle) to the fragment shader.
out vec2 vUV;

void main()
{
    vUV = aUV * uUVScale;
    // Read right to left: model first, then view, then projection.
    gl_Position = uProjection * uView * uModel * vec4(aPos, 0.0, 1.0);
}
