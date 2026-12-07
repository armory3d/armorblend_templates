// Spawns a physics box at this object's location when F is pressed.

void SpawnBox_update() {
	if (!keyboard_started("f")) {
		return;
	}
	object_t *b = armory_clone_object("Box");
	if (b == NULL) {
		return;
	}
	object_t *owner = trait_object();
	transform_build_matrix(owner->transform);
	b->transform->loc.x = transform_world_x(owner->transform);
	b->transform->loc.y = transform_world_y(owner->transform);
	b->transform->loc.z = transform_world_z(owner->transform);
	transform_build_matrix(b->transform);
	armory_set_visible(b, 1);

	if (script_physics_get_body(b) == NULL) {
		script_physics_set_shape(b, PHYSICS_SHAPE_BOX);
		script_physics_set_mass(b, 1.0);
	}
	script_physics_set_velocity(b, 0.0, 0.0, 0.0);
	script_physics_sync_transform(b);

	trait_add(b->name, "PhysicsDrag", PhysicsDrag_init);
}

void SpawnBox_init() {
	trait_notify_on_update(SpawnBox_update);
}
