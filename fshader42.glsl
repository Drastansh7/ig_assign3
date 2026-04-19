#version 150

in  vec3 fN;
in  vec3 fE;
in  vec3 fPosEye;
in  vec4 fColorVert;

out vec4 fColor;

uniform int draw_kind;

// 0 = normal vertex color, 1 = fixed shadow color
uniform int unlit_color_mode;
uniform vec4 shadow_color_u;

uniform vec4 global_ambient;

uniform vec4 dir_ambient;
uniform vec4 dir_diffuse;
uniform vec4 dir_specular;
uniform vec4 light_dir_eye;

uniform vec4 pos_ambient;
uniform vec4 pos_diffuse;
uniform vec4 pos_specular;
uniform vec4 light_pos_eye;

uniform vec3 spot_dir_eye;
uniform int  pos_light_spot;
uniform float spot_cutoff_cos;
uniform float spot_exponent;

uniform float att_const;
uniform float att_linear;
uniform float att_quad;

uniform vec4 mat_ambient;
uniform vec4 mat_diffuse;
uniform vec4 mat_specular;
uniform float mat_shininess;

vec3 directional_contrib(vec3 N, vec3 E, vec3 Lvec, vec4 amb, vec4 diff, vec4 spec)
{
    vec3 L = normalize(Lvec);
    vec3 H = normalize(L + E);
    float Kd = max(dot(L, N), 0.0);
    float Ks = pow(max(dot(N, H), 0.0), mat_shininess);
    if (Kd <= 0.0) Ks = 0.0;
    vec3 ambient  = amb.xyz  * mat_ambient.xyz;
    vec3 diffuse  = diff.xyz * mat_diffuse.xyz * Kd;
    vec3 specular = spec.xyz * mat_specular.xyz * Ks;
    return ambient + diffuse + specular;
}

vec3 positional_contrib(vec3 N, vec3 E, vec3 surf_eye)
{
    vec4 lp = light_pos_eye;
    vec3 Lpos = lp.xyz / lp.w;
    vec3 Lvec = Lpos - surf_eye;
    float d = length(Lvec);
    vec3 L = Lvec / d;

    float att = 1.0 / (att_const + att_linear * d + att_quad * d * d);

    float spotFactor = 1.0;
    if (pos_light_spot != 0) {
        vec3 F = normalize(surf_eye - Lpos);
        vec3 axis = normalize(spot_dir_eye);
        float sd = dot(F, axis);
        if (sd < spot_cutoff_cos)
            spotFactor = 0.0;
        else
            spotFactor = pow(sd, spot_exponent);
    }

    vec3 H = normalize(L + E);
    float Kd = max(dot(L, N), 0.0);
    float Ks = pow(max(dot(N, H), 0.0), mat_shininess);
    if (Kd <= 0.0) Ks = 0.0;

    vec3 ambient  = pos_ambient.xyz  * mat_ambient.xyz;
    vec3 diffuse  = pos_diffuse.xyz * mat_diffuse.xyz * Kd;
    vec3 specular = pos_specular.xyz * mat_specular.xyz * Ks;

    return (ambient + diffuse + specular) * att * spotFactor;
}

void main()
{
    if (draw_kind == 0) {
        if (unlit_color_mode != 0)
            fColor = shadow_color_u;
        else
            fColor = fColorVert;
        return;
    }

    vec3 N = normalize(fN);
    vec3 E = normalize(fE);

    vec3 shade = global_ambient.xyz * mat_ambient.xyz;

    vec3 L_dir = -normalize(light_dir_eye.xyz);
    shade += directional_contrib(N, E, L_dir, dir_ambient, dir_diffuse, dir_specular);

    shade += positional_contrib(N, E, fPosEye);

    fColor = vec4(shade, 1.0);
}
