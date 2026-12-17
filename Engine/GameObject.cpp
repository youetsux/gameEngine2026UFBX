#include "GameObject.h"

GameObject::GameObject()
	:pParent_(nullptr), isDead_(false), objectName_("GameObject")
{
	childList_.clear();
	transform_ = Transform();

}

GameObject::GameObject(GameObject * parent, const std::string & name)
	:pParent_(parent), isDead_(false), objectName_(name)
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


void GameObject::KillMe()
{
	isDead_ = true;
}

void GameObject::DeleteDeadChilds()
{
	auto it = childList_.begin();

	while (it != childList_.end())
	{
		GameObject* child = *it;
		if (child->IsDead() == true) 
		{
			child->ReleaseChilds();//子オブジェクトの中身を削除する
			//itの中身を削除
			delete child;
			
			it = childList_.erase(it);//itの中身を削除する
			//eraseは消した後のつなぎ先のアドレスを返してくれる。
		}
		else
		{
			child->DeleteDeadChilds();//子オブジェクトの中身を削除する
			it++;
		}
	}
}

GameObject* GameObject::GetRootObject()
{
	if (pParent_ == nullptr) {
		return this;//Root見つかった！
	}
	return pParent_->GetRootObject();//親に聞いてみる
	//リカーシブコール
}

GameObject* GameObject::FindObjectByNameFromChilds(const std::string& name)
{
	for (GameObject* elm : childList_)
	{
		if (elm->isDead_ == true)
			continue;//死んでいるオブジェクトは無視する

		if (elm->objectName_ == name)
		{
			return elm;
		}
		GameObject* found = elm->FindObjectByNameFromChilds(name);
		if (found != nullptr)
		{
			return found;
		}
	}
	return nullptr;//見つからなかった
}

GameObject* GameObject::FindObject(const std::string& name)
{
	GameObject* root = this->GetRootObject();

	if (root->objectName_ == name)
		return root;//ルートを探してた時（んなことあるかなぁ？）

	return root->FindObjectByNameFromChilds(name);

}