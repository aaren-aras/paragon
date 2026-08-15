//shader_type spatial;
//render_mode unshaded; // Added to let your hand-drawn colors show up without engine shadow blocking
//
//uniform float size = 0.4;
//uniform float intensity = 0.7;
//uniform float frame_time = 0.17;
//uniform float wobble_amplitude = 0.03;
//
//uniform vec3 light_direction = vec3(-0.483, 0.866, -0.129);
//
//uniform sampler2D hatch : repeat_enable; // Ensure repeat is on so the tiling works
//uniform vec3 color : source_color = vec3(1.0);
//uniform float hatch_size = 1.0;
//
//void vertex() {
	//float rounded_time = round(TIME / frame_time) * frame_time;
	//
	//// Use the raw vertex position to calculate the wave factor
	//float waveX = cos(VERTEX.y * size + rounded_time * 2.0);
	//float waveY = cos(VERTEX.x * size + rounded_time * 3.0);
	//float waveZ = cos(VERTEX.z * size + rounded_time * 2.5);
	//
	//float heightX = sign(waveX) * pow(abs(waveX), 0.5) * wobble_amplitude * intensity;
	//float heightY = sign(waveY) * pow(abs(waveY), 0.5) * wobble_amplitude * intensity;
	//float heightZ = sign(waveZ) * pow(abs(waveZ), 0.5) * wobble_amplitude * intensity;
	//
	//// FIX: Apply the translation directly to the VERTEX, but keep the amplitude 
	//// tight. If parts still separate, we can shift the evaluation to view space:
	//VERTEX += vec3(heightX, heightY, heightZ);
//}
//
//void fragment() {
	//float rounded_time = round(TIME / frame_time) * frame_time;
	//
	//// Convert view space normal to world space to match light direction vector [00:08:53]
	//vec3 world_normal = mat3(INV_VIEW_MATRIX) * NORMAL;
	//float NdotL = dot(world_normal, normalize(light_direction));
	//
	//float mask = 1.0;
	//
	//// First shadow tier: Hatch pattern 1
	//if (NdotL < 0.5) {
		//float tex1 = texture(hatch, UV * hatch_size + vec2(rounded_time * 0.1)).r;
		//mask *= step(0.5, tex1); // Clean up the contrast for a starker ink look
	//} 
	//
	//// Second shadow tier: Cross-hatch pattern 2
	//if (NdotL < 0.1) {
		//float tex2 = texture(hatch, vec2(UV.x, -UV.y) * hatch_size - vec2(rounded_time * 0.1)).r;
		//mask *= step(0.5, tex2);
	//} 
	//
	//mask = clamp(mask, 0.0, 1.0);
	//
	//// Blend between your ink shadow (black) and base uniform color
	//ALBEDO = mix(vec3(0.0), color, mask);
//}

shader_type spatial;
render_mode unshaded; 

uniform float size = 0.4;
uniform float intensity = 0.2;       
uniform float wobble_amplitude = 0.02; // Tweak this in the inspector to scale down the speckle size
uniform float frame_time = 0.17;

uniform vec3 light_direction = vec3(-0.483, 0.866, -0.129);

uniform sampler2D hatch : repeat_enable; 
uniform vec3 color : source_color = vec3(1.0);
uniform float hatch_size = 1.0;

// A quick, high-frequency pseudo-random function to generate step noise on the GPU
vec3 hash33(vec3 p) {
	p = fract(p * vec3(443.8975, 397.2973, 491.1871));
	p += dot(p.xyz, p.yzx + 19.19);
	return fract(vec3(p.x * p.y, p.z * p.x, p.y * p.z));
}

void vertex() {
	// 1. Get our stepped frame time step
	float rounded_time = round(TIME / frame_time) * frame_time;
	
	// 2. Combine the vertex positions with time to create a seed for the random number generator
	// Multiplying by 'size' controls how localized or spread out the random chunks are
	vec3 noise_seed = floor(VERTEX * size) + vec3(rounded_time * 53.13);
	
	// 3. Generate a random 3D vector where X, Y, and Z are all distinct random values between 0.0 and 1.0
	vec3 raw_noise = hash33(noise_seed);
	
	// 4. Center the noise around 0.0 (so it shifts between -0.5 and +0.5) and scale it down
	vec3 random_offset = (raw_noise - vec3(0.5)) * wobble_amplitude * intensity;
	
	// 5. Apply the jagged, speckly offset directly
	VERTEX += random_offset;
}

void fragment() {
	float rounded_time = round(TIME / frame_time) * frame_time;
	
	vec3 world_normal = mat3(INV_VIEW_MATRIX) * NORMAL;
	float NdotL = dot(world_normal, normalize(light_direction));
	
	float mask = 1.0;
	
	// FIX: Use SCREEN_UV instead of local UV so the hatching acts like an overlay screen-tone sheet!
	// We multiply by an aspect-ratio adjustment so your texture tiling remains perfectly square.
	vec2 screen_hatch_uv = SCREEN_UV * hatch_size;
	screen_hatch_uv.x *= VIEWPORT_SIZE.x / VIEWPORT_SIZE.y; 

	// First shadow tier: Hatch pattern 1
	if (NdotL < 0.5) {
		// We use textureLod with 0.0 to keep the hand-drawn sketch lines sharp at a distance
		float tex1 = textureLod(hatch, screen_hatch_uv + vec2(rounded_time * 0.02), 0.0).r;
		mask *= step(0.4, tex1); 
	} 
	
	// Second shadow tier: Cross-hatch pattern 2 (rotated/flipped coordinates)
	if (NdotL < 0.1) {
		vec2 cross_uv = vec2(screen_hatch_uv.x, -screen_hatch_uv.y);
		float tex2 = textureLod(hatch, cross_uv - vec2(rounded_time * 0.02), 0.0).r;
		mask *= step(0.4, tex2);
	} 
	
	mask = clamp(mask, 0.0, 1.0);
	ALBEDO = mix(vec3(0.0), color, mask);
}