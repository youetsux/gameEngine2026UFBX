#pragma once

#include <vector>
#include <list>
#include "Transform.h"
#include <string>

class GameObject
{
public:
	GameObject();
	GameObject(GameObject* parent, const std::string& name);
	virtual ~GameObject();

	virtual void Initialize() = 0;//純粋仮想関数
	virtual void Update() = 0;
	virtual void Draw() = 0;
	virtual void Release() = 0;
protected:
	std::list<GameObject*> childList_;//子オブジェクトのリスト
	Transform transform_;//自分のTransform
	GameObject* pParent_;//親のオブジェクト
	std::string objectName_;//オブジェクトの名前
public:
	void  AddChild(GameObject* child);
	void  UpdateChilds();
	void  DrawChilds();
	void  ReleaseChilds();
};


//オブジェクトを作成するテンプレート
//Player* p = Instantiate<Player>(stage);
//これをやりたい！
template <class T>
T* Instantiate(GameObject* pParent)
{
	T* pNewObject = new T(pParent);
	if (pParent != nullptr)
	{
		pParent->AddChild(pNewObject);
	}
	pNewObject->Initialize();
	return pNewObject;
}
