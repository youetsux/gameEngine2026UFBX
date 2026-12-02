#pragma once
#include <d3d11.h> // Direct3D 11 header
#include <DirectXMath.h>
#include <string>
#include <vector>
#include "Transform.h"
#include "Texture.h"

using namespace DirectX;

struct ufbx_node;
struct ufbx_mesh;

class Fbx
{
public:
	Fbx();
	~Fbx();
	HRESULT Load(const std::string& filePath);
	void Draw(Transform& transform);
	void Release();
private:
	struct VERTEX
	{
		XMFLOAT4 position;
		XMFLOAT4 uv;
		XMFLOAT4 normal;
	};
	struct CONSTANT_BUFFER
	{
		XMMATRIX matWVP;// World-View-Projection matrix
		XMMATRIX matW;  // World matrix
		XMFLOAT4 diffuse = { 1, 1, 1, 1 };
		UINT useTexture = 1;
	};

	struct MaterialRange
	{
		XMFLOAT4 diffuse{ 1.0f, 1.0f, 1.0f, 1.0f };
		Texture* texture = nullptr;
		int startIndex;
		int indexCount;
	};
	std::vector<MaterialRange> materials_; // Material ranges for each material
	std::vector<VERTEX> vertices_;//頂点情報
	std::vector<uint32_t> indices_;//インデックス情報
	ID3D11Buffer* pVertexBuffer_;	//頂点バッファ
	ID3D11Buffer* pIndexBuffer_;    //インデックスバッファ
	ID3D11Buffer* pConstantBuffer_;	//コンスタントバッファ

	HRESULT ReadVerticesFromFbx(ufbx_node* node);
	HRESULT ReadIndicesFromFbx(ufbx_node* node);
	void ReadTexturesFromFbx(ufbx_node* node, const std::string& filePath);
	HRESULT CreateBuffers();
};

