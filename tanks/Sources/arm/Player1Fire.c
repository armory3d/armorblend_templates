// Spacebar firing control for Player 1 tank.

void Player1Fire_update() {
	if (keyboard_started("space")) {
		FireTrait_fire(trait_object());
	}
}

void Player1Fire_init() {
	trait_notify_on_update(Player1Fire_update);
}
