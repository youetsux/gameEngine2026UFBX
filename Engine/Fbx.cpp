#include "Fbx.h"
#include "Direct3D.h"
#include "ufbx.h"
#include <format>
#include <string>
#include "Camera.h"
#include <filesystem>


Fbx::Fbx()
	:pVertexBuffer_(nullptr),
	pIndexBuffer_(nullptr),
	pConstantBuffer_(nullptr)
{}

Fbx::~Fbx() { Release(); }

HRESULT Fbx::Load(const std::string& filePath)
{
	//FBXとDirectXの座標系の違いを吸収するオプション
	ufbx_load_opts options = {};
	options.target_axes = ufbx_axes_left_handed_y_up;
	options.target_unit_meters = 0.1f; //1=1m
	options.reverse_winding = true;//頂点の順番を反転する
	options.generate_missing_normals = true; //法線がない場合は生成する

	ufbx_scene* scene = ufbx_load_file(filePath.c_str(), &options, nullptr);
	if (!scene)
	{
		OutputDebugStringA("Failed to load FBX file.");
		return E_FAIL;
	}
	OutputDebugStringA("Mesh Node: \n");

	int  meshCount = 0;
	ufbx_node* meshNode = nullptr;
	for (auto* node : scene->nodes)
	{
		//ノードの種類を表示
		//node->name.data; // ノードの名前
		if (node->mesh != nullptr)
		{
			meshCount++;
			meshNode = node;
			OutputDebugStringA("Mesh Node: \n");
		}
		else
		{
			OutputDebugStringA("Non-Mesh Node: \n");
		}

	}

	if (meshCount == 0)
	{
		OutputDebugStringA("No mesh nodes found in the FBX file.");
		ufbx_free_scene(scene);
		return E_FAIL;
	}
	else if (meshCount != 1)
	{
		OutputDebugStringA("そのFBXはむりぽよ\n");
		ufbx_free_scene(scene);
		return E_FAIL;
	}

	//meshNode->mesh->num_vertices;// 頂点数
	//meshNode->mesh->num_faces;   // 面数
	//meshNode->mesh->num_triangles; // 三角形数

	HRESULT hr = ReadVerticesFromFbx(meshNode);
	if (SUCCEEDED(hr))
		hr = ReadIndicesFromFbx(meshNode);
	if (SUCCEEDED(hr))
		ReadTexturesFromFbx(meshNode, filePath);

	if (SUCCEEDED(hr))
		hr = CreateBuffers();
	if (FAILED(hr))
	{
		OutputDebugStringA("Failed to create buffers.");
		return hr;
	}
	ufbx_free_scene(scene);
	return S_OK;
}

void Fbx::Draw(Transform& transform)
{
	Direct3D::SetShader(SHADER_3D);
	XMMATRIX WorldMatrix = transform.GetWorldMatrix();
	CONSTANT_BUFFER cb = {};
	cb.matWVP = XMMatrixTranspose(WorldMatrix * Camera::GetViewMatrix() * Camera::GetProjectionMatrix());
	cb.matW = XMMatrixTranspose(WorldMatrix); //ワールド行列を転置してコンスタントバッファに渡す
	//追加①
	cb.useTexture = 0; // デフォルトではテクスチャを使用しない
	

	//頂点バッファ
	UINT stride = sizeof(VERTEX);
	UINT offset = 0;
	Direct3D::pContext->IASetVertexBuffers(
		0, 1, &pVertexBuffer_, &stride, &offset);

	// インデックスバッファーをセット
	stride = sizeof(int);
	offset = 0;
	Direct3D::pContext->IASetIndexBuffer(
		pIndexBuffer_, DXGI_FORMAT_R32_UINT, 0);

	//コンスタントバッファ
	Direct3D::pContext->VSSetConstantBuffers(0, 1, &pConstantBuffer_);	//頂点シェーダー用	
	Direct3D::pContext->PSSetConstantBuffers(0, 1, &pConstantBuffer_);	//ピクセルシェーダー用

	ID3D11SamplerState* pSampler = nullptr;
	Direct3D::pContext->PSSetSamplers(0, 1, &pSampler);

	ID3D11ShaderResourceView* pSRV = nullptr;
	Direct3D::pContext->PSSetShaderResources(0, 1, &pSRV);

	for (auto& material : materials_)
	{
		if(material.indexCount > 0)
		{
			if (material.texture == nullptr)
			{
				cb.diffuse = DirectX::XMFLOAT4(1, 1, 1, 1);
				cb.useTexture = 0;
			}
			else
			{
				cb.diffuse = material.diffuse;
				cb.useTexture = 1; // テクスチャを使う
			}


			ID3D11ShaderResourceView* srv = nullptr;
			ID3D11SamplerState* sampler = nullptr;

			if (material.texture != nullptr)
			{
				srv = material.texture->GetSRV();
				sampler = material.texture->GetSampler();
			}
			Direct3D::pContext->PSSetShaderResources(0, 1, &srv);
			Direct3D::pContext->PSSetSamplers(0, 1, &sampler);

			//コンスタントバッファにデータを転送する
			D3D11_MAPPED_SUBRESOURCE pdata;
			Direct3D::pContext->Map(pConstantBuffer_, 0, D3D11_MAP_WRITE_DISCARD, 0, &pdata);	// GPUからのデータアクセスを止める
			memcpy_s(pdata.pData, pdata.RowPitch, (void*)(&cb), sizeof(cb));	// データを値を送る
			Direct3D::pContext->Unmap(pConstantBuffer_, 0);	//再開

			Direct3D::pContext->DrawIndexed(material.indexCount, 
			                            material.startIndex, 
			                            0);
		}
	}
	//Direct3D::pContext->DrawIndexed((unsigned int)indices_.size(), 0, 0);
}

void Fbx::Release()
{
	SAFE_RELEASE(pVertexBuffer_);
	SAFE_RELEASE(pIndexBuffer_);
	SAFE_RELEASE(pConstantBuffer_);
	materials_.clear();
	vertices_.clear();
	indices_.clear();
}

//頂点の情報をFBXから読み込む
HRESULT Fbx::ReadVerticesFromFbx(ufbx_node* node)
{
	const ufbx_mesh* pMesh = node->mesh;
	if (pMesh->num_indices == 0)
		return E_FAIL;// 頂点がない場合は失敗
	//法線用の行列を計算する
	const ufbx_matrix normalMatrix =
		ufbx_matrix_for_normals(&node->geometry_to_world);

	vertices_.resize(pMesh->num_indices);// 頂点数に合わせて頂点配列をリサイズ

	for (int i = 0; i < pMesh->num_indices; ++i)
	{
		//ufbx_vec3 pos = ufbx_transform_position(
		//	&node->geometry_to_world,
		//	pMesh->vertices.data[i]);
		ufbx_vec3 pos = ufbx_transform_position(
			&node->geometry_to_world,
			ufbx_get_vertex_vec3(&pMesh->vertex_position, i));
		//vertices_[i].positionはXMFLOAT3型なので、
		// ufbx_vec3型のposをXMFLOAT3に変換して代入
		vertices_[i].position = {
			static_cast<float>(pos.x),
			static_cast<float>(pos.y),
			static_cast<float>(pos.z), 1.0f
		};
		if (!std::isfinite(vertices_[i].position.x) ||
			!std::isfinite(vertices_[i].position.y) ||
			!std::isfinite(vertices_[i].position.z)
			)
		{
			return E_FAIL;
		}
		//vertices_[i].uv = { 0.0f, 0.0f, 0.0f, 1.0f }; // UV座標の初期化
		ufbx_vec2 uv = {};
		if (pMesh->vertex_uv.exists) {
			uv = ufbx_get_vertex_vec2(&pMesh->vertex_uv, i);
		}

		vertices_[i].uv = XMFLOAT4{ static_cast<float>(uv.x),
									static_cast<float>(1.0f - uv.y),
									0.0f, 1.0f };

		//vertices_[i].normal = { 0.0f, 1.0f, 0.0f, 0.0f }; // 法線ベクトルの初期化
		ufbx_vec3 normal = ufbx_get_vertex_vec3(&pMesh->vertex_normal, i);
		// 法線ベクトルをモデリング座標系に変換する
		normal = ufbx_transform_direction(&normalMatrix, normal);
		// 法線ベクトルを正規化する
		normal = ufbx_vec3_normalize(normal);
		vertices_[i].normal = XMFLOAT4{ static_cast<float>(normal.x),
										static_cast<float>(normal.y),
										static_cast<float>(normal.z),
										0.0f };

		std::string msg = std::format("pos[{}]: ({}, {}, {})\n",
			i, pos.x, pos.y, pos.z);
		OutputDebugStringA(msg.c_str());
	}
	return S_OK;
}

HRESULT Fbx::ReadIndicesFromFbx(ufbx_node* node)
{
	const ufbx_mesh* mesh = node->mesh;

	//面の番号→面のコーナーのインデックス→頂点のインデックス
	if (mesh->num_triangles == 0)
		return E_FAIL; // 面がない場合は失敗
	if (std::isfinite(mesh->faces.count) == false)
		return E_FAIL; // インデックス数が有限でない場合は失敗

	indices_.clear(); // 配列をクリア
	if (node->materials.count > 0)
		materials_.resize(node->materials.count);
	else
		materials_.resize(1);
	// マテリアルがない場合は1つのマテリアルとして扱う
	//この辺でマテリアルを読み込んでおく
	for (int i = 0; i < node->materials.count; i++)
	{
		ufbx_material* material = node->materials.data[i];
		ufbx_vec3 col = { 1.0f, 1.0f, 1.0f };

		if (material->fbx.diffuse_color.has_value)
		{
			col = material->fbx.diffuse_color.value_vec3;
		}
		//factorは後で設定しようね。（絶対約束だよ）
		materials_[i].diffuse = XMFLOAT4{ (float)(col.x),
										  (float)(col.y),
										  (float)(col.z),
										  1.0f };
	}


	std::vector<std::vector<uint32_t>> materialIndices(materials_.size());

	for (int i = 0; i < mesh->num_faces; ++i)
	{
		ufbx_face face = mesh->faces.data[i];

		if (face.num_indices != 3)
			return E_FAIL; // 三角形でない場合は失敗

		int materialIndex = 0;

		if (mesh->face_material.count > 0)
			//もしかすると、マテリアルの番号がおかしい時のチェックが必要かも
			materialIndex = mesh->face_material.data[i]; // デフォルトのマテリアルインデックス
		else
			materialIndex = 0; // マテリアルがない場合は0に設定

		for (int idx = 0; idx < 3; idx++)
		{
			int num = face.index_begin + idx;
			//if (num >= mesh->vertex_indices.count)
			//	return E_FAIL; // インデックスが範囲外の場合は失敗
			//int vIndex = mesh->vertex_indices.data[num];
			if (num >= vertices_.size()) return E_FAIL; // インデックスが範囲外の場合は失敗
			//if (vIndex >= vertices_.size())
			//	return E_FAIL; // 頂点インデックスが範囲外の場合は失敗
			//indices_.push_back(vIndex);
			//indices_.push_back(num);
			materialIndices[materialIndex].push_back(num);
		}
	}
	// マテリアルごとのインデックスを格納する
	indices_.reserve(mesh->num_indices);// 全体のインデックス配列を予約

	for (int i = 0; i < materials_.size(); i++)
	{
		materials_[i].startIndex = (int)(indices_.size());
		materials_[i].indexCount = (int)(materialIndices[i].size());
		for (int j = 0; j < materialIndices[i].size(); j++)
		{
			indices_.push_back(materialIndices[i][j]);
		}
	}
	
	return S_OK;
}

void Fbx::ReadTexturesFromFbx(ufbx_node* node, const std::string& filePath)
{
	namespace fs = std::filesystem; //別名を付けておく
	//ex) .\Assets\Textures\texture.png -> .\Assets\Textures
	const auto folder = fs::path(filePath.begin(), filePath.end()).parent_path();

	for (int i = 0; i < node->materials.count; i++)
	{
		//?[i]番目のマテリアル情報を取得する。
		//materials_[i].texture = nullptr; //初期化

		//①FBXのマテリアルからDiffuseテクスチャの情報を取得する。
		const auto& diffuse //こうやって別名とっておくと
			= node->materials.data[i]->fbx.diffuse_color;
		const ufbx_texture* texture //ちょっと書くのが楽
			= diffuse.texture;

		//②テクスチャが読み込み可能か確認する。
		if (materials_[i].indexCount == 0) //マテリアルに対応するインデックスがない場合はスキップ
			continue;
		if (!diffuse.texture_enabled)
			continue; //テクスチャが有効でない場合はスキップ
		if (!texture)
			continue; //テクスチャがない場合はスキップ
		if (texture->type != UFBX_TEXTURE_FILE)
			continue; //ファイルタイプでない場合はスキップ

		//テクスチャ画像のファイル名を取得する。
		ufbx_string fileName = texture->filename; 
		if (texture->filename.length > 0){
			fileName = texture->relative_filename;
			//相対パスがある場合はそっちを優先する。
		}
		if (fileName.length == 0)
			continue; //ファイル名が空の場合はスキップ

		//FBXと同じフォルダにある画像のファイルパスを作成する。
		const auto image = folder / fs::path(
			std::u8string(fileName.data, fileName.data + fileName.length)
		).filename();

		//Textureクラスのインスタンスを生成する。
		Texture* pTexture = new Texture();
		//テクスチャ画像を読み込む。
		//読み込みに失敗した場合はTextureを解放し、次のマテリアルへ進む。
		if(pTexture->Load(image.string()) != S_OK) { //テクスチャ画像を読み込む。
			pTexture->Release();//エラー処理
			delete pTexture;
			continue;
		}
	
		//読み込んだTextureを自分のマテリアルに保存する。
		materials_[i].texture = pTexture;

	}
}

HRESULT Fbx::CreateBuffers()
{
	if (Direct3D::pDevice == nullptr)
		return E_FAIL; // Direct3Dデバイスが初期化されていない場合は失敗
	if (vertices_.empty() || indices_.empty())
		return E_FAIL; // 頂点またはインデックスが空の場合は失敗
	// 頂点データ用バッファの設定
	D3D11_BUFFER_DESC bd_vertex = {};
	bd_vertex.ByteWidth = sizeof(VERTEX) * (UINT)vertices_.size(); // バッファのサイズ
	bd_vertex.Usage = D3D11_USAGE_DEFAULT;
	bd_vertex.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd_vertex.CPUAccessFlags = 0;
	bd_vertex.MiscFlags = 0;
	bd_vertex.StructureByteStride = 0;
	D3D11_SUBRESOURCE_DATA data_vertex = {};
	data_vertex.pSysMem = vertices_.data();// バッファにコピーするデータのアドレス
	Direct3D::pDevice->CreateBuffer(
		&bd_vertex,
		&data_vertex,
		&pVertexBuffer_
	);

	//インデックスバッファの作成
	//インデックス情報
	//int index[] = { 0,2,3, 0,1,2 };
	// インデックスバッファを生成する
	D3D11_BUFFER_DESC   bd = {};
	bd.Usage = D3D11_USAGE_DEFAULT;
	bd.ByteWidth = sizeof(uint32_t) * (UINT)indices_.size();
	bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
	bd.CPUAccessFlags = 0;
	bd.MiscFlags = 0;

	D3D11_SUBRESOURCE_DATA InitData = {};
	InitData.pSysMem = indices_.data();
	InitData.SysMemPitch = 0;
	InitData.SysMemSlicePitch = 0;
	Direct3D::pDevice->CreateBuffer(
		&bd, &InitData, &pIndexBuffer_);

	//コンスタントバッファ作成
		//コンスタントバッファ作成
	D3D11_BUFFER_DESC cb = {};
	cb.ByteWidth = sizeof(CONSTANT_BUFFER);
	cb.Usage = D3D11_USAGE_DYNAMIC;
	cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	cb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	cb.MiscFlags = 0;
	cb.StructureByteStride = 0;

	// コンスタントバッファの作成
	Direct3D::pDevice->CreateBuffer(
		&cb, nullptr, &pConstantBuffer_);

	return S_OK;
}
