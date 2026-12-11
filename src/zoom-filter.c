/*
 * obs-zoom-filter – Content Zoom (mask-safe) for OBS Studio
 * Copyright (C) 2026 rawkhawk0663
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <https://www.gnu.org/licenses/>
 */

/*
 * Inhalts-Zoom (maskenfest) – OBS-Studio-Videofilter
 *
 * Vergroessert oder verkleinert den BILDINHALT einer Quelle, ohne die
 * Groesse der Quelle zu aendern. Filter, die in der Filterliste DARUNTER
 * liegen (z. B. "Bildmaske/Überblendung"), sehen also immer ein Bild in
 * derselben Groesse und bleiben unveraendert an ihrem Platz.
 */

#include <obs-module.h>
#include <graphics/vec2.h>
#include <math.h>
#include <plugin-support.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

#define S_ZOOM "zoom"
#define S_CENTER_X "center_x"
#define S_CENTER_Y "center_y"
#define S_KEEP_INSIDE "keep_inside"
#define S_EDGE_MODE "edge_mode"
#define S_SMOOTHING "smoothing"
#define S_HOTKEY_STEP "hotkey_step"

#define ZOOM_MIN 0.1f
#define ZOOM_MAX 10.0f

enum edge_mode {
	EDGE_TRANSPARENT = 0,
	EDGE_BLACK = 1,
	EDGE_EXTEND = 2,
};

struct zoom_filter {
	obs_source_t *context;

	gs_effect_t *effect;
	gs_eparam_t *param_scale;
	gs_eparam_t *param_offset;
	gs_eparam_t *param_edge;

	/* Zielwerte (aus den Einstellungen) */
	float target_zoom;
	float target_x; /* 0..1 */
	float target_y; /* 0..1 */

	/* aktuelle, ggf. geglaettete Werte */
	float cur_zoom;
	float cur_x;
	float cur_y;
	bool initialized;

	bool keep_inside;
	int edge_mode;
	float smoothing; /* Sekunden */
	float hotkey_step;

	obs_hotkey_id hk_in;
	obs_hotkey_id hk_out;
	obs_hotkey_id hk_reset;
};

static float clampf(float v, float lo, float hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

static const char *zoom_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("ZoomFilter");
}

/* ------------------------------------------------------------------ */
/* Einstellungen                                                       */
/* ------------------------------------------------------------------ */

static void zoom_update(void *data, obs_data_t *settings)
{
	struct zoom_filter *f = data;

	f->target_zoom = (float)clampf((float)obs_data_get_double(settings, S_ZOOM), ZOOM_MIN, ZOOM_MAX);
	f->target_x = (float)obs_data_get_double(settings, S_CENTER_X) / 100.0f;
	f->target_y = (float)obs_data_get_double(settings, S_CENTER_Y) / 100.0f;
	f->keep_inside = obs_data_get_bool(settings, S_KEEP_INSIDE);
	f->edge_mode = (int)obs_data_get_int(settings, S_EDGE_MODE);
	f->smoothing = (float)obs_data_get_double(settings, S_SMOOTHING);
	f->hotkey_step = (float)obs_data_get_double(settings, S_HOTKEY_STEP);

	if (!f->initialized) {
		f->cur_zoom = f->target_zoom;
		f->cur_x = f->target_x;
		f->cur_y = f->target_y;
		f->initialized = true;
	}
}

static void zoom_defaults(obs_data_t *settings)
{
	obs_data_set_default_double(settings, S_ZOOM, 1.0);
	obs_data_set_default_double(settings, S_CENTER_X, 50.0);
	obs_data_set_default_double(settings, S_CENTER_Y, 50.0);
	obs_data_set_default_bool(settings, S_KEEP_INSIDE, true);
	obs_data_set_default_int(settings, S_EDGE_MODE, EDGE_TRANSPARENT);
	obs_data_set_default_double(settings, S_SMOOTHING, 0.25);
	obs_data_set_default_double(settings, S_HOTKEY_STEP, 1.10);
}

static obs_properties_t *zoom_properties(void *data)
{
	UNUSED_PARAMETER(data);
	obs_properties_t *props = obs_properties_create();
	obs_property_t *p;

	obs_properties_add_text(props, "info", obs_module_text("Info"), OBS_TEXT_INFO);

	obs_properties_add_float_slider(props, S_ZOOM, obs_module_text("Zoom"), ZOOM_MIN, ZOOM_MAX, 0.01);
	obs_properties_add_float_slider(props, S_CENTER_X, obs_module_text("CenterX"), 0.0, 100.0, 0.1);
	obs_properties_add_float_slider(props, S_CENTER_Y, obs_module_text("CenterY"), 0.0, 100.0, 0.1);
	obs_properties_add_bool(props, S_KEEP_INSIDE, obs_module_text("KeepInside"));

	p = obs_properties_add_list(props, S_EDGE_MODE, obs_module_text("EdgeMode"), OBS_COMBO_TYPE_LIST,
				    OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, obs_module_text("Edge.Transparent"), EDGE_TRANSPARENT);
	obs_property_list_add_int(p, obs_module_text("Edge.Black"), EDGE_BLACK);
	obs_property_list_add_int(p, obs_module_text("Edge.Extend"), EDGE_EXTEND);

	obs_properties_add_float_slider(props, S_SMOOTHING, obs_module_text("Smoothing"), 0.0, 5.0, 0.05);
	obs_properties_add_float_slider(props, S_HOTKEY_STEP, obs_module_text("HotkeyStep"), 1.01, 2.0, 0.01);

	return props;
}

/* ------------------------------------------------------------------ */
/* Hotkeys                                                             */
/* ------------------------------------------------------------------ */

static void zoom_apply_hotkey(struct zoom_filter *f, double new_zoom, bool reset)
{
	obs_data_t *s = obs_data_create();
	obs_data_set_double(s, S_ZOOM, clampf((float)new_zoom, ZOOM_MIN, ZOOM_MAX));
	if (reset) {
		obs_data_set_double(s, S_CENTER_X, 50.0);
		obs_data_set_double(s, S_CENTER_Y, 50.0);
	}
	/* Geht ueber die Einstellungen, damit der Wert gespeichert wird
	 * und im Eigenschaften-Fenster sichtbar ist. */
	obs_source_update(f->context, s);
	obs_data_release(s);
}

static void hotkey_zoom_in(void *data, obs_hotkey_id id, obs_hotkey_t *hk, bool pressed)
{
	UNUSED_PARAMETER(id);
	UNUSED_PARAMETER(hk);
	struct zoom_filter *f = data;
	if (pressed)
		zoom_apply_hotkey(f, f->target_zoom * f->hotkey_step, false);
}

static void hotkey_zoom_out(void *data, obs_hotkey_id id, obs_hotkey_t *hk, bool pressed)
{
	UNUSED_PARAMETER(id);
	UNUSED_PARAMETER(hk);
	struct zoom_filter *f = data;
	if (pressed)
		zoom_apply_hotkey(f, f->target_zoom / f->hotkey_step, false);
}

static void hotkey_reset(void *data, obs_hotkey_id id, obs_hotkey_t *hk, bool pressed)
{
	UNUSED_PARAMETER(id);
	UNUSED_PARAMETER(hk);
	struct zoom_filter *f = data;
	if (pressed)
		zoom_apply_hotkey(f, 1.0, true);
}

/* ------------------------------------------------------------------ */
/* Lebenszyklus                                                        */
/* ------------------------------------------------------------------ */

static void zoom_destroy(void *data)
{
	struct zoom_filter *f = data;

	obs_hotkey_unregister(f->hk_in);
	obs_hotkey_unregister(f->hk_out);
	obs_hotkey_unregister(f->hk_reset);

	if (f->effect) {
		obs_enter_graphics();
		gs_effect_destroy(f->effect);
		obs_leave_graphics();
	}
	bfree(f);
}

static void *zoom_create(obs_data_t *settings, obs_source_t *context)
{
	struct zoom_filter *f = bzalloc(sizeof(struct zoom_filter));
	f->context = context;

	char *path = obs_module_file("zoom.effect");
	obs_enter_graphics();
	f->effect = gs_effect_create_from_file(path, NULL);
	if (f->effect) {
		f->param_scale = gs_effect_get_param_by_name(f->effect, "uv_scale");
		f->param_offset = gs_effect_get_param_by_name(f->effect, "uv_offset");
		f->param_edge = gs_effect_get_param_by_name(f->effect, "edge_mode");
	}
	obs_leave_graphics();

	if (!f->effect)
		blog(LOG_ERROR, "[obs-zoom-filter] could not load shader: %s", path ? path : "(null)");
	bfree(path);

	f->hk_in = obs_hotkey_register_source(context, "ContentZoom.In", obs_module_text("Hotkey.ZoomIn"),
					      hotkey_zoom_in, f);
	f->hk_out = obs_hotkey_register_source(context, "ContentZoom.Out", obs_module_text("Hotkey.ZoomOut"),
					       hotkey_zoom_out, f);
	f->hk_reset = obs_hotkey_register_source(context, "ContentZoom.Reset", obs_module_text("Hotkey.Reset"),
						 hotkey_reset, f);

	zoom_update(f, settings);
	return f;
}

/* ------------------------------------------------------------------ */
/* Animation + Rendern                                                 */
/* ------------------------------------------------------------------ */

static void zoom_tick(void *data, float seconds)
{
	struct zoom_filter *f = data;

	if (f->smoothing <= 0.001f) {
		f->cur_zoom = f->target_zoom;
		f->cur_x = f->target_x;
		f->cur_y = f->target_y;
		return;
	}

	/* exponentielle Glaettung, unabhaengig von der Framerate */
	float t = 1.0f - expf(-seconds * 4.0f / f->smoothing);

	/* Zoom im logarithmischen Raum interpolieren -> gleichmaessiges Zoomgefuehl */
	float lz = logf(f->cur_zoom);
	lz += (logf(f->target_zoom) - lz) * t;
	f->cur_zoom = expf(lz);

	f->cur_x += (f->target_x - f->cur_x) * t;
	f->cur_y += (f->target_y - f->cur_y) * t;

	if (fabsf(f->cur_zoom - f->target_zoom) < 0.0005f)
		f->cur_zoom = f->target_zoom;
	if (fabsf(f->cur_x - f->target_x) < 0.00005f)
		f->cur_x = f->target_x;
	if (fabsf(f->cur_y - f->target_y) < 0.00005f)
		f->cur_y = f->target_y;
}

static void zoom_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);
	struct zoom_filter *f = data;

	float z = f->cur_zoom;
	float cx = f->cur_x;
	float cy = f->cur_y;

	/* Beim Reinzoomen den Ausschnitt im Bild halten */
	if (f->keep_inside && z >= 1.0f) {
		float half = 0.5f / z;
		cx = clampf(cx, half, 1.0f - half);
		cy = clampf(cy, half, 1.0f - half);
	}

	/* Nichts zu tun? Dann Filter ueberspringen (spart GPU-Leistung). */
	if (!f->effect || (fabsf(z - 1.0f) < 0.0001f && fabsf(cx - 0.5f) < 0.0001f && fabsf(cy - 0.5f) < 0.0001f)) {
		obs_source_skip_video_filter(f->context);
		return;
	}

	struct vec2 scale, offset;
	vec2_set(&scale, 1.0f / z, 1.0f / z);
	vec2_set(&offset, cx - 0.5f / z, cy - 0.5f / z);

	if (!obs_source_process_filter_begin(f->context, GS_RGBA, OBS_NO_DIRECT_RENDERING))
		return;

	gs_effect_set_vec2(f->param_scale, &scale);
	gs_effect_set_vec2(f->param_offset, &offset);
	gs_effect_set_int(f->param_edge, f->edge_mode);

	/* 0/0 = Groesse der Quelle unveraendert uebernehmen */
	obs_source_process_filter_end(f->context, f->effect, 0, 0);
}

/* ------------------------------------------------------------------ */
/* Registrierung                                                       */
/* ------------------------------------------------------------------ */

static struct obs_source_info zoom_filter_info = {
	.id = "content_zoom_filter",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = zoom_get_name,
	.create = zoom_create,
	.destroy = zoom_destroy,
	.update = zoom_update,
	.get_defaults = zoom_defaults,
	.get_properties = zoom_properties,
	.video_tick = zoom_tick,
	.video_render = zoom_render,
};

bool obs_module_load(void)
{
	obs_register_source(&zoom_filter_info);
	blog(LOG_INFO, "[obs-zoom-filter] loaded (version %s)", PLUGIN_VERSION);
	return true;
}
