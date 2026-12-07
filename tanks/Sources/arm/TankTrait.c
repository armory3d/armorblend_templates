// Tank movement trait, driven by Player1Controls / Player2Controls on the same object.

// @prop float moveSpeed = 3.0
// @prop float turnSpeed = 1.8

void TankTrait_sync(object_t *o) {
	if (script_physics_get_body(o) != NULL) {
		script_physics_sync_transform(o);
	}
}

float TankTrait_prop(object_t *o, char *name, float default_value) {
	trait_t *t = trait_get(o, "TankTrait");
	if (t != NULL) {
		char *v = any_map_get(t->props, name);
		if (v != NULL) {
			return parse_float(v);
		}
	}
	return default_value;
}

void TankTrait_turn(object_t *o, float dir) {
	float dt = sys_delta();
	if (dt > 0.05) {
		dt = 0.05;
	}
	float  speed      = TankTrait_prop(o, "turnSpeed", 1.8);
	quat_t q          = quat_from_euler(0.0, 0.0, dir * speed * dt);
	o->transform->rot = quat_mult(o->transform->rot, q);
	transform_build_matrix(o->transform);
	TankTrait_sync(o);
}

void TankTrait_turn_left(object_t *o) {
	TankTrait_turn(o, 1.0);
}

void TankTrait_turn_right(object_t *o) {
	TankTrait_turn(o, -1.0);
}

void TankTrait_move(object_t *o, float dir) {
	float dt = sys_delta();
	if (dt > 0.05) {
		dt = 0.05;
	}
	float  speed = TankTrait_prop(o, "moveSpeed", 3.0);
	vec4_t look  = transform_look(o->transform);
	o->transform->loc.x += look.x * dir * speed * dt;
	o->transform->loc.y += look.y * dir * speed * dt;
	o->transform->loc.z += look.z * dir * speed * dt;
	transform_build_matrix(o->transform);
	TankTrait_sync(o);
}

void TankTrait_forward(object_t *o) {
	TankTrait_move(o, 1.0);
}

void TankTrait_backward(object_t *o) {
	TankTrait_move(o, -1.0);
}

void TankTrait_init() {
}
