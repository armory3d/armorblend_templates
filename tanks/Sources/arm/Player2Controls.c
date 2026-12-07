// WASD controls for Player 2 tank.

void Player2Controls_update() {
	object_t *o = trait_object();
	if (keyboard_down("a")) {
		TankTrait_turn_left(o);
	}
	if (keyboard_down("d")) {
		TankTrait_turn_right(o);
	}
	if (keyboard_down("w")) {
		TankTrait_forward(o);
	}
	if (keyboard_down("s")) {
		TankTrait_backward(o);
	}
}

void Player2Controls_init() {
	trait_notify_on_update(Player2Controls_update);
}
