#version 330 core

uniform vec2 resolution;
uniform vec2 view_pos;
uniform float scale;
out vec4 out_col;
uniform int cutoff_iterations;


int mandelbrotIterations(vec2 c) {
    vec2 z = vec2(0.0, 0.0);
    
    for (int i = 0; i < cutoff_iterations; i++) {
        float x_temp = z.x * z.x - z.y * z.y + c.x;
        z.y = 2.0 * z.x * z.y + c.y;
        z.x = x_temp;
        
        if (dot(z, z) > 4.0) {
            return i;
        }
    }
    return cutoff_iterations;
}

void main() {
	vec2 frag_coord = 2 * (gl_FragCoord.xy / resolution) - 1.f;
	vec2 cacl_point = frag_coord / scale - view_pos / resolution;
	int iterations = mandelbrotIterations(cacl_point);
	if (iterations < cutoff_iterations) {
		float iterations_f = iterations;
		float intens = 0.85 * iterations_f / cutoff_iterations;
		out_col = vec4(0.15 + intens, 0.15 + intens, 0.1f, 0.0f);
	} else {
		out_col = vec4(0.0f, 0.0f, 0.0f, 1.0f);
	}
}