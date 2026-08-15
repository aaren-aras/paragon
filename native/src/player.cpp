#include "player.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>

namespace godot {

Player::Player() {}
Player::~Player() {}

void Player::_bind_methods() {}

void Player::_ready() {
    UtilityFunctions::print("PARAGON: Player ready!");

    SubViewport* viewport = get_node<SubViewport>("SubViewportContainer/SubViewport");
    if (viewport == nullptr) {
        UtilityFunctions::print("ERROR: SubViewport not found!");
        return;
    }

    model = viewport->get_node<Node3D>("CharacterBody3D");
    anim_tree = viewport->get_node<AnimationTree>("CharacterBody3D/AnimationTree");
    anim_tree == nullptr
        ? UtilityFunctions::print("ERROR: AnimationTree not found!")
        : UtilityFunctions::print("AnimationTree found.");

    camera = get_node<Camera2D>("../Camera2D");
}

void Player::_physics_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) return;

    Input* input = Input::get_singleton();
    Vector2 velocity = get_velocity();

    // Get playback state once at the top — used everywhere
    AnimationNodeStateMachinePlayback* playback = nullptr;
    String current = "";
    String fading_from = "";
    if (anim_tree != nullptr) {
        Variant pv = anim_tree->get("parameters/playback");
        playback = Object::cast_to<AnimationNodeStateMachinePlayback>(pv);
        if (playback != nullptr) {
            current = playback->get_current_node();
            fading_from = playback->get_fading_from_node();
        }
    }

    //bool recovering = (current == "quaternius_Jump_Land" || current == "quaternius_Roll");
    //bool transitioning = (fading_from == "quaternius_Jump_Land" || fading_from == "quaternius_Roll");
    //bool blocked = recovering || transitioning;

    // Speed
    speed = (current == "quaternius_Sprint") ? 1000.0f : 200.0f;

    // Gravity
    if (!is_on_floor()) velocity.y += gravity * (float)delta;

    // Horizontal movement — blocked during recovery/transition
    //float direction = 0.0f;
    //if (!blocked) {
    //    if (input->is_action_pressed("move_right")) direction += 1.0f;
    //    if (input->is_action_pressed("move_left"))  direction -= 1.0f;
    //}
    //velocity.x = blocked ? 0.0f : direction * speed;

    // Peek at movement input early (before recovery check)
    float direction_input = 0.0f;
    if (input->is_action_pressed("move_right")) direction_input += 1.0f;
    if (input->is_action_pressed("move_left"))  direction_input -= 1.0f;

    bool moving = Math::abs(direction_input) > 0.0f;
    bool recovering = (current == "quaternius_Roll") ||
        (current == "quaternius_Jump_Land" && !moving);
    bool transitioning = (fading_from == "quaternius_Jump_Land" || fading_from == "quaternius_Roll");
    bool blocked = recovering || transitioning;

    // Then use direction_input instead of recalculating direction
    float direction = 0.0f;
    if (!blocked) direction = direction_input;
    velocity.x = blocked ? 0.0f : direction * speed;

    // Jump
    if (input->is_action_just_pressed("jump") && is_on_floor())
        velocity.y = jump_velocity;

    // Roll trigger — only when moving and not blocked
    if (input->is_action_just_pressed("roll") && is_on_floor() && direction != 0.0f && !blocked) {
        is_rolling = true;
        roll_timer = roll_duration;
        roll_direction = direction;
    }

    // Roll physics
    if (is_rolling) {
        roll_timer -= (float)delta;
        velocity.x = roll_speed * roll_direction;
        if (roll_timer <= 0.0f) is_rolling = false;
    }

    // Attack triggers
    if (input->is_action_just_pressed("Attack_Left") && is_on_floor() && !moving)
        is_attacking_left = true;

    if (input->is_action_just_pressed("Attack_Right") && is_on_floor() && !moving)
        is_attacking_right = true;

    // Model rotation
    if (model != nullptr) {
        if (direction > 0.0f)
            model->set_rotation(Vector3(0, Math::deg_to_rad(90.0f), 0));
        else if (direction < 0.0f)
            model->set_rotation(Vector3(0, Math::deg_to_rad(-90.0f), 0));
    }

    // Animation state machine
    if (playback != nullptr) {
        if (is_rolling) {
            if (current != "quaternius_Roll")
                playback->travel("quaternius_Roll");
        }
        else if (!is_on_floor()) {
            if (current == "quaternius_Jump_Start" || current == "quaternius_Jump") {
                if (velocity.y >= 0 && current != "quaternius_Jump")
                    playback->travel("quaternius_Jump");
            } else {
                playback->travel("quaternius_Jump_Start");
            }
        }
        else if (current == "quaternius_Jump" || current == "quaternius_Jump_Start") {
            playback->travel("quaternius_Jump_Land");
        }
        else if (!blocked) {
            if (is_attacking_left) {
                playback->travel("quaternius_Sword_Attack");
                is_attacking_left = false;
                anim_speed_scale = 10.0f;

            }
            else if (is_attacking_right) {
                playback->travel("quaternius_Punch_Jab");
                is_attacking_right = false;
                anim_speed_scale = 10.0f;

            }
            else if (Math::abs(velocity.x) > 1.0f) {
                bool sprinting = input->is_action_pressed("sprint");
                playback->travel(sprinting ? "quaternius_Sprint" : "quaternius_Walk");
            }
            else {
                playback->travel("quaternius_Idle");
                anim_speed_scale = 1.0f;  // normal speed otherwise

            }
        }
    }

    // Advance AnimationTree manually — allows speed scaling
    anim_tree->advance(delta * anim_speed_scale);

    set_velocity(velocity);
    move_and_slide();

    // Camera follow — always runs, including during roll
    //UtilityFunctions::print(String("pos: ") + String::num(get_global_position().x));
    if (camera != nullptr)
        camera->set_global_position(get_global_position() + Vector2(0, -100));
}

} // namespace godot