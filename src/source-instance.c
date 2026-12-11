/*
 * obs-zoom-filter – Source Instance (own filters) for OBS Studio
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
 * Quellen-Instanz (eigene Filter)
 *
 * In OBS haengen Filter immer an der Quelle. Wird dieselbe Kamera in
 * mehreren Szenen benutzt, wirkt jede Filteraenderung ueberall.
 *
 * Diese Quelle zeigt das Bild einer anderen Quelle (z. B. der Kamera),
 * hat aber ihre EIGENE Filterliste. Pro Szene legt man eine Instanz an
 * und gibt ihr die Filter, die nur dort gelten sollen. Die Kamera selbst
 * wird dabei nur einmal geoeffnet.
 */

#include <obs-module.h>
#include <util/threading.h>
#include <util/bmem.h>
#include <string.h>

#define S_SOURCE "source_uuid"

struct source_instance {
	obs_source_t *context;

	pthread_mutex_t mutex;
	obs_weak_source_t *target; /* geschuetzt durch mutex */
	char *target_uuid;         /* geschuetzt durch mutex */

	bool rendering; /* Schutz gegen Endlosschleifen beim Rendern */
};

/* ------------------------------------------------------------------ */
/* Ziel-Quelle verwalten                                               */
/* ------------------------------------------------------------------ */

static obs_source_t *inst_get_target(struct source_instance *inst)
{
	obs_source_t *src = NULL;
	pthread_mutex_lock(&inst->mutex);
	if (inst->target)
		src = obs_weak_source_get_source(inst->target);
	pthread_mutex_unlock(&inst->mutex);
	return src;
}

static void inst_set_target(struct source_instance *inst, obs_source_t *new_src)
{
	obs_source_t *old = inst_get_target(inst);

	if (old == new_src) {
		obs_source_release(old);
		return;
	}

	if (old)
		obs_source_remove_active_child(inst->context, old);

	/* Prueft auch, ob eine Schleife entstehen wuerde
	 * (z. B. Instanz zeigt eine Szene, in der sie selbst steckt). */
	if (new_src && !obs_source_add_active_child(inst->context, new_src)) {
		blog(LOG_WARNING, "[obs-zoom-filter] '%s' cannot show '%s': this would create a loop",
		     obs_source_get_name(inst->context), obs_source_get_name(new_src));
		new_src = NULL;
	}

	pthread_mutex_lock(&inst->mutex);
	obs_weak_source_release(inst->target);
	inst->target = new_src ? obs_source_get_weak_source(new_src) : NULL;
	pthread_mutex_unlock(&inst->mutex);

	obs_source_release(old);
}

/* Ziel anhand der gespeicherten UUID suchen (falls noch nicht verbunden). */
static void inst_resolve(struct source_instance *inst)
{
	char *uuid = NULL;
	bool connected;

	pthread_mutex_lock(&inst->mutex);
	connected = inst->target != NULL;
	if (inst->target_uuid)
		uuid = bstrdup(inst->target_uuid);
	pthread_mutex_unlock(&inst->mutex);

	if (!uuid || !*uuid) {
		if (connected)
			inst_set_target(inst, NULL);
		bfree(uuid);
		return;
	}

	obs_source_t *src = obs_get_source_by_uuid(uuid);
	if (src) {
		inst_set_target(inst, src);
		obs_source_release(src);
	}
	bfree(uuid);
}

/* Globale Signale: Ziel taucht auf (z. B. beim Laden der Szenensammlung)
 * oder wird geloescht. */
static void on_source_loaded(void *data, calldata_t *cd)
{
	struct source_instance *inst = data;
	obs_source_t *src = calldata_ptr(cd, "source");
	if (!src || src == inst->context)
		return;

	bool match = false;
	pthread_mutex_lock(&inst->mutex);
	if (!inst->target && inst->target_uuid)
		match = strcmp(inst->target_uuid, obs_source_get_uuid(src)) == 0;
	pthread_mutex_unlock(&inst->mutex);

	if (match)
		inst_set_target(inst, src);
}

static void on_source_removed(void *data, calldata_t *cd)
{
	struct source_instance *inst = data;
	obs_source_t *src = calldata_ptr(cd, "source");
	obs_source_t *cur = inst_get_target(inst);

	if (cur && cur == src)
		inst_set_target(inst, NULL);
	obs_source_release(cur);
}

/* ------------------------------------------------------------------ */
/* Lebenszyklus + Einstellungen                                        */
/* ------------------------------------------------------------------ */

static const char *inst_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("SourceInstance");
}

static void inst_update(void *data, obs_data_t *settings)
{
	struct source_instance *inst = data;
	const char *uuid = obs_data_get_string(settings, S_SOURCE);

	pthread_mutex_lock(&inst->mutex);
	bool changed = !inst->target_uuid || strcmp(inst->target_uuid, uuid) != 0;
	if (changed) {
		bfree(inst->target_uuid);
		inst->target_uuid = bstrdup(uuid);
	}
	pthread_mutex_unlock(&inst->mutex);

	if (changed) {
		inst_set_target(inst, NULL);
		inst_resolve(inst);
	}
}

static void *inst_create(obs_data_t *settings, obs_source_t *context)
{
	struct source_instance *inst = bzalloc(sizeof(struct source_instance));
	inst->context = context;
	pthread_mutex_init(&inst->mutex, NULL);

	signal_handler_t *sh = obs_get_signal_handler();
	signal_handler_connect(sh, "source_load", on_source_loaded, inst);
	signal_handler_connect(sh, "source_create", on_source_loaded, inst);
	signal_handler_connect(sh, "source_remove", on_source_removed, inst);

	inst_update(inst, settings);
	return inst;
}

static void inst_destroy(void *data)
{
	struct source_instance *inst = data;

	signal_handler_t *sh = obs_get_signal_handler();
	signal_handler_disconnect(sh, "source_load", on_source_loaded, inst);
	signal_handler_disconnect(sh, "source_create", on_source_loaded, inst);
	signal_handler_disconnect(sh, "source_remove", on_source_removed, inst);

	inst_set_target(inst, NULL);
	bfree(inst->target_uuid);
	pthread_mutex_destroy(&inst->mutex);
	bfree(inst);
}

struct list_ctx {
	obs_property_t *list;
	obs_source_t *self;
};

static bool add_source_to_list(void *data, obs_source_t *src)
{
	struct list_ctx *ctx = data;
	if (src == ctx->self)
		return true;
	if ((obs_source_get_output_flags(src) & OBS_SOURCE_VIDEO) == 0)
		return true;
	obs_property_list_add_string(ctx->list, obs_source_get_name(src), obs_source_get_uuid(src));
	return true;
}

static obs_properties_t *inst_properties(void *data)
{
	struct source_instance *inst = data;
	obs_properties_t *props = obs_properties_create();

	obs_properties_add_text(props, "info", obs_module_text("SourceInstance.Info"), OBS_TEXT_INFO);

	obs_property_t *list = obs_properties_add_list(props, S_SOURCE, obs_module_text("SourceInstance.Source"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(list, obs_module_text("SourceInstance.None"), "");

	struct list_ctx ctx = {list, inst ? inst->context : NULL};
	obs_enum_sources(add_source_to_list, &ctx);
	obs_enum_scenes(add_source_to_list, &ctx);

	return props;
}

static void inst_defaults(obs_data_t *settings)
{
	obs_data_set_default_string(settings, S_SOURCE, "");
}

/* ------------------------------------------------------------------ */
/* Rendern                                                             */
/* ------------------------------------------------------------------ */

static void inst_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);
	struct source_instance *inst = data;

	if (inst->rendering)
		return;

	obs_source_t *src = inst_get_target(inst);
	if (!src)
		return;

	inst->rendering = true;
	obs_source_video_render(src);
	inst->rendering = false;

	obs_source_release(src);
}

static uint32_t inst_width(void *data)
{
	obs_source_t *src = inst_get_target(data);
	uint32_t w = src ? obs_source_get_width(src) : 0;
	obs_source_release(src);
	return w;
}

static uint32_t inst_height(void *data)
{
	obs_source_t *src = inst_get_target(data);
	uint32_t h = src ? obs_source_get_height(src) : 0;
	obs_source_release(src);
	return h;
}

static enum gs_color_space inst_color_space(void *data, size_t count, const enum gs_color_space *preferred_spaces)
{
	obs_source_t *src = inst_get_target(data);
	enum gs_color_space space = GS_CS_SRGB;

	if (src) {
		space = obs_source_get_color_space(src, count, preferred_spaces);
		obs_source_release(src);
	} else if (count > 0) {
		space = preferred_spaces[0];
	}
	return space;
}

static void inst_enum_sources(void *data, obs_source_enum_proc_t enum_callback, void *param)
{
	struct source_instance *inst = data;
	obs_source_t *src = inst_get_target(inst);
	if (src) {
		enum_callback(inst->context, src, param);
		obs_source_release(src);
	}
}

struct obs_source_info source_instance_info = {
	.id = "source_instance",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB,
	.get_name = inst_get_name,
	.create = inst_create,
	.destroy = inst_destroy,
	.update = inst_update,
	.get_defaults = inst_defaults,
	.get_properties = inst_properties,
	.get_width = inst_width,
	.get_height = inst_height,
	.video_render = inst_render,
	.video_get_color_space = inst_color_space,
	.enum_active_sources = inst_enum_sources,
	.enum_all_sources = inst_enum_sources,
};
