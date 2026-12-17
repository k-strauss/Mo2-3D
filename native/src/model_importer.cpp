#include "mo2/assets/model_importer.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <string_view>
#include <utility>

#ifdef MO2_HAS_ASSIMP
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#endif

namespace mo2 {
namespace {

std::string lowercase_extension(const std::filesystem::path& path) {
    std::string ext=path.extension().string();
    std::transform(ext.begin(),ext.end(),ext.begin(),
        [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
    return ext;
}

bool parse_obj_index(const std::string& token, std::size_t vertex_count,
                     std::size_t& result) {
    const auto slash=token.find('/');
    const std::string_view first(token.data(),slash==std::string::npos?token.size():slash);
    if(first.empty()) return false;
    long long raw=0;
    try {
        std::size_t used=0;
        raw=std::stoll(std::string(first),&used);
        if(used!=first.size() || raw==0) return false;
    } catch(...) { return false; }
    const long long resolved=raw>0 ? raw-1 : static_cast<long long>(vertex_count)+raw;
    if(resolved<0 || static_cast<unsigned long long>(resolved)>=vertex_count) return false;
    result=static_cast<std::size_t>(resolved);
    return true;
}

ModelImportResult import_obj(const std::filesystem::path& path) {
    ModelImportResult result;
    result.format="obj";
    std::ifstream input(path);
    if(!input) { result.error="Impossible d'ouvrir le fichier OBJ."; return result; }

    struct Position { float x,y,z,r,g,b,a; };
    std::vector<Position> positions;
    MeshData mesh;
    std::string line;
    std::size_t line_number=0;

    while(std::getline(input,line)) {
        ++line_number;
        const auto comment=line.find('#');
        if(comment!=std::string::npos) line.resize(comment);
        std::istringstream row(line);
        std::string kind;
        if(!(row>>kind)) continue;
        if(kind=="v") {
            Position p{0,0,0,1,1,1,1};
            if(!(row>>p.x>>p.y>>p.z) ||
               !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
                result.error="Sommet OBJ invalide à la ligne "+std::to_string(line_number)+".";
                return result;
            }
            // Optional per-vertex RGB(A), used when present.
            float r=0,g=0,b=0,a=1;
            if(row>>r>>g>>b) {
                p.r=r; p.g=g; p.b=b;
                if(row>>a) p.a=a;
            }
            positions.push_back(p);
        } else if(kind=="f") {
            std::vector<std::size_t> face;
            std::string token;
            while(row>>token) {
                std::size_t index=0;
                if(!parse_obj_index(token,positions.size(),index)) {
                    result.error="Indice OBJ invalide à la ligne "+std::to_string(line_number)+".";
                    return result;
                }
                face.push_back(index);
            }
            if(face.size()<3) {
                result.error="Face OBJ invalide à la ligne "+std::to_string(line_number)+".";
                return result;
            }
            // Triangulation en éventail pour les polygones convexes.
            for(std::size_t i=1;i+1<face.size();++i) {
                for(const auto index : {face[0],face[i],face[i+1]}) {
                    if(mesh.vertices.size()>=std::numeric_limits<std::uint32_t>::max()) {
                        result.error="Le maillage OBJ contient trop de sommets.";
                        return result;
                    }
                    const auto& p=positions[index];
                    RenderVertex v;
                    v.position[0]=p.x; v.position[1]=p.y; v.position[2]=p.z;
                    v.color[0]=p.r; v.color[1]=p.g; v.color[2]=p.b; v.color[3]=p.a;
                    mesh.vertices.push_back(v);
                    mesh.indices.push_back(static_cast<std::uint32_t>(mesh.vertices.size()-1));
                }
            }
        }
    }

    if(!is_valid_mesh(mesh)) {
        result.error="Le fichier OBJ ne contient aucun maillage triangulable valide.";
        return result;
    }
    result.meshes.push_back(std::move(mesh));
    return result;
}

#ifdef MO2_HAS_ASSIMP
ModelImportResult import_assimp(const std::filesystem::path& path) {
    ModelImportResult result;
    result.format=lowercase_extension(path).substr(1);
    Assimp::Importer importer;
    const aiScene* scene=importer.ReadFile(path.string(),
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |
        aiProcess_ImproveCacheLocality | aiProcess_GenSmoothNormals |
        aiProcess_ValidateDataStructure);
    if(!scene || !scene->HasMeshes()) {
        result.error=std::string("Échec du décodage du modèle : ")+importer.GetErrorString();
        return result;
    }
    result.meshes.reserve(scene->mNumMeshes);
    for(unsigned int mesh_index=0;mesh_index<scene->mNumMeshes;++mesh_index) {
        const aiMesh* source=scene->mMeshes[mesh_index];
        if(!source || !source->HasPositions()) continue;
        MeshData mesh;
        mesh.vertices.reserve(source->mNumVertices);
        for(unsigned int i=0;i<source->mNumVertices;++i) {
            RenderVertex vertex;
            const auto& p=source->mVertices[i];
            vertex.position[0]=p.x; vertex.position[1]=p.y; vertex.position[2]=p.z;
            if(source->HasNormals()) {
                vertex.normal[0]=source->mNormals[i].x;
                vertex.normal[1]=source->mNormals[i].y;
                vertex.normal[2]=source->mNormals[i].z;
            }
            if(source->HasTextureCoords(0)) {
                vertex.uv[0]=source->mTextureCoords[0][i].x;
                vertex.uv[1]=source->mTextureCoords[0][i].y;
            }
            if(source->HasVertexColors(0)) {
                const auto& color=source->mColors[0][i];
                vertex.color[0]=color.r; vertex.color[1]=color.g;
                vertex.color[2]=color.b; vertex.color[3]=color.a;
            }
            mesh.vertices.push_back(vertex);
        }
        for(unsigned int face_index=0;face_index<source->mNumFaces;++face_index) {
            const aiFace& face=source->mFaces[face_index];
            if(face.mNumIndices!=3) continue;
            for(unsigned int j=0;j<3;++j) mesh.indices.push_back(face.mIndices[j]);
        }
        if(is_valid_mesh(mesh)) result.meshes.push_back(std::move(mesh));
    }
    if(result.meshes.empty()) result.error="Le modèle ne contient aucun maillage triangulé exploitable.";
    return result;
}
#endif

} // namespace

bool model_format_supported(const std::filesystem::path& path) noexcept {
    const auto ext=lowercase_extension(path);
    return ext==".obj" || ext==".gltf" || ext==".glb" || ext==".fbx";
}

bool model_format_requires_assimp(const std::filesystem::path& path) noexcept {
    const auto ext=lowercase_extension(path);
    return ext==".gltf" || ext==".glb" || ext==".fbx";
}

ModelImportResult import_model(const std::filesystem::path& path) {
    if(!std::filesystem::exists(path) || !std::filesystem::is_regular_file(path))
        return {{},lowercase_extension(path),"Fichier modèle introuvable."};
    const auto ext=lowercase_extension(path);
    if(ext==".obj") return import_obj(path);
#ifdef MO2_HAS_ASSIMP
    if(ext==".gltf" || ext==".glb" || ext==".fbx") return import_assimp(path);
#else
    if(ext==".gltf" || ext==".glb" || ext==".fbx")
        return {{},ext.substr(1),
            "Ce format nécessite Assimp. Configurez Mo2-3D avec MO2_ENABLE_ASSIMP=ON et Assimp installé."};
#endif
    return {{},ext,"Format de modèle non pris en charge. Formats acceptés : OBJ, glTF, GLB, FBX."};
}

} // namespace mo2
