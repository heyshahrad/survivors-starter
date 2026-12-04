// =============================================================================
//  FRAGMENT SHADER: runs once for every pixel the triangles cover.
//  Its job: decide the final colour of that pixel.
// =============================================================================
#version 330 core

in vec2 vUV;                  // interpolated from the vertex shader
out vec4 FragColor;           // the colour written to the screen

uniform sampler2D uTexture;   // the texture bound to texture unit 0
uniform vec4 uTint;           // multiply colour, e.g. flash red when hit

void main()
{
    vec4 texel = texture(uTexture, vUV);   // sample the texture at this UV
    FragColor = texel * uTint;
    // Fully transparent pixels are thrown away, so the corners of round
    // sprites don't hide whatever was drawn behind them.
    if (FragColor.a < 0.01) discard;
}
