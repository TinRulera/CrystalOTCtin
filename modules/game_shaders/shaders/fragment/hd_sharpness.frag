uniform sampler2D u_Tex0;
uniform vec2 u_Resolution;
uniform vec4 u_Color;
uniform float u_Opacity;
varying vec2 v_TexCoord;

void main()
{
    vec2 stepSize = 1.0 / max(u_Resolution, vec2(1.0));
    vec4 c = texture2D(u_Tex0, v_TexCoord);
    vec3 n = texture2D(u_Tex0, v_TexCoord + vec2(0.0, stepSize.y)).rgb;
    vec3 s = texture2D(u_Tex0, v_TexCoord - vec2(0.0, stepSize.y)).rgb;
    vec3 e = texture2D(u_Tex0, v_TexCoord + vec2(stepSize.x, 0.0)).rgb;
    vec3 w = texture2D(u_Tex0, v_TexCoord - vec2(stepSize.x, 0.0)).rgb;
    vec3 detail = clamp((c.rgb - (n+s+e+w)*0.25)*0.30, vec3(-0.035), vec3(0.035));
    gl_FragColor = vec4(clamp(c.rgb + detail, 0.0, 1.0), c.a) * u_Color;
    gl_FragColor.a *= u_Opacity;
}
