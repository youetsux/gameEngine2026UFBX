#include "Player.h"

Player::Player(GameObject* parent)
	:GameObject(parent, "Player")
{
}

Player::Player(GameObject* parent, const std::string& name)
	:GameObject(parent, name)
{}

Player::~Player()
{}

void Player::Initialize()
{
	fbx_.Load("Assets\\Oden.fbx");
}

void Player::Update()
{
    // 角度は度で指定する。値を更新してから行列を計算する。
    if (Input::Key::IsPressed(VK_LEFT)) {
        transform_.rotate_.y += 0.5f;
        transform_.Calculation();
    }
    if (Input::Key::IsPressed(VK_RIGHT)) {
        transform_.rotate_.y -= 0.5f;
        transform_.Calculation();
    }

    XMFLOAT3 move = Input::Mouse::GetMove();
    //         transform_.rotate_.y += move.x * 0.5f;
    //         transform_.rotate_.x += move.y * 0.5f;
    //         transform_.Calculation();

    if (Input::Mouse::IsPressed(Input::Mouse::LEFT))
    {
        transform_.rotate_.y += move.x * 0.5f;
        transform_.rotate_.x += move.y * 0.5f;
        transform_.Calculation();
    }
    if (Input::Mouse::IsPressed(Input::Mouse::RIGHT))
    {
        transform_.position_.x += move.x * 0.01f;
        transform_.position_.y -= move.y * 0.01f;
        transform_.Calculation();
    }

    if (move.z > 0)
    {
        transform_.scale_.x += 0.1f;
        transform_.scale_.y += 0.1f;
        transform_.scale_.z += 0.1f;
        transform_.Calculation();
    }
    else if (move.z < 0)
    {
        transform_.scale_.x -= 0.1f;
        transform_.scale_.y -= 0.1f;
        transform_.scale_.z -= 0.1f;
        transform_.Calculation();
    }

    // Aボタンを押している間 0.5rad/s で回転する
    if (Input::Pad::IsPressed(GameInputGamepadA))
    {
        transform_.rotate_.y += 0.5f;
        transform_.Calculation();
    }

    // Bボタンを押した瞬間 リセット
    if (Input::Pad::IsDown(GameInputGamepadB))
    {
        transform_.rotate_.y = 0.0f;
        transform_.Calculation();
    }

    // Xボタンを離した瞬間　９０度回転
    if (Input::Pad::IsUp(GameInputGamepadX))
    {
        transform_.rotate_.y += 90.0f;
        transform_.Calculation();
    }

    XMFLOAT3 stick = Input::Pad::GetStickL();

    transform_.rotate_.y += stick.x * 2.0f;
    transform_.rotate_.x += stick.y * 2.0f;


    transform_.Calculation();

}

void Player::Draw()
{
	fbx_.Draw(transform_);
}

void Player::Release()
{}
