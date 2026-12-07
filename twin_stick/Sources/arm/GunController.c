
// Twin-stick gun controller with projectile spawning and gunshot audio.

// @prop float fireFreq = 0.15
// @prop float fireStrength = 15.0

object_t    *GunController_fire_point  = NULL;
void        *GunController_sound_fire0 = NULL;
void        *GunController_sound_fire1 = NULL;
any_array_t *GunController_proj_objs   = NULL;
f32_array_t *GunController_proj_ttls   = NULL;
float        GunController_last_fire   = 0.0;

void GunController_shoot() {
	object_t *o = trait_object();
	object_t *p = armory_clone_object("Projectile");
	if (p == NULL) {
		return;
	}

	transform_build_matrix(o->transform);
	vec4_t spawn_pos;
	if (GunController_fire_point != NULL) {
		transform_build_matrix(GunController_fire_point->transform);
		spawn_pos = transform_world_loc(GunController_fire_point->transform);
	}
	else {
		spawn_pos = transform_world_loc(o->transform);
	}

	p->transform->loc.x = spawn_pos.x;
	p->transform->loc.y = spawn_pos.y;
	p->transform->loc.z = spawn_pos.z;
	transform_build_matrix(p->transform);
	armory_set_visible(p, 1);

	script_physics_set_shape(p, PHYSICS_SHAPE_SPHERE);
	script_physics_set_mass(p, 0.1);
	script_physics_sync_transform(p);

	vec4_t dir      = vec4_norm(transform_look(o->transform));
	float  strength = trait_prop_float("fireStrength", 15.0);
	script_physics_set_velocity(p, dir.x * strength, dir.y * strength, dir.z * strength);

	any_array_push(GunController_proj_objs, p);
	f32_array_push(GunController_proj_ttls, 10.0);
}

void GunController_update() {
	float dt = sys_delta();
	if (dt > 0.05) {
		dt = 0.05;
	}

	// Expire old projectiles
	for (int i = GunController_proj_objs->length - 1; i >= 0; --i) {
		float *ttls = GunController_proj_ttls->buffer;
		ttls[i]    -= dt;
		if (ttls[i] <= 0.0) {
			object_t *po = GunController_proj_objs->buffer[i];
			armory_remove_object(po);
			array_splice(GunController_proj_objs, i, 1);
			for (int j = i; j < GunController_proj_ttls->length - 1; ++j) {
				ttls[j] = ttls[j + 1];
			}
			f32_array_resize(GunController_proj_ttls, GunController_proj_ttls->length - 1);
		}
	}

	GunController_last_fire += dt;
	float fire_freq          = trait_prop_float("fireFreq", 0.15);
	if ((mouse_down("left") && GunController_last_fire > fire_freq) || mouse_started("left")) {
		GunController_shoot();
		void *snd = (iron_random_get() % 3) == 0 ? GunController_sound_fire1 : GunController_sound_fire0;
		if (snd != NULL) {
			audio_play(snd, 0);
		}
		GunController_last_fire = 0.0;
	}
}

void GunController_init() {
	object_t *o              = trait_object();
	GunController_fire_point = object_get_child(o, "ProjectileSpawn");
	if (GunController_fire_point == NULL) {
		GunController_fire_point = armory_get_object("ProjectileSpawn");
	}
	GunController_sound_fire0 = script_get_sound("fire0.wav");
	GunController_sound_fire1 = script_get_sound("fire1.wav");
	GunController_proj_objs   = any_array_create(0);
	GunController_proj_ttls   = f32_array_create(0);
	GunController_last_fire   = 0.0;

	trait_notify_on_late_update(GunController_update);
}
