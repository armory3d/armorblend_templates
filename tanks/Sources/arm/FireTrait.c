// Fires physics bullets forward from the object's location and removes them after a delay.

// @prop float impulse = 14.0
// @prop float lifetime = 2.0

any_array_t *FireTrait_objs       = NULL;
f32_array_t *FireTrait_ttls       = NULL;
int          FireTrait_last_frame = -1;

float FireTrait_prop(object_t *o, char *name, float default_value) {
	trait_t *t = trait_get(o, "FireTrait");
	if (t != NULL) {
		char *v = any_map_get(t->props, name);
		if (v != NULL) {
			return parse_float(v);
		}
	}
	return default_value;
}

void FireTrait_fire(object_t *o) {
	if (FireTrait_objs == NULL) {
		FireTrait_objs = any_array_create(0);
		FireTrait_ttls = f32_array_create(0);
	}
	object_t *b = armory_clone_object("Bullet");
	if (b == NULL) {
		return;
	}

	armory_set_visible(b, 1);
	transform_build_matrix(o->transform);
	b->transform->loc.x = transform_world_x(o->transform);
	b->transform->loc.y = transform_world_y(o->transform);
	b->transform->loc.z = transform_world_z(o->transform);
	transform_build_matrix(b->transform);

	if (script_physics_get_body(b) == NULL) {
		script_physics_set_shape(b, PHYSICS_SHAPE_SPHERE);
		script_physics_set_mass(b, 0.5);
	}
	script_physics_sync_transform(b);

	float  impulse = FireTrait_prop(o, "impulse", 14.0);
	vec4_t dir     = vec4_norm(transform_look(o->transform));
	script_physics_apply_impulse(b, dir.x * impulse, dir.y * impulse, dir.z * impulse);

	any_array_push(FireTrait_objs, b);
	f32_array_push(FireTrait_ttls, FireTrait_prop(o, "lifetime", 2.0));
}

void FireTrait_update() {
	if (FireTrait_last_frame == armory_frame) {
		return;
	}
	FireTrait_last_frame = armory_frame;
	if (FireTrait_objs == NULL || FireTrait_objs->length == 0) {
		return;
	}
	float dt = sys_delta();
	if (dt > 0.05) {
		dt = 0.05;
	}
	for (int i = FireTrait_objs->length - 1; i >= 0; --i) {
		float *ttls = FireTrait_ttls->buffer;
		ttls[i]    -= dt;
		if (ttls[i] <= 0.0) {
			object_t *obj = FireTrait_objs->buffer[i];
			if (obj != NULL) {
				armory_remove_object(obj);
			}
			array_splice(FireTrait_objs, i, 1);
			for (int j = i; j < FireTrait_ttls->length - 1; ++j) {
				ttls[j] = ttls[j + 1];
			}
			f32_array_resize(FireTrait_ttls, FireTrait_ttls->length - 1);
		}
	}
}

void FireTrait_init() {
	if (FireTrait_objs == NULL) {
		FireTrait_objs = any_array_create(0);
		FireTrait_ttls = f32_array_create(0);
	}
	FireTrait_last_frame = -1;
	trait_notify_on_update(FireTrait_update);
}
