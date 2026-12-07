
// Third-person character controller for the third_person_terrain template.
// Controls player movement, mouse orbit/aim, forearm aiming, footstep audio and character clip states.

// @prop float rotationSpeed = 1.0
// @prop float moveSpeed = 5.0
// @prop float runMultiplier = 1.6
// @prop float jumpForce = 6.0

object_t        *ThirdPersonController_camera_origin = NULL;
object_t        *ThirdPersonController_bot           = NULL;
camera_object_t *ThirdPersonController_camera        = NULL;
void            *ThirdPersonController_sound_step0   = NULL;
void            *ThirdPersonController_sound_step1   = NULL;
float            ThirdPersonController_yaw           = 0.0;
float            ThirdPersonController_pitch         = 0.0;
float            ThirdPersonController_step_time     = 0.0;
float            ThirdPersonController_jump_time     = 0.4;
int              ThirdPersonController_state         = -1;
int              ThirdPersonController_left_forearm  = -1;
int              ThirdPersonController_right_forearm = -1;

void ThirdPersonController_set_state(int new_state, float speed) {
	if (ThirdPersonController_bot == NULL) {
		return;
	}
	if (new_state == 0) {
		armory_clip_play_name(ThirdPersonController_bot, "idle", speed);
	}
	else if (new_state == 1) {
		armory_clip_play_name(ThirdPersonController_bot, "run", speed);
	}
	else if (new_state == 2) {
		armory_clip_play_name(ThirdPersonController_bot, "back", speed);
	}
	else if (new_state == 3) {
		armory_clip_play_name(ThirdPersonController_bot, "left", speed);
	}
	else if (new_state == 4) {
		armory_clip_play_name(ThirdPersonController_bot, "right", speed);
	}
	else if (new_state == 5) {
		armory_clip_play_name(ThirdPersonController_bot, "fire", speed);
	}
	ThirdPersonController_state = new_state;
}

void ThirdPersonController_pre_update() {
	if (armory_input_occupied) {
		return;
	}
	object_t *o = trait_object();
	if (script_physics_get_body(o) == NULL) {
		return;
	}

	if (mouse_started("left") && !iron_mouse_is_locked()) {
		iron_mouse_lock();
	}
	else if (keyboard_started("escape") && iron_mouse_is_locked()) {
		iron_mouse_unlock();
	}

	if (iron_mouse_is_locked() || mouse_down("right")) {
		float rot_speed = trait_prop_float("rotationSpeed", 1.0);
		if (mouse_movement_x != 0.0) {
			ThirdPersonController_yaw -= mouse_movement_x / 250.0 * rot_speed;
		}
		if (mouse_movement_y != 0.0) {
			ThirdPersonController_pitch = armory_clamp(ThirdPersonController_pitch - mouse_movement_y / 250.0 * rot_speed, -1.2, 0.45);
			if (ThirdPersonController_camera_origin != NULL) {
				transform_set_rotation(ThirdPersonController_camera_origin->transform, ThirdPersonController_pitch, 0.0, 0.0);
			}
		}
	}

	// Aim forearms (and bone-parented Gun) vertically with camera pitch
	if (ThirdPersonController_bot != NULL) {
		vec4_t aim_axis = vec4(-1.0, 0.0, 0.0, 0.0);
		if (ThirdPersonController_left_forearm >= 0) {
			armory_clip_rotate_bone(ThirdPersonController_bot, ThirdPersonController_left_forearm, aim_axis, ThirdPersonController_pitch);
		}
		if (ThirdPersonController_right_forearm >= 0) {
			armory_clip_rotate_bone(ThirdPersonController_bot, ThirdPersonController_right_forearm, aim_axis, ThirdPersonController_pitch);
		}
	}

	// Keep player capsule upright with yaw-only rotation
	quat_t rot        = quat_from_euler(0.0, 0.0, ThirdPersonController_yaw);
	o->transform->rot = rot;
	transform_build_matrix(o->transform);
	script_physics_set_rotation(o, rot);

	if (ThirdPersonController_camera_origin != NULL) {
		transform_build_matrix(ThirdPersonController_camera_origin->transform);
	}
	if (ThirdPersonController_camera != NULL) {
		camera_object_build_mat(ThirdPersonController_camera);
	}
}

void ThirdPersonController_update() {
	object_t *o = trait_object();
	if (script_physics_get_body(o) == NULL) {
		return;
	}

	float dt = sys_delta();
	if (dt > 0.05) {
		dt = 0.05;
	}

	int move_forward  = keyboard_down("w") || keyboard_down("up");
	int move_backward = keyboard_down("s") || keyboard_down("down");
	int move_left     = keyboard_down("a") || keyboard_down("left");
	int move_right    = keyboard_down("d") || keyboard_down("right");
	int is_moving     = move_forward || move_backward || move_left || move_right;

	vec4_t vel         = script_physics_get_velocity(o);
	int    is_grounded = fabs(vel.z) < 0.6;

	ThirdPersonController_jump_time += dt;
	if (keyboard_started("space") && ThirdPersonController_jump_time >= 0.4 && is_grounded) {
		script_physics_apply_impulse(o, 0.0, 0.0, trait_prop_float("jumpForce", 6.0));
		ThirdPersonController_jump_time = 0.0;
		vel                             = script_physics_get_velocity(o);
	}

	// Move in horizontal plane using player orientation
	vec4_t dir   = vec4(0.0, 0.0, 0.0, 0.0);
	vec4_t look  = transform_look(o->transform);
	vec4_t right = transform_right(o->transform);
	look.z       = 0.0;
	right.z      = 0.0;
	if (move_forward) {
		dir = vec4_add(dir, look);
	}
	if (move_backward) {
		dir = vec4_sub(dir, look);
	}
	if (move_left) {
		dir = vec4_sub(dir, right);
	}
	if (move_right) {
		dir = vec4_add(dir, right);
	}

	if (is_moving && vec4_len(dir) > 0.0) {
		int    action = move_forward ? 1 : (move_backward ? 2 : (move_left ? 3 : 4));
		float  mult   = keyboard_down("shift") ? trait_prop_float("runMultiplier", 1.6) : 1.0;
		float  speed  = trait_prop_float("moveSpeed", 5.0) * mult;
		vec4_t move   = vec4_mult(vec4_norm(dir), speed);

		ThirdPersonController_set_state(action, mult);
		script_physics_set_velocity(o, move.x, move.y, vel.z);

		if (is_grounded) {
			ThirdPersonController_step_time += dt;
			if (ThirdPersonController_step_time > 0.38 / mult) {
				ThirdPersonController_step_time = 0.0;
				void *snd = (iron_random_get() % 2) == 0 ? ThirdPersonController_sound_step0 : ThirdPersonController_sound_step1;
				if (snd != NULL) {
					audio_play(snd, 0);
				}
			}
		}
	}
	else {
		script_physics_set_velocity(o, 0.0, 0.0, vel.z);
		if (mouse_down("left")) {
			ThirdPersonController_set_state(5, 2.0);
		}
		else {
			ThirdPersonController_set_state(0, 2.0);
		}
	}

	if (ThirdPersonController_camera_origin != NULL) {
		transform_build_matrix(ThirdPersonController_camera_origin->transform);
	}
	if (ThirdPersonController_camera != NULL) {
		camera_object_build_mat(ThirdPersonController_camera);
	}
}

void ThirdPersonController_init() {
	object_t *o                         = trait_object();
	ThirdPersonController_camera_origin = object_get_child(o, "CameraOrigin");
	if (ThirdPersonController_camera_origin == NULL) {
		ThirdPersonController_camera_origin = armory_get_object("CameraOrigin");
	}
	ThirdPersonController_bot           = armory_get_object("Bot");
	ThirdPersonController_left_forearm  = armory_clip_find_bone(ThirdPersonController_bot, "mixamorig:LeftForeArm");
	ThirdPersonController_right_forearm = armory_clip_find_bone(ThirdPersonController_bot, "mixamorig:RightForeArm");
	ThirdPersonController_camera        = armory_object_find_camera(o);
	ThirdPersonController_sound_step0   = script_get_sound("step0.wav");
	ThirdPersonController_sound_step1   = script_get_sound("step1.wav");
	ThirdPersonController_step_time     = 0.0;
	ThirdPersonController_jump_time     = 0.4;
	ThirdPersonController_state         = -1;

	vec4_t look               = transform_look(o->transform);
	ThirdPersonController_yaw = atan2(-look.x, look.y);
	if (ThirdPersonController_camera_origin != NULL) {
		vec4_t ce                   = quat_get_euler(ThirdPersonController_camera_origin->transform->rot);
		ThirdPersonController_pitch = ce.x;
	}

	ThirdPersonController_set_state(0, 2.0);
	trait_notify_on_pre_update(ThirdPersonController_pre_update);
	trait_notify_on_update(ThirdPersonController_update);
}
