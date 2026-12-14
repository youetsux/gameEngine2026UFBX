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
