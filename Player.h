#pragma once
#include "Engine\\GameObject.h"
#include "Engine\\Fbx.h"
#include "Input.h"


class Player :
    public GameObject
{
public:
	Player(GameObject* parent);
	Player(GameObject* parent, const std::string& name);
	~Player();
	void Initialize() override;
	void Update() override;
	void Draw() override;
	void Release() override;

	void SetPosition(const XMFLOAT3& pos) 
	{ transform_.position_ = pos;
	  transform_.Calculation(); }
private:
	Fbx fbx_;
};

