
// Top-down character controller for the top_down template.
// Controls WASD movement, smooth character facing, sword slash combos, and footstep/sword audio.

// @prop float moveSpeed = 6.0

object_t        *PlayerController_bot         = NULL;
camera_object_t *PlayerController_camera      = NULL;
void            *PlayerController_sound_step0 = NULL;
void            *PlayerController_sound_step1 = NULL;
void            *PlayerController_sound_swd0  = NULL;
void            *PlayerController_sound_swd1  = NULL;
float            PlayerController_yaw         = 3.14159265;
float            PlayerController_target_yaw  = 3.14159265;
float            PlayerController_step_time   = 0.0;
float            PlayerController_slash_time  = 0.0;
float            PlayerController_sword_delay = -1.0;
int              PlayerController_sword_idx   = 0;
int              PlayerController_state       = -1;

void PlayerController_set_state(int new_state, float speed) {
	if (PlayerController_bot == NULL) {
		return;
	}
	if (new_state == PlayerController_state) {
		return;
	}
	if (new_state == 0) {
		armory_clip_play_name(PlayerController_bot, "idle", speed);
	}
	else if (new_state == 1) {
		armory_clip_play_name(PlayerController_bot, "run", speed);
	}
	else if (new_state == 2) {
		armory_clip_play_name(PlayerController_bot, "slash", speed);
	}
	else if (new_state == 3) {
		armory_clip_play_name(PlayerController_bot, "slash2", speed);
	}
	PlayerController_state = new_state;
}

void PlayerController_update() {
	if (armory_input_occupied) {
		return;
	}
	object_t *o = trait_object();
	if (script_physics_get_body(o) == NULL) {
		return;
	}

	float dt = sys_delta();
	if (dt > 0.05) {
		dt = 0.05;
	}

	// Keep player physics body upright and non-rotating (camera is parented to Player)
	quat_t upright    = quat_from_euler(0.0, 0.0, 0.0);
	o->transform->rot = upright;
	transform_build_matrix(o->transform);
	script_physics_set_rotation(o, upright);

	// Movement input in world XY plane
	vec4_t dir = vec4(0.0, 0.0, 0.0, 0.0);
	if (keyboard_down("w") || keyboard_down("up")) {
		dir.y += 1.0;
	}
	if (keyboard_down("s") || keyboard_down("down")) {
		dir.y -= 1.0;
	}
	if (keyboard_down("a") || keyboard_down("left")) {
		dir.x -= 1.0;
	}
	if (keyboard_down("d") || keyboard_down("right")) {
		dir.x += 1.0;
	}

	int is_moving = vec4_len(dir) > 0.0;
	if (is_moving) {
		dir = vec4_norm(dir);
		// Bot local forward is -Y, so yaw = atan2(dx, -dy) faces (dx, dy)
		PlayerController_target_yaw = atan2(dir.x, -dir.y);
	}

	// Smoothly rotate Bot (and bone-parented Sword) toward movement direction
	if (PlayerController_bot != NULL) {
		float diff = PlayerController_target_yaw - PlayerController_yaw;
		while (diff > 3.14159265) {
			diff -= 6.2831853;
		}
		while (diff < -3.14159265) {
			diff += 6.2831853;
		}
		float factor = 15.0 * dt;
		if (factor > 1.0) {
			factor = 1.0;
		}
		PlayerController_yaw += diff * factor;
		PlayerController_bot->transform->rot = quat_from_euler(0.0, 0.0, PlayerController_yaw);
		transform_build_matrix(PlayerController_bot->transform);
	}

	// Delayed sword swing audio
	if (PlayerController_sword_delay >= 0.0) {
		PlayerController_sword_delay -= dt;
		if (PlayerController_sword_delay <= 0.0) {
			PlayerController_sword_delay = -1.0;
			void *snd = PlayerController_sword_idx == 0 ? PlayerController_sound_swd0 : PlayerController_sound_swd1;
			if (snd != NULL) {
				audio_play(snd, 0);
			}
		}
	}

	// Animation state machine
	if (is_moving) {
		PlayerController_slash_time = 0.0;
		PlayerController_set_state(1, 1.0);

		PlayerController_step_time += dt;
		if (PlayerController_step_time > 0.3) {
			PlayerController_step_time = 0.0;
			void *snd = (iron_random_get() % 2) == 0 ? PlayerController_sound_step0 : PlayerController_sound_step1;
			if (snd != NULL) {
				audio_play(snd, 0);
			}
		}
	}
	else if (PlayerController_state == 2 || PlayerController_state == 3) {
		PlayerController_slash_time -= dt;
		if (PlayerController_slash_time <= 0.0) {
			PlayerController_set_state(0, 1.0);
		}
	}
	else if (PlayerController_state == 0 && mouse_down("left")) {
		int r = iron_random_get() % 2;
		PlayerController_sword_idx   = r;
		PlayerController_sword_delay = 0.3;
		if (r == 0) {
			int fc                      = armory_clip_action_frames(PlayerController_bot, "slash");
			PlayerController_slash_time = (float)(fc > 0 ? fc : 51) / (30.0 * 1.5);
			PlayerController_set_state(2, 1.5);
		}
		else {
			int fc                      = armory_clip_action_frames(PlayerController_bot, "slash2");
			PlayerController_slash_time = (float)(fc > 0 ? fc : 46) / (30.0 * 1.5);
			PlayerController_set_state(3, 1.5);
		}
	}
	else {
		PlayerController_set_state(0, 1.0);
	}

	// Physics velocity
	float  speed = trait_prop_float("moveSpeed", 6.0);
	vec4_t vel   = script_physics_get_velocity(o);
	script_physics_set_velocity(o, dir.x * speed, dir.y * speed, vel.z);

	if (PlayerController_camera != NULL) {
		camera_object_build_mat(PlayerController_camera);
	}
}

void PlayerController_init() {
	object_t *o                  = trait_object();
	PlayerController_bot         = armory_get_object("Bot");
	PlayerController_camera      = armory_object_find_camera(o);
	PlayerController_sound_step0 = script_get_sound("step0.wav");
	PlayerController_sound_step1 = script_get_sound("step1.wav");
	PlayerController_sound_swd0  = script_get_sound("sword0.wav");
	PlayerController_sound_swd1  = script_get_sound("sword1.wav");
	PlayerController_step_time   = 0.0;
	PlayerController_slash_time  = 0.0;
	PlayerController_sword_delay = -1.0;
	PlayerController_state       = -1;

	if (PlayerController_bot != NULL) {
		vec4_t look                 = transform_look(PlayerController_bot->transform);
		PlayerController_yaw        = atan2(-look.x, look.y);
		PlayerController_target_yaw = PlayerController_yaw;
	}

	PlayerController_set_state(0, 1.0);
	trait_notify_on_update(PlayerController_update);
}
