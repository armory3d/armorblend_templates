// 'F' key firing control for Player 2 tank.

void Player2Fire_update() {
	if (keyboard_started("f")) {
		FireTrait_fire(trait_object());
	}
}

void Player2Fire_init() {
	trait_notify_on_update(Player2Fire_update);
}
