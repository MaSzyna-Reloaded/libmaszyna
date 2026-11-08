// The code of the sunlessnormalmap material type, for its shader (sunlessnormalmap.gdshader) and
// its variants (sunlessnormalmap_*.gdshader, MaszynaMaterialFactory.SHADER_VARIANTS), each of them
// with its own render_mode and defines

#include "res://addons/libmaszyna/materials/types/weather.gdshaderinc"

#ifdef MASZYNA_SPECGLOSS
#include "res://addons/libmaszyna/materials/types/specgloss.gdshaderinc"
#endif

uniform vec4 albedo : source_color;
uniform sampler2D texture_albedo : source_color, filter_linear_mipmap_anisotropic, repeat_enable;
uniform int transparency = 0;
uniform float alpha_scissor_threshold : hint_range(0.0, 1.0) = 0.5;
uniform ivec2 albedo_texture_size;
uniform float point_size : hint_range(0.1, 128.0, 0.1);

uniform sampler2D texture_normal : hint_roughness_normal, filter_linear_mipmap_anisotropic, repeat_enable;
uniform float normal_scale : hint_range(-16.0, 16.0);

uniform bool emission_enabled = false;
// the submodel self-illuminates while the light outside is below its threshold
// (opengl33renderer.cpp:3452 - Global.fLuminance < fLight); 2.0 lights it always
uniform float lights_on_threshold = 2.0;
global uniform float reloaded_light_level;
// how bright self-illumination is drawn, of the setting (MaszynaMaterialManager)
global uniform float maszyna_selfillum_energy;
uniform vec4 emission_color : source_color = vec4(1.0);
uniform float emission_energy : hint_range(0.0, 16.0);


uniform vec3 uv1_scale;
uniform vec3 uv1_offset;
uniform vec3 uv2_scale;
uniform vec3 uv2_offset;

#include "res://addons/libmaszyna/materials/types/draw_behind.gdshaderinc"
#ifdef MASZYNA_ALPHA_BLEND
#include "res://addons/libmaszyna/materials/types/blended_cutout.gdshaderinc"
#endif

void vertex() {
	VERTEX = maszyna_draw_behind(VERTEX, MODEL_MATRIX, MAIN_CAM_INV_VIEW_MATRIX[3].xyz, draw_behind_depth);
	maszyna_weather_position = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	UV = UV * uv1_scale.xy + uv1_offset.xy;
}

void fragment() {
	vec2 base_uv = UV;

	vec4 albedo_tex = texture(texture_albedo, base_uv);
#ifdef MASZYNA_ALPHA_BLEND
	ALPHA = albedo_tex.a;
	if (maszyna_blended_cut(albedo_tex.a)) {
		discard;
	}
#endif
	if (transparency == 2 && albedo_tex.a < alpha_scissor_threshold) {
		discard;
	}
	ALBEDO = albedo.rgb * albedo_tex.rgb;

	// vegetation (grass, trees, crops): no specular, not even the sky reflection's grazing Fresnel -
	// operator's decision; the original lights it with texture luminance (mat_sunlessnormalmap.frag)
	SPECULAR = 0.0;
	METALLIC = 0.0;
	ROUGHNESS = 1.0;

	// Normal Map: Enabled
	NORMAL_MAP = texture(texture_normal, base_uv).rgb;
	NORMAL_MAP_DEPTH = normal_scale;

    if(emission_enabled && reloaded_light_level < lights_on_threshold) {
        EMISSION = emission_color.rgb * albedo.rgb * albedo_tex.rgb * emission_energy * maszyna_selfillum_energy;
    }

#ifdef MASZYNA_SPECGLOSS
	// reflection mask: the normal map's alpha (mat_sunlessnormalmap_specgloss.frag:118)
	float specgloss_specular;
	float specgloss_metallic;
	float specgloss_roughness;
	evaluate_specgloss(
			texture(specgloss_texture, base_uv), texture(texture_normal, base_uv).a, specgloss_specular, specgloss_metallic, specgloss_roughness);
	SPECULAR = specgloss_specular;
	METALLIC = specgloss_metallic;
	ROUGHNESS = specgloss_roughness;
#endif
#ifndef MASZYNA_ALPHA_BLEND
	maszyna_weather_mapped(ALBEDO, ROUGHNESS, NORMAL, NORMAL_MAP_DEPTH, NORMAL_MAP, TANGENT, BINORMAL, INV_VIEW_MATRIX, VIEW_MATRIX,
			maszyna_weather_position);
#endif
}
