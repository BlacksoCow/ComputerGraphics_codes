#version 330

uniform struct LightInfo {
  vec4 Position;   // Light position in eye coords
  vec3 La;         // Ambient light intesity
  vec3 L;          // Direct light intensity
  vec4 light_attenuation_factors; // compute this effect only if w != 0.0f
  vec3 Spot_direction; // Spot direction in eye coords
  float Spot_cutoff_angle; // in degrees in [0, 90]
  float Spot_exponent;
} Light;

uniform struct MaterialInfo {
  vec3 Ka;            // Ambient reflectivity
  vec3 Kd;            // Diffuse reflectivity
  vec3 Ks;            // Specular reflectivity
  float Shininess;    // Specular shininess factor
} Material;

uniform bool use_halfway_vector;
uniform bool apply_spot_light;
uniform bool apply_light_attenuation;
uniform bool u_flag_texture_mapping;
uniform sampler2D u_base_texture;
uniform float u_alpha;

uniform bool u_rim_enabled;
uniform vec3 u_rim_color;
uniform bool u_dissolve_enabled;
uniform float u_dissolve_threshold;
uniform vec3 u_dissolve_edge_color;


in vec3 Position_EC;
in vec3 Normal_EC;
in vec2 v_tex_coord;

layout(location = 0) out vec4 FragColor;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec3 p) {
    vec2 q = p.xy * 0.05 + p.z * 0.03;
    vec2 i = floor(q);
    vec2 f = fract(q);
    float a = hash(i);
    float b = hash(i + vec2(1,0));
    float c = hash(i + vec2(0,1));
    float d = hash(i + vec2(1,1));
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(a,b,u.x), mix(c,d,u.x), u.y);
}

vec3 PhongShading(vec3 position, vec3 n, vec3 kd, vec3 ka) {  
    vec3 color_sum = Light.La * ka;
    vec3 light_vec = Light.Position.xyz - position;
    vec3 s = normalize(Light.Position.xyz - position);
    vec3 diffuse = vec3(0.0);
    vec3 spec = vec3(0.0);
    float local_scale_factor = 1.0;

    if (apply_spot_light) {
	    float Spot_cutoff_angle = clamp(Light.Spot_cutoff_angle, 0.0, 90.0);
	    vec3 spot_dir = normalize(Light.Spot_direction);

	    float tmp_float = dot(-s, spot_dir);
	    if (tmp_float >= cos(radians(Spot_cutoff_angle))) {
		    local_scale_factor = pow(tmp_float, Light.Spot_exponent);
	    }
	    else {
		    local_scale_factor = 0.0;
        }
    }
    if (local_scale_factor > 0.0) {
        float sDotN = max(dot(s, n), 0.0);
        if(sDotN > 0.0) {
            diffuse = kd * sDotN;
            vec3 v = normalize(-position.xyz);
            if (use_halfway_vector) {
                vec3 h = normalize(s + v);
                spec = Material.Ks * pow(max(dot(n, h), 0.0), Material.Shininess);
            }
            else {
                vec3 r = reflect(-s, n);
                spec = Material.Ks * pow(max(dot(r, v), 0.0), Material.Shininess);
            }
        }
    }
    float light_attenuation = 1.0f;
    if (apply_light_attenuation) {
        vec4 tmp_vec4;
        tmp_vec4.x = 1.0f;
        tmp_vec4.z = dot(light_vec, light_vec);
        tmp_vec4.y = sqrt(tmp_vec4.z);
        tmp_vec4.w = 0.0f;
        light_attenuation = min(1.0f, 1.0f / dot(tmp_vec4, Light.light_attenuation_factors));
    }
    color_sum += Light.L * (diffuse + spec) * local_scale_factor * light_attenuation;
    return color_sum;
}

void main() {
     if (u_dissolve_enabled) {
        float n = noise(Position_EC);
        if (n < u_dissolve_threshold) discard;
    }

    vec3 kd = Material.Kd;
    vec3 ka = Material.Ka;
    if (u_flag_texture_mapping) {
        vec3 tex = texture(u_base_texture, v_tex_coord).rgb;
        kd = tex; ka = tex;
    }
    vec3 color = PhongShading(Position_EC, normalize(Normal_EC), kd, ka);

    if (u_rim_enabled) {
        vec3 n = normalize(Normal_EC);
        vec3 v = normalize(-Position_EC);
        float rim = 1.0 - max(dot(n, v), 0.0);
        rim = pow(rim, 3.0);
        color += u_rim_color * rim;
    }

    if (u_dissolve_enabled) {
        float n = noise(Position_EC);
        if (n < u_dissolve_threshold + 0.05)
            color = mix(u_dissolve_edge_color, color, (n - u_dissolve_threshold) / 0.05);
    }
    FragColor = vec4(color, u_alpha);
}