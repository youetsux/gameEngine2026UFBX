#include "GameObject.h"

GameObject::GameObject()
	:pParent_(nullptr)
{
	childList_.clear();
	transform_ = Transform();
	objectName_ = "GameObject";
}

GameObject::GameObject(GameObject * parent, const std::string & name)
	:pParent_(parent),
	objectName_(name)
{
	childList_.clear();
	transform_ = Transform();
}

GameObject::~GameObject()
{}


void  GameObject::AddChild(GameObject* child)
{
	child->pParent_ = this;//これ怪しい
	childList_.push_back(child);
}

void GameObject::UpdateChilds()
{
	this->Update();//自分の更新
	for (GameObject* child : childList_)
	{
		child->UpdateChilds();
	}
}

void GameObject::DrawChilds()
{
	this->Draw();//自分の描画
	for (GameObject* child : childList_)
	{
		child->DrawChilds();
	}
}

void GameObject::ReleaseChilds()
{
	for (GameObject* child : childList_)
	{
		child->ReleaseChilds();
		delete child;
	}

	childList_.clear();//子オブジェクトのリストをクリア
	this->Release();//自分の解放
}
