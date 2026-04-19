#version 150

in  vec3 vPosition;
in  vec3 vNormalFlat;
in  vec3 vNormalSmooth;
in  vec3 vColor;

out vec3 fN;
out vec3 fE;
out vec3 fPosEye;
out vec4 fColorVert;

uniform mat4 model_view;
uniform mat4 projection;
uniform mat3 normal_matrix;

// 0 = flat colors, 1 = lit
uniform int draw_kind;

// which normals to use on the sphere (ground ignores this)
uniform int sphere_normal_mode;

void main()
{
    vec4 vPosition4 = vec4(vPosition, 1.0);

    if (draw_kind == 0) {
        gl_Position = projection * model_view * vPosition4;
        fColorVert = vec4(vColor, 1.0);
        fN = vec3(0.0);
        fE = vec3(0.0);
        fPosEye = vec3(0.0);
        return;
    }

    vec3 vNorm = vNormalFlat;
    if (sphere_normal_mode == 2)
        vNorm = vNormalSmooth;
    else if (sphere_normal_mode == 1)
        vNorm = vNormalFlat;

    vec4 pos_eye = model_view * vPosition4;
    gl_Position = projection * pos_eye;

    fN = normalize(normal_matrix * vNorm);
    fE = -pos_eye.xyz;
    fPosEye = pos_eye.xyz;
    fColorVert = vec4(0.0);
}
