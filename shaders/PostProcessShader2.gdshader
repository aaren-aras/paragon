shader_type spatial;
render_mode diffuse_toon, specular_toon;

uniform sampler2D charcoal_scratch_tex : source_color;

void fragment() {
    // Basic texture/color setups
    ALBEDO = vec3(0.9); // Paper-white base
}

void light() {
    // Calculate standard diffuse light intensity
    float NdotL = dot(NORMAL, LIGHT);
    float light_intensity = smoothstep(0.0, 0.1, NdotL);
    
    // Read the charcoal texture based on screen or object UVs
    vec3 scratch = texture(charcoal_scratch_tex, SCREEN_UV * 2.0).rgb;
    
    // In shadowed areas, blend in the dark charcoal texture instead of pure black
    vec3 shadow_color = mix(vec3(0.1), scratch, 0.5); 
    
    DIFFUSE_LIGHT += mix(shadow_color, LIGHT_COLOR, light_intensity);
}