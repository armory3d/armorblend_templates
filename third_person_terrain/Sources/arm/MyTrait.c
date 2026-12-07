// Trait script, played by the ArmorPaint player
// The functions are prefixed with the trait name, the api is listed by `ArmorPaint --api`
// Properties show up in Blender: // @prop float speed = 1.0

void MyTrait_update() {
	// object_t *o = trait_object();
}

void MyTrait_init() {
	trait_notify_on_update(MyTrait_update);
	// trait_notify_on_remove(MyTrait_remove);
}
