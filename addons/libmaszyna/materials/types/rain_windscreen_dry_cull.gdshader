// The rain_windscreen material type two-sided (MaterialOptions.cull_disabled) while nothing falls: a variant in a file of its own
// (MaszynaMaterialFactory.SHADER_VARIANTS, VARIANT_DRY), so that the export's shader baker bakes it
shader_type spatial;
render_mode blend_mix, cull_disabled, diffuse_burley, specular_schlick_ggx;

#define RAIN_WINDSCREEN_DRY
#include "res://addons/libmaszyna/materials/types/rain_windscreen.gdshaderinc"
