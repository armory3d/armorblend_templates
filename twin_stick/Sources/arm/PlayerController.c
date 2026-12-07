
// Twin-stick character controller for the twin_stick template.
// Controls WASD movement, mouse cursor ray-plane aiming, directional strafe/turn animations, and footstep audio.

// @prop float moveSpeed = 6.0

object_t        *PlayerController_bot         = NULL;
camera_object_t *PlayerController_camera      = NULL;
void            *PlayerController_sound_step0 = NULL;
void            *PlayerController_sound_step1 = NULL;
float            PlayerController_yaw         = 3.14159265;
float            PlayerController_last_yaw    = 3.14159265;
float            PlayerController_step_time   = 0.0;
float            PlayerController_turn_time   = 0.3;
int              PlayerController_state       = -1;
float            PlayerController_state_speed = 0.0;

void PlayerController_set_state(int new_state, float speed) {
	if (PlayerController_bot == NULL) {
		return;
	}
	if (new_state == PlayerController_state && speed == PlayerController_state_speed) {
		return;
	}
	if (new_state == 0) {
		armory_clip_play_name(PlayerController_bot, "idle", speed);
	}
	else if (new_state == 1) {
		armory_clip_play_name(PlayerController_bot, "run", speed);
	}
	else if (new_state == 2) {
		armory_clip_play_name(PlayerController_bot, "back", speed);
	}
	else if (new_state == 3) {
		armory_clip_play_name(PlayerController_bot, "left", speed);
	}
	else if (new_state == 4) {
		armory_clip_play_name(PlayerController_bot, "right", speed);
	}
	else if (new_state == 5) {
		armory_clip_play_name(PlayerController_bot, "fire", speed);
	}
	else if (new_state == 6) {
		armory_clip_play_name(PlayerController_bot, "turn", speed);
	}
	PlayerController_state       = new_state;
	PlayerController_state_speed = speed;
}

void PlayerController_aim_at_mouse() {
	camera_object_t *cam = PlayerController_camera;
	if (cam == NULL || PlayerController_bot == NULL) {
		return;
	}
	if (mouse_x < 0.0 || mouse_y < 0.0 || (mouse_x == 0.0 && mouse_y == 0.0)) {
		return;
	}
	int w = sys_w();
	int h = sys_h();
	if (w <= 0 || h <= 0) {
		return;
	}

	float nx     = (mouse_x / (float)w) * 2.0 - 1.0;
	float ny     = 1.0 - (mouse_y / (float)h) * 2.0;
	float half_f = cam->data->fov * 0.5;
	float half_h = sin(half_f) / cos(half_f);
	float half_w = half_h * ((float)w / (float)h);

	vec4_t cam_look  = vec4_norm(camera_object_look_world(cam));
	vec4_t cam_right = vec4_norm(vec4_cross(cam_look, vec4_z_axis()));
	vec4_t cam_up    = vec4_cross(cam_right, cam_look);

	vec4_t ray_dir = vec4_add(cam_look, vec4_mult(cam_right, nx * half_w));
	ray_dir        = vec4_norm(vec4_add(ray_dir, vec4_mult(cam_up, ny * half_h)));

	if (fabs(ray_dir.z) > 0.0001) {
		vec4_t cam_pos = transform_world_loc(cam->base->transform);
		float  t       = (1.0 - cam_pos.z) / ray_dir.z;
		if (t > 0.0) {
			float hit_x = cam_pos.x + ray_dir.x * t;
			float hit_y = cam_pos.y + ray_dir.y * t;
			float dx    = hit_x - transform_world_x(PlayerController_bot->transform);
			float dy    = hit_y - transform_world_y(PlayerController_bot->transform);
			if (dx * dx + dy * dy > 0.0001) {
				// Bot local forward is -Y, so yaw = atan2(dx, -dy) faces (dx, dy)
				PlayerController_yaw = atan2(dx, -dy);
			}
		}
	}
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
	if (PlayerController_camera != NULL) {
		camera_object_build_mat(PlayerController_camera);
	}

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
	}

	// Aim Bot (and bone-parented Gun) toward mouse cursor projected onto z=1 plane
	PlayerController_aim_at_mouse();
	if (PlayerController_bot != NULL) {
		PlayerController_bot->transform->rot = quat_from_euler(0.0, 0.0, PlayerController_yaw);
		transform_build_matrix(PlayerController_bot->transform);
	}

	// Directional animation state relative to aim facing (sin(yaw), -cos(yaw))
	if (is_moving) {
		float aim_x = sin(PlayerController_yaw);
		float aim_y = -cos(PlayerController_yaw);
		float fwd   = dir.x * aim_x + dir.y * aim_y;
		float side  = dir.x * aim_y - dir.y * aim_x;
		int   action;
		if (fabs(fwd) >= fabs(side)) {
			action = fwd >= 0.0 ? 1 : 2;
		}
		else {
			action = side > 0.0 ? 4 : 3;
		}
		PlayerController_set_state(action, 1.0);

		PlayerController_step_time += dt;
		if (PlayerController_step_time > 0.3) {
			PlayerController_step_time = 0.0;
			void *snd = (iron_random_get() % 2) == 0 ? PlayerController_sound_step0 : PlayerController_sound_step1;
			if (snd != NULL) {
				audio_play(snd, 0);
			}
		}
	}
	else if (mouse_down("left")) {
		PlayerController_set_state(5, 2.0);
	}
	else {
		float dyaw = PlayerController_yaw - PlayerController_last_yaw;
		while (dyaw > 3.14159265) {
			dyaw -= 6.2831853;
		}
		while (dyaw < -3.14159265) {
			dyaw += 6.2831853;
		}
		if (fabs(dyaw) > 0.01) {
			PlayerController_set_state(6, dyaw > 0.0 ? -1.0 : 1.0);
			PlayerController_turn_time = 0.0;
		}
		else if (PlayerController_turn_time > 0.25) {
			PlayerController_set_state(0, 2.0);
		}
		else {
			PlayerController_turn_time += dt;
		}
	}

	PlayerController_last_yaw = PlayerController_yaw;

	// Physics velocity
	float  speed = trait_prop_float("moveSpeed", 6.0);
	vec4_t vel   = script_physics_get_velocity(o);
	script_physics_set_velocity(o, dir.x * speed, dir.y * speed, vel.z);
}

void PlayerController_init() {
	object_t *o                  = trait_object();
	PlayerController_bot         = armory_get_object("Bot");
	PlayerController_camera      = armory_object_find_camera(o);
	PlayerController_sound_step0 = script_get_sound("step0.wav");
	PlayerController_sound_step1 = script_get_sound("step1.wav");
	PlayerController_step_time   = 0.0;
	PlayerController_turn_time   = 0.3;
	PlayerController_state       = -1;
	PlayerController_state_speed = 0.0;

	if (PlayerController_bot != NULL) {
		vec4_t look               = transform_look(PlayerController_bot->transform);
		PlayerController_yaw      = atan2(-look.x, look.y);
		PlayerController_last_yaw = PlayerController_yaw;
	}

	PlayerController_set_state(0, 2.0);
	trait_notify_on_update(PlayerController_update);
}
