// Arrow-key controls for Player 1 tank.

void Player1Controls_update() {
	object_t *o = trait_object();
	if (keyboard_down("left")) {
		TankTrait_turn_left(o);
	}
	if (keyboard_down("right")) {
		TankTrait_turn_right(o);
	}
	if (keyboard_down("up")) {
		TankTrait_forward(o);
	}
	if (keyboard_down("down")) {
		TankTrait_backward(o);
	}
}

void Player1Controls_init() {
	trait_notify_on_update(Player1Controls_update);
}
