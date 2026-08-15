#ifndef PLAYER_H
#define PLAYER_H

#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/classes/animation_player.hpp>
#include <godot_cpp/classes/animation_tree.hpp>
#include <godot_cpp/classes/animation_node_state_machine_playback.hpp>
#include <godot_cpp/classes/camera2d.hpp>

namespace godot {

    class Player : public CharacterBody2D {
        GDCLASS(Player, CharacterBody2D)

    protected:
        static void _bind_methods();
    
    private:
        float speed = 200.0f;
        float jump_velocity = -850.0f; // y-axis is flipped (increases downward)
        float gravity = 2080.0f;

        bool is_rolling = false;
        float roll_speed = 880.0f;
        float roll_duration = 0.5f;
        float roll_timer = 0.0f;
        float roll_direction = 1.0f;

        float recovery_timer = 0.0f;
        float recovery_duration = 0.01f; 

        bool is_attacking_left = false;
        bool is_attacking_right = false;

        bool initialized = false;
        bool must_finish_anim = false;
        float anim_speed_scale = 1.0f;

        Node3D* model = nullptr;
        //AnimationPlayer* anim_player = nullptr;
        AnimationTree* anim_tree = nullptr;
        Camera2D* camera = nullptr;

    public:
        Player();
        ~Player();

        void _ready() override;
		void _physics_process(double delta) override;
    };

} // namespace godot

#endif