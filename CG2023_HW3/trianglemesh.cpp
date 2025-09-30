#include "trianglemesh.h"

// Constructor of a triangle mesh.
TriangleMesh::TriangleMesh() :numVertices(0), numTriangles(0), objCenter(glm::vec3(0.0f, 0.0f, 0.0f)), vboId(0), objExtent(glm::vec3(0.0f, 0.0f, 0.0f))
{
	// -------------------------------------------------------
	// Add your initialization code here.
	// -------------------------------------------------------
}

// Destructor of a triangle mesh.
TriangleMesh::~TriangleMesh()
{
	vertices.clear();
	glDeleteBuffers(1, &vboId);
}

// Load the geometry and material data from an OBJ file.
bool TriangleMesh::LoadFromFile(const std::string& filePath, const bool normalized)
{	
	std::ifstream f(filePath);
	//f.open(filePath, std::ios::in);

	if (!f.is_open()) {
		std::cerr << "Error to load the file." << std::endl;
		return false;
	}

	std::string obj_line;
	std::vector<glm::vec3> positions;
	std::vector<glm::vec2> texture;
	std::vector<glm::vec3> normal;
	int num_counter = 0;			//用來後面幫點編號然後存入index

	auto subMeshIt = subMeshes.end(); //因為他是指標所以一開始宣告要給他一個位置

	std::vector<unsigned int> curVertexIndex;

	while (std::getline(f, obj_line))			//讀入一整行
	{
		//判斷是position、texture、normal還是f
		if (obj_line.substr(0, 2) == "v ")
		{
			std::istringstream iss(obj_line.substr(2));
			glm::vec3 pos;
			iss >> pos.x >> pos.y >> pos.z;
			positions.push_back(pos);
		}
		else if (obj_line.substr(0, 3) == "vt ")
		{
			std::istringstream iss(obj_line.substr(3));
			glm::vec2 tex;
			iss >> tex.x >> tex.y;
			texture.push_back(tex);
		}
		else if (obj_line.substr(0, 3) == "vn ")
		{
			std::istringstream iss(obj_line.substr(3));
			glm::vec3 nor;
			iss >> nor.x >> nor.y >> nor.z;
			normal.push_back(nor);
		}
		else if (obj_line.substr(0, 2) == "f ")
		{
			std::istringstream iss(obj_line.substr(2));
			std::string p;
			//std::vector<std::string> point;
			std::vector<unsigned int> f_index;

			while (iss >> p) {
				std::istringstream F_stream(p);
				int Index;
				F_stream >> Index;
				f_index.push_back(Index - 1);
				F_stream.ignore();
				F_stream >> Index;
				f_index.push_back(Index - 1);
				F_stream.ignore();
				F_stream >> Index;
				f_index.push_back(Index - 1);
			}
			for (int index = 0; index < f_index.size(); index += 3)
			{
				vertices.push_back(VertexPTN(positions[f_index[index]], normal[f_index[index + 2]], texture[f_index[index + 1]]));
			}
			int point_count = f_index.size() / 3;

			if (point_count > 3)
			{
				for (int i = 2; i < point_count; i++)
				{
					curVertexIndex.push_back(num_counter);
					curVertexIndex.push_back(num_counter + i - 1);
					curVertexIndex.push_back(num_counter + i);
				}
				num_counter += point_count;
			}
			else
			{
				for (int i = 0; i < 3; i++)
				{
					curVertexIndex.push_back(num_counter);
					num_counter++;
				}
			}

			if (subMeshIt != subMeshes.end())
			{
				subMeshIt->vertexIndices.insert(subMeshIt->vertexIndices.end(), curVertexIndex.begin(), curVertexIndex.end());
			}
			numTriangles += curVertexIndex.size() / 3;
			curVertexIndex.clear();

		}
		else if (obj_line.substr(0, 7) == "usemtl ") //判斷要用哪個材質檔案
		{
			std::istringstream iss(obj_line.substr(7));
			std::string material_name;
			iss >> material_name;

			//取得材質檔的名字
			subMeshIt = std::find_if(subMeshes.begin(), subMeshes.end(),
				[&material_name](const SubMesh& subMesh) {
					return subMesh.material && subMesh.material->GetName() == material_name;
				});
		}
		else if (obj_line.substr(0, 7) == "mtllib ")
		{
			std::istringstream iss(obj_line.substr(7));
			std::string mtlib;
			iss >> mtlib;

			//用一個指標指向原本filePath的最後一個slash
			size_t lastSlashPos = filePath.find_last_of('/');

			//在剛剛找到的位置的後一個位置的路徑用mtl檔的名字來取代，以獲得材質檔的路徑
			std::string mtlFilePath = filePath.substr(0, lastSlashPos + 1) + mtlib;
			Load_Material_File(mtlFilePath);
		}
	}
	f.close();
	numVertices = vertices.size();

	if (normalized) 
	{
		Normalize();
	}
	return true;
}

// Show model information.

void TriangleMesh::Load_Material_File(std::string mtlFilePath)
{
	std::ifstream f(mtlFilePath);
	if (!f.is_open()) {
		std::cerr << "Error to load the material file." << std::endl;
		return;
	}
	std::string mtl_line;
	PhongMaterial* current_material = nullptr;
	ImageTexture* tex = nullptr;

	while (std::getline(f, mtl_line))
	{
		std::istringstream iss(mtl_line);
		std::string m;
		iss >> m;

		if (m == "newmtl")	//碰到一個新的材質就要create一個新的submesh
		{
			current_material = new PhongMaterial;
			std::string name;
			iss >> name;
			current_material->SetName(name);

			SubMesh newSubMesh;
			newSubMesh.material = current_material;
			subMeshes.push_back(newSubMesh);
		}
		//讀材質參數
		else if (current_material && m == "Ns")
		{
			float Ns;
			iss >> Ns;
			current_material->SetNs(Ns);
		}
		else if (current_material && m == "Ka")
		{
			glm::vec3 Ka;
			iss >> Ka.x >> Ka.y >> Ka.z;
			current_material->SetKa(Ka);
		}
		else if (current_material && m == "Kd")
		{
			glm::vec3 Kd;
			iss >> Kd.x >> Kd.y >> Kd.z;
			current_material->SetKd(Kd);
		}
		else if (current_material && m == "Ks")
		{
			glm::vec3 Ks;
			iss >> Ks.x >> Ks.y >> Ks.z;
			current_material->SetKs(Ks);
		}
		else if (current_material && m == "map_Kd")
		{
			std::string bgfile ;
			iss >> bgfile;
			
			//用一個指標指向原本filePath的最後一個slash
			size_t lastSlashPos = mtlFilePath.find_last_of('/');

			//在剛剛找到的位置的後一個位置的路徑用jpg檔的名字來取代，以獲得貼圖檔的路徑
			std::string bgFilePath = mtlFilePath.substr(0, lastSlashPos + 1) + bgfile;
			
			tex = new ImageTexture(bgFilePath);
			current_material->SetMapKd(tex);
		}
	}
	f.close();
}

void TriangleMesh::CreateBuffer()
{
	// Create vertex buffer.
	glGenBuffers(1, &vboId);
	glBindBuffer(GL_ARRAY_BUFFER, vboId);
	glBufferData(GL_ARRAY_BUFFER, sizeof(VertexPTN) * numVertices, vertices.data(), GL_STATIC_DRAW);
	// Create index buffer.
	for (auto& i : subMeshes)		//要跑每個submesh
	{
		glGenBuffers(1, &(i.iboId));
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, i.iboId);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * i.vertexIndices.size(), i.vertexIndices.data(), GL_STATIC_DRAW);
	}
}

void TriangleMesh::Render(SubMesh submesh)
{
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);

	glBindBuffer(GL_ARRAY_BUFFER, vboId);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(VertexPTN), 0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(VertexPTN), (const GLvoid*)12);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(VertexPTN), (const GLvoid*)24);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, submesh.iboId);
	glDrawElements(GL_TRIANGLES, (GLsizei)(submesh.vertexIndices.size()), GL_UNSIGNED_INT, 0);

	glDisableVertexAttribArray(0);
	glDisableVertexAttribArray(1);
	glDisableVertexAttribArray(2);
}

void TriangleMesh::ReleaseBuffers()
{
	glDeleteBuffers(1, &vboId);

	for (int i = 0; i < GetNumSubMeshes(); i++)
		glDeleteBuffers(1, &subMeshes[i].iboId);
}

void TriangleMesh::Normalize()
{
	//找中點
	float center_x;
	float center_y;
	float center_z;

	//找極值
	float x_max = vertices[0].position.x;
	float x_min = vertices[0].position.x;

	float y_max = vertices[0].position.y;
	float y_min = vertices[0].position.y;

	float z_max = vertices[0].position.z;
	float z_min = vertices[0].position.z;

	for (int i = 1; i < numVertices; i++) {
		if (vertices[i].position.x > x_max)
			x_max = vertices[i].position.x;

		if (vertices[i].position.x < x_min)
			x_min = vertices[i].position.x;

		if (vertices[i].position.y > y_max)
			y_max = vertices[i].position.y;

		if (vertices[i].position.y < y_min)
			y_min = vertices[i].position.y;

		if (vertices[i].position.z > z_max)
			z_max = vertices[i].position.z;

		if (vertices[i].position.z < z_min)
			z_min = vertices[i].position.z;
	}

	center_x = (x_max + x_min) * 0.5f;
	center_y = (y_max + y_min) * 0.5f;
	center_z = (z_max + z_min) * 0.5f;

	float len_x = x_max - x_min;
	float len_y = y_max - y_min;
	float len_z = z_max - z_min;

	//找最長邊
	float max_len = len_x;
	if (max_len < len_y)
		max_len = len_y;

	if (max_len < len_z)
		max_len = len_z;


	for (int i = 0; i < numVertices; i++)
	{
		vertices[i].position.x = (vertices[i].position.x - center_x) / max_len;
		vertices[i].position.y = (vertices[i].position.y - center_y) / max_len;
		vertices[i].position.z = (vertices[i].position.z - center_z) / max_len;
	}

	objCenter = glm::vec3(center_x, center_y, center_z);
	objExtent = glm::vec3(max_len, max_len, max_len);
}

void TriangleMesh::ShowInfo()
{
	std::cout << "# Vertices: " << numVertices << std::endl;
	std::cout << "# Triangles: " << numTriangles << std::endl;
	std::cout << "Total " << subMeshes.size() << " subMeshes loaded" << std::endl;
	for (unsigned int i = 0; i < subMeshes.size(); ++i) {
		const SubMesh& g = subMeshes[i];
		std::cout << "SubMesh " << i << " with material: " << g.material->GetName() << std::endl;
		std::cout << "Num. triangles in the subMesh: " << g.vertexIndices.size() / 3 << std::endl;
	}
	std::cout << "Model Center: " << objCenter.x << ", " << objCenter.y << ", " << objCenter.z << std::endl;
	std::cout << "Model Extent: " << objExtent.x << " x " << objExtent.y << " x " << objExtent.z << std::endl;
}
